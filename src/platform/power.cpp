#include "platform/power.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>

extern "C" {
#include "i2ckbd/i2ckbd.h"
}

#include "platform/display.hpp"
#include "platform/keyboard.hpp"
#include "platform/standby.hpp"
#include "platform/storage.hpp"
#include "platform/system.hpp"

namespace platform::power {

namespace {

constexpr const char* kPath = "/picocalc/settings.dat";
constexpr char kMagic[4] = {'P', 'C', 'S', '1'};

struct Image {
    char magic[4];
    uint8_t lcd_level;
    uint8_t kbd_level;
    uint16_t apd_minutes;
};

Settings g_settings;
standby::Lights g_target{};
uint32_t g_last_activity_ms = 0;

// Paced STM32 write queue: bit 0 = LCD level pending, bit 1 = kbd
// level pending. One write per tick, >= 250 ms apart, bus idle only
// (the same caution battery_poll observes — a wedged STM32 needs a
// physical power cycle).
uint8_t g_pending = 0;
uint32_t g_last_write_ms = 0;
constexpr uint32_t kWriteSpacingMs = 250;

}  // namespace

Settings& settings() {
    return g_settings;
}

void request_apply() {
    g_target = {g_settings.lcd_level, g_settings.kbd_level};
    g_pending = 0b11;
}

void note_activity() {
    g_last_activity_ms = uptime_ms();
}

bool standby_due() {
    if (!keyboard().bus_idle()) {
        return false;
    }
    if (keyboard().power_requested()) {
        return true;
    }
    return keyboard().fifo_empty() && g_settings.apd_minutes > 0 &&
           uptime_ms() - g_last_activity_ms >= g_settings.apd_minutes * 60'000U;
}

void suspend() {
    // Capture the real brightness, including Alt shortcuts made since load.
    // Keep settings.dat untouched and retry failed writes on the normal queue.
    standby::Lights resume{g_settings.lcd_level, g_settings.kbd_level};
    if (!standby::run(resume)) {
        g_target = resume;
        g_pending = 0b11;
    }
    // A pending LCD write must never black out the screen after wake.
    g_target.lcd = std::max<uint8_t>(g_target.lcd, 16);
    g_settings.lcd_level = std::max<uint8_t>(g_settings.lcd_level, 16);
    keyboard().reset_after_standby();
    note_activity();
    g_last_write_ms = g_last_activity_ms;
}

void tick() {
    const uint32_t now = uptime_ms();
    if (g_last_activity_ms == 0) {
        g_last_activity_ms = now;
    }
    if (g_pending == 0) {
        return;
    }
    if (!keyboard().bus_idle() || now - g_last_write_ms < kWriteSpacingMs) {
        return;
    }
    if ((g_pending & 0b01) != 0) {
        display().set_backlight(g_target.lcd);
        g_pending &= 0b10;
    } else {
        set_kbd_backlight(g_target.keyboard);
        g_pending = 0;
    }
    g_last_write_ms = now;
}

bool save(const Storage& storage) {
    if (!storage.mounted()) {
        return false;
    }
    Image img = {};
    std::memcpy(img.magic, kMagic, sizeof(kMagic));
    img.lcd_level = g_settings.lcd_level;
    img.kbd_level = g_settings.kbd_level;
    img.apd_minutes = g_settings.apd_minutes;
    return storage.write_file(kPath, reinterpret_cast<const uint8_t*>(&img), sizeof(img));
}

bool load(const Storage& storage) {
    if (!storage.mounted()) {
        return false;
    }
    Image img = {};
    const int n = storage.read_file(kPath, reinterpret_cast<uint8_t*>(&img), sizeof(img));
    if (n != static_cast<int>(sizeof(img)) || std::memcmp(img.magic, kMagic, sizeof(kMagic)) != 0) {
        return true;  // No/old file: keep the STM32's own boot defaults
    }
    g_settings.lcd_level = std::max<uint8_t>(img.lcd_level, 16);
    g_settings.kbd_level = img.kbd_level;
    g_settings.apd_minutes = img.apd_minutes;
    request_apply();
    return true;
}

}  // namespace platform::power
