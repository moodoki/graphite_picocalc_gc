#include "platform/standby.hpp"

#include "platform/standby_io.hpp"
#include "platform/system.hpp"

namespace platform::standby {
namespace {

constexpr uint8_t kLcd = 0x05;
constexpr uint8_t kKeyboard = 0x0a;
constexpr uint8_t kFifo = 0x09;
constexpr uint8_t kOff = 0x0e;
constexpr uint8_t kWrite = 0x80;
constexpr uint16_t kOnOffPressed = 0x9101;
constexpr int kFifoCapacity = 31;
constexpr uint32_t kPollMs = 200;

// Optional southbridge protocol. An ordinary keyboard has no such register.
// A write is safe only after an exact register + ready signature.
constexpr uint8_t kStandby = 0x0f;
constexpr uint8_t kCancel = 0x50;
constexpr uint8_t kPull = 0x51;
constexpr uint8_t kRelease = 0x52;
constexpr uint8_t kArm = 0x53;
constexpr uint8_t kPoll = 0x54;

constexpr int kReady = 0xd0;
constexpr int kTestLow = 0xd1;
constexpr int kTestHigh = 0xd2;
constexpr int kArmed = 0xd3;
// 0xd4 indicates a latched wake. Leave the loop on wake or protocol failure.
constexpr int kBus = 0xd5;

int value(uint8_t reg, uint8_t arg = 0) {
    const int reply = stm32_exchange(reg, arg);
    return reply >= 0 && (reply & 0xff) == (reg & 0x7f) ? reply >> 8 : -1;
}

int command(uint8_t cmd) {
    return value(kStandby | kWrite, cmd);
}

int darken() {
    const int level = value(kLcd | kWrite);
    // The stock firmware clamps a request for zero to its minimum.
    if ((level != 0 && level != 16) || value(kKeyboard | kWrite) != 0) {
        return -1;
    }
    return level;
}

bool keep_dark(int minimum) {
    // Stock firmware handles the Alt shortcuts locally. Only write
    // brightness again if a shortcut actually turned a light back on.
    const int lcd = value(kLcd);
    const int kbd = value(kKeyboard);
    if (lcd < 0 || kbd < 0) {
        return false;
    }
    return (lcd == minimum && kbd == 0) || darken() == minimum;
}

void wait_for_key(int minimum) {
    uint32_t last_check = uptime_ms();
    unsigned failures = 0;
    for (;;) {
        const uint32_t start = uptime_ms();
        for (int i = 0; i < kFifoCapacity; ++i) {
            const int event = stm32_exchange(kFifo);
            if (event == kOnOffPressed) {
                return;
            }
            const int state = event & 0xff;
            if (event < 0 || (event != 0 && (state < 1 || state > 3 || (event >> 8) == 0))) {
                if (++failures == 4) {
                    return;
                }
                break;
            }
            failures = 0;
            if (event == 0) {
                break;
            }
        }
        // Alt shortcuts on a stock controller can light the panel locally.
        if (uptime_ms() - last_check >= 1000) {
            last_check = uptime_ms();
            if (!keep_dark(minimum)) {
                return;
            }
        }
        const uint32_t elapsed = uptime_ms() - start;
        const uint32_t interval = failures != 0 ? 50 : kPollMs;
        if (elapsed < interval) {
            io::delay_ms(interval - elapsed);
        }
    }
}

int arm(bool pin) {
    // GP9 shares a UART line. Prove it follows the controller in both
    // directions before relying on its level. Never drive it from the Pico.
    if (!pin) {
        const int reply = command(kPoll);
        return reply < 0 ? value(kStandby) : reply;
    }
    if (!io::pin_high() || command(kPull) != kTestLow || io::pin_high() ||
        command(kRelease) != kTestHigh || !io::pin_high()) {
        return command(kCancel) == kReady ? command(kPoll) : -1;
    }
    const int reply = command(kArm);
    // A failed read does not mean the ARM write failed. The button may
    // already be latched. Don't clear it by starting another negotiation.
    return reply < 0 ? value(kStandby) : reply;
}

void wait_for_controller() {
    const bool pin = io::claim_pin();
    uint32_t last = uptime_ms();
    int state = arm(pin);
    while (state == kArmed || state == kBus) {
        if (state == kArmed && pin) {
            if (!io::pin_high()) {
                io::wait_for_pin();
            }
        } else {
            const uint32_t elapsed = uptime_ms() - last;
            if (elapsed < kPollMs) {
                io::delay_ms(kPollMs - elapsed);
            }
        }
        last = uptime_ms();
        // Verify even a rising edge. A disconnected wire is not a button.
        state = value(kStandby);
        for (int attempt = 1; state < 0 && attempt < 3; ++attempt) {
            io::delay_ms(10);
            state = value(kStandby);
        }
        if (state == kArmed && (!pin || io::pin_high())) {
            state = command(kPoll);
        }
    }
    // Both wake and failure must hand the keyboard back to the application.
    command(kCancel);
    if (pin) {
        io::release_pin();
    }
}

}  // namespace

void power_off() {
    // Stock 1.7 clamps a two-second request to six seconds. Even if the
    // reply is lost, the controller may be counting down. Keep the bus
    // and SD idle for the full interval and never resend the command.
    stm32_exchange(kOff | kWrite, 2);
    io::delay_ms(7000);
}

bool run(Lights& resume) {
    const int lcd = value(kLcd);
    const int kbd = value(kKeyboard);
    if (lcd < 0 || kbd < 0) {
        return false;
    }
    resume = {static_cast<uint8_t>(lcd < 16 ? 16 : lcd), static_cast<uint8_t>(kbd)};
    const int minimum = darken();
    if (minimum >= 0) {
        io::panel(false);  // DISPOFF retains the ST7365P frame in GRAM
        if (value(kStandby) == kReady) {
            wait_for_controller();
        } else {
            wait_for_key(minimum);
        }
        io::panel(true);
    }
    // Try both writes even if the first one fails.
    const int screen = value(kLcd | kWrite, resume.lcd);
    const int keys = value(kKeyboard | kWrite, resume.keyboard);
    return screen == resume.lcd && keys == resume.keyboard;
}

}  // namespace platform::standby
