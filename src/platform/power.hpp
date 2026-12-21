#pragma once

#include <cstdint>

namespace platform {

class Storage;

// Standby is only entered by the main loop, between application calls.
namespace power {

struct Settings {
    uint8_t lcd_level = 255;   // LCD backlight while awake (STM32 reg 0x05)
    uint8_t kbd_level = 0;     // Keyboard backlight (STM32 reg 0x0A)
    uint16_t apd_minutes = 5;  // Standby timeout; 0 = never
};

Settings& settings();

// Ask tick() to push the current levels to the hardware (settings
// screen edits, post-load). Writes happen one per tick, paced.
void request_apply();

// Apply settings only on an idle bus. Wait for any pending key read
// before taking exclusive control of the STM32 for standby.
void tick();
void note_activity();
bool standby_due();
void suspend();

// Persistence: /picocalc/settings.dat (magic PCS1). load() applies the
// levels only when a valid file exists (a fresh unit keeps the STM32's
// own boot defaults untouched). False = storage not ready, retry.
bool save(const Storage& storage);
bool load(const Storage& storage);

}  // namespace power

}  // namespace platform
