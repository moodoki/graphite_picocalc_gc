#include "ui/screen_manager.hpp"

#include "platform/system.hpp"
#include "ui/chrome.hpp"

namespace ui {

namespace {
void draw_status_for(gfx::Framebuffer& fb, const Screen* screen) {
    char title_buf[48] = {};
    const char* title = screen->status_title(title_buf, sizeof(title_buf));
    draw_status_bar(fb, title != nullptr ? title : "");
}

void render_trampoline(gfx::Framebuffer& fb, void* ctx) {
    screen_manager().render_screen(fb, static_cast<Screen*>(ctx));
}

void status_only_trampoline(gfx::Framebuffer& fb, void* ctx) {
    draw_status_for(fb, static_cast<const Screen*>(ctx));
}

// A screen surfacing to top of stack needs a full redraw regardless of
// its own dirty tracking.
void activate(Screen* screen) {
    screen->invalidate_all();
    screen->on_activate();
}
}  // namespace

bool ScreenManager::should_draw_status_bar(const Screen* s) const {
    return s != nullptr && !s->owns_display() &&
           (s->has_status_bar() || peek_active_ || has_notice() || has_health_warning());
}

void ScreenManager::push(Screen* screen) {
    if (depth_ >= kMaxDepth || screen == nullptr) {
        return;
    }
    if (depth_ > 0) {
        stack_[depth_ - 1]->on_deactivate();
    }
    peek_active_ = false;
    stack_[depth_++] = screen;
    activate(screen);
}

void ScreenManager::pop() {
    if (depth_ <= 1) {
        return;  // Never pop the last screen
    }
    peek_active_ = false;
    stack_[--depth_]->on_deactivate();
    activate(stack_[depth_ - 1]);
}

void ScreenManager::pop_to_root() {
    if (depth_ <= 1) {
        return;
    }
    peek_active_ = false;
    while (depth_ > 1) {
        stack_[--depth_]->on_deactivate();
    }
    activate(stack_[0]);
}

void ScreenManager::switch_to(Screen* screen) {
    if (screen == nullptr || depth_ <= 0) {
        push(screen);
        return;
    }
    if (current() == screen) {
        return;
    }
    if (depth_ >= 2 && stack_[depth_ - 2] == screen) {
        pop();
        return;
    }
    if (depth_ == 1) {
        // Never displace the root: switch_to() from the home screen
        // (e.g. F4 trace) used to replace() it, leaving HOME/ESC with
        // no home screen to return to (HW 2026-07-19).
        push(screen);
        return;
    }
    replace(screen);
}

void ScreenManager::replace(Screen* screen) {
    if (screen == nullptr || depth_ == 0) {
        push(screen);
        return;
    }
    peek_active_ = false;
    stack_[depth_ - 1]->on_deactivate();
    stack_[depth_ - 1] = screen;
    activate(screen);
}

Screen* ScreenManager::current() const {
    return depth_ > 0 ? stack_[depth_ - 1] : nullptr;
}

void ScreenManager::handle_key(const platform::KeyEvent& ev) {
    Screen* s = current();
    if (s == nullptr) {
        return;
    }
    // Alt+M toggles a temporary status-bar peek on screens without a
    // permanent top bar (e.g. DiagScreen, #81).
    if (ev.pressed && ev.alt_held && ev.key == platform::Key::kM && !s->owns_display() &&
        !s->has_status_bar()) {
        peek_active_ = !peek_active_;
        if (peek_active_) {
            peek_until_ms_ = platform::uptime_ms() + kChromePeekMs;
        }
        s->invalidate_band(0, kStatusBarH);
        return;
    }
    s->on_key(ev);
}

bool ScreenManager::tick() {
    bool repaint = expire_notice();
    if (peek_active_ && static_cast<int32_t>(platform::uptime_ms() - peek_until_ms_) >= 0) {
        peek_active_ = false;
        repaint = true;
    }
    if (!repaint) {
        return false;
    }
    if (Screen* s = current(); s != nullptr && !s->owns_display()) {
        s->invalidate_band(0, kStatusBarH);
        return true;
    }
    return false;
}

void ScreenManager::render_screen(gfx::Framebuffer& fb, Screen* s) const {
    s->render(fb);
    // draw_status_bar() places the 16 px font at y=2 (descenders reach y=16..17),
    // so include strips overlapping kStatusBarH + 2 to match full-frame rendering.
    if (fb.clip_y0() < kStatusBarH + 2 && should_draw_status_bar(s)) {
        draw_status_for(fb, s);
    }
}

void ScreenManager::render_frame() const {
    Screen* s = current();
    if (s == nullptr) {
        return;
    }
    int y0 = 0;
    int y1 = 0;
    s->take_dirty(y0, y1);
    if (y0 >= y1) {
        return;  // Nothing changed — skip the render and push entirely
    }
    if (!s->owns_display() && y0 < kStatusBarH && y1 <= kStatusBarH && should_draw_status_bar(s)) {
        gfx::framebuffer().render_frame(status_only_trampoline, s, y0, y1);
        return;
    }
    gfx::framebuffer().render_frame(render_trampoline, s, y0, y1);
}

ScreenManager& screen_manager() {
    static ScreenManager instance;
    return instance;
}

}  // namespace ui
