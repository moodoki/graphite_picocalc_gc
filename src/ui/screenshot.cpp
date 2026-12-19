#include "ui/screenshot.hpp"

#include <cstdio>

#include "platform/io_scratch.hpp"
#include "platform/storage.hpp"
#include "platform/system.hpp"
#include "gfx/framebuffer.hpp"
#include "gfx/png_writer.hpp"
#include "ui/chrome.hpp"

namespace ui {

namespace {

constexpr int kMaxShots = 9999;
constexpr uint32_t kNoticeMs = 2'500;

static_assert(platform::kIoScratchBytes >= gfx::PngWriter::min_buffer(platform::kScreenW));

bool g_notice_up = false;
uint32_t g_notice_since_ms = 0;

void shot_path(int n, char* out, size_t cap) {
    std::snprintf(out, cap, "%s/shot%04d.png", kScreenshotDir, n);
}

// A number with no file. Bisects rather than counting up, because every
// probe scans the directory and a card may hold hundreds. If some have been
// deleted this may fill a gap instead of going last; it never returns a
// name that is in use. 0 if every number is taken.
int free_number() {
    char path[48];
    const auto taken = [&path](int n) {
        shot_path(n, path, sizeof(path));
        return platform::storage().file_exists(path);
    };
    int used = 0;
    int unused = 1;
    while (taken(unused)) {
        if (unused == kMaxShots) {
            return 0;
        }
        used = unused;
        unused = unused * 2 < kMaxShots ? unused * 2 : kMaxShots;
    }
    while (unused - used > 1) {
        const int mid = used + (unused - used) / 2;
        (taken(mid) ? used : unused) = mid;
    }
    return unused;
}

struct File {
    const char* path;
    size_t written;
};

// Reopening the file for each piece costs little: the pieces are ~7.5 KB,
// so most screens are two or three. It also keeps FatFs's ~600-byte file
// object off the stack while a screen renders, which 4 KB cannot spare.
bool write_piece(void* ctx, const uint8_t* data, size_t len) {
    auto* f = static_cast<File*>(ctx);
    const auto& fs = platform::storage();
    const bool ok =
        f->written == 0 ? fs.write_file(f->path, data, len) : fs.append_file(f->path, data, len);
    f->written += len;
    return ok;
}

bool encode(Screen* screen, File* file) {
    using platform::kScreenH;
    using platform::kScreenW;

    // The Pico 2 returns from a frame with core 1 still pushing it.
    gfx::display_wait_idle();

    gfx::PngWriter png(platform::io_scratch(), platform::kIoScratchBytes, &write_piece, file);
    png.begin(kScreenW, kScreenH);

    auto& fb = gfx::framebuffer();
    uint16_t* const px = gfx::scratch_pixels();
    for (int y0 = 0; y0 < kScreenH; y0 += gfx::kScratchRows) {
        const int y1 = y0 + gfx::kScratchRows < kScreenH ? y0 + gfx::kScratchRows : kScreenH;
        fb.bind(px, y0, y1);
        screen_manager().render_screen(fb, screen);
        for (int y = y0; y < y1; ++y) {
            if (!png.row(px + static_cast<ptrdiff_t>(y - y0) * kScreenW)) {
                return false;
            }
        }
    }
    return png.finish();
}

void show_notice(Screen* screen, const char* text, bool ok) {
    set_notice(text, ok);
    g_notice_up = true;
    g_notice_since_ms = platform::uptime_ms();
    screen->invalidate_band(0, kStatusBarH);
}

}  // namespace

bool is_screenshot_key(const platform::KeyEvent& ev) {
    return ev.pressed && ev.alt_held && ev.key == platform::Key::kP;
}

bool take_screenshot(const ScreenManager& mgr) {
    Screen* const screen = mgr.current();
    if (screen == nullptr) {
        return false;
    }
    if (screen->owns_display()) {
        // Nowhere to say so on screen: the panel is the script's.
        std::printf("screenshot: not available while a script's graphics are up\n");
        return false;
    }
    // A second shot straight after the first must not contain its message.
    set_notice(nullptr, true);

    if (!platform::storage().mounted()) {
        show_notice(screen, "No SD card", false);
        return false;
    }
    platform::storage().ensure_dir(kScreenshotDir);
    const int n = free_number();
    if (n == 0) {
        show_notice(screen, "Shots folder full", false);
        return false;
    }

    char path[48];
    shot_path(n, path, sizeof(path));
    File file = {path, 0};
    const uint32_t t0 = platform::uptime_ms();
    if (!encode(screen, &file)) {
        // Half a PNG is worse than none: it looks like a saved shot.
        platform::storage().delete_file(path);
        std::printf("screenshot: write failed after %u bytes\n",
                    static_cast<unsigned>(file.written));
        show_notice(screen, "Screenshot failed", false);
        return false;
    }
    std::printf("screenshot: %s, %u bytes, %lu ms\n", path, static_cast<unsigned>(file.written),
                static_cast<unsigned long>(platform::uptime_ms() - t0));

    char text[24];
    std::snprintf(text, sizeof(text), "Saved shot%04d.png", n);
    show_notice(screen, text, true);
    return true;
}

bool screenshot_tick(const ScreenManager& mgr) {
    if (!g_notice_up || platform::uptime_ms() - g_notice_since_ms < kNoticeMs) {
        return false;
    }
    g_notice_up = false;
    set_notice(nullptr, true);
    Screen* const screen = mgr.current();
    if (screen == nullptr || screen->owns_display()) {
        return false;
    }
    screen->invalidate_band(0, kStatusBarH);
    return true;
}

}  // namespace ui
