#pragma once

#include "ui/screen.hpp"

namespace apps {

// Mode screen (task 5.3): angle mode, display format, fix digits, graph
// mode (minimal task 2.22 pull — Function/Parametric), number mode
// (Phase 4C, task 4C.9), and a reboot-to-bootloader action for
// flashing (task 5.8).
class ModeScreen : public ui::Screen {
public:
    bool on_key(const platform::KeyEvent& ev) override;
    void render(gfx::Framebuffer& fb) override;
    const char* status_title(char* /*buf*/, std::size_t /*cap*/) const override { return "MODE"; }

private:
    static constexpr int kNumRows = 7;
    int selected_ = 0;

    void adjust(int dir) const;
};

ModeScreen& mode_screen();

}  // namespace apps
