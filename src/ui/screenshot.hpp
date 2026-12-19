#pragma once

#include "platform/keyboard.hpp"
#include "ui/screen_manager.hpp"

namespace ui {

// Save the current screen to the card as a PNG (#19).
//
// Works by drawing the screen again, a strip at a time, into a buffer that
// goes to the encoder instead of the panel. So it needs no frame in memory
// and no PSRAM, and is the same code on both boards.
//
// LIMITATION: a Python script's graphics cannot be captured. They are drawn
// straight onto the panel, outside any Screen's render(), so there is
// nothing to draw again -- see Screen::owns_display().

constexpr char kScreenshotDir[] = "/picocalc/screenshots";

// Alt+P, on every screen. Checked by the main loop before the screen sees
// the key.
bool is_screenshot_key(const platform::KeyEvent& ev);

// Blocks until the file is written. Reports through the status bar, and
// leaves the current screen marked for that repaint. Returns false if no
// file was saved.
//
// Call only from the main loop: it borrows the render strips and
// io_scratch, so neither a render nor another I/O path may be on the stack.
bool take_screenshot(const ScreenManager& mgr);

// Takes the status-bar message down when its time is up. True if the
// screen needs a repaint.
bool screenshot_tick(const ScreenManager& mgr);

}  // namespace ui
