#pragma once

#include <cstdint>

#include "ui/screen.hpp"

namespace ui {

// Fixed-depth screen stack. Screens are statically allocated by the
// caller; the manager never owns them.
class ScreenManager {
public:
    void push(Screen* screen);
    void pop();
    // Pop everything above the root screen (global HOME key).
    void pop_to_root();
    void replace(Screen* screen);
    // Navigate to `screen` without growing the stack: pops when it is
    // directly beneath (the toggle-back case), replaces the top
    // otherwise. Cross-jumps between sibling views must use this, not
    // push() — repeated toggling would leak stack slots until every
    // push silently no-ops at kMaxDepth (HW 2026-07-18).
    void switch_to(Screen* screen);
    Screen* current() const;

    void handle_key(const platform::KeyEvent& ev);
    // Periodic hook to expire notices and the Alt+M chrome peek (#81).
    // Returns true when the status band was invalidated and needs a redraw.
    bool tick();
    // Composite `s` and manager-owned status bar into the currently bound
    // framebuffer window (shared by render_frame() and PNG screenshots).
    void render_screen(gfx::Framebuffer& fb, Screen* s) const;
    // Renders one full frame of the current screen via the framebuffer
    // pipeline (dispatches to core 1).
    void render_frame() const;

private:
    static constexpr int kMaxDepth = 8;
    static constexpr uint32_t kChromePeekMs = 3'000;

    bool should_draw_status_bar(const Screen* s) const;

    Screen* stack_[kMaxDepth] = {};
    int depth_ = 0;
    bool peek_active_ = false;
    uint32_t peek_until_ms_ = 0;
};

ScreenManager& screen_manager();

}  // namespace ui
