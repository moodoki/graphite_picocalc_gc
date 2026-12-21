// Simulate the controller, including stock brightness clamping, a busy
// UART, a pending power press and a lost reply. No RP2040 headers needed.
#include <cassert>
#include <cstdint>
#include <cstdio>

#include "platform/standby.hpp"
#include "platform/standby_io.hpp"
#include "platform/system.hpp"

namespace {
struct Controller {
    bool compatible = true;
    bool supports_zero = false;
    bool pin_available = true;
    bool stuck_high = false;
    bool lose_arm_reply = false;
    bool early_press = false;
    bool lose_off_reply = false;
    bool missing_lcd = false;
    bool reject_restore = false;
    bool display = true;
    bool pin_in_use = false;
    int lcd = 128;
    int keyboard = 64;
    int state = 0xd0;
    int waits = 0;
    int fifo = 0;
    int writes = 0;
    int checks = 0;
    int reads_until_press = 0;
    int failed_fifo = 0;
    uint32_t now = 0;
    uint32_t last_fifo = 0;
} board;
}  // namespace

namespace platform {
uint32_t uptime_ms() {
    return board.now;
}

int stm32_exchange(uint8_t reg, uint8_t arg) {
    auto& b = board;
    assert(++b.checks < 120);  // Detect accidental infinite waits
    b.now += 25;
    switch (reg) {
        case 0x8e:
            assert(arg == 2 && b.display && !b.pin_in_use);
            ++b.writes;
            return b.lose_off_reply ? -1 : 0x010e;
        case 0x85:
            if (arg && b.reject_restore) {
                return -1;
            }
            ++b.writes;
            b.lcd = arg == 0 && !b.compatible && !b.supports_zero ? 16 : arg;
            [[fallthrough]];
        case 0x05:
            return b.missing_lcd ? -1 : (b.lcd << 8) | 5;
        case 0x8a:
            b.keyboard = arg;
            [[fallthrough]];
        case 0x0a:
            return (b.keyboard << 8) | 10;
        case 0x09:
            assert(!b.compatible && !b.display);
            ++b.fifo;
            if (b.supports_zero && b.fifo == 2) {
                b.lcd = 16;  // Alt+. while a pre-GP9 controller is asleep
            }
            if (b.failed_fifo > 0) {
                --b.failed_fifo;
                return -1;
            }
            if (b.fifo > b.reads_until_press) {
                return 0x9101;
            }
            if (b.reads_until_press == 30) {
                return b.fifo % 2 ? 0x4101 : 0x9103;  // A, ON/OFF release
            }
            if (b.last_fifo != 0) {
                assert(b.now - b.last_fifo == 200);
            }
            b.last_fifo = b.now;
            return 0;
        case 0x8f:
            assert(b.compatible && !b.display);
            if (arg == 0x50) {
                b.state = 0xd0;
            } else if (arg == 0x54) {
                b.state = 0xd5;
            } else {
                assert(arg == b.state - 0x80 + 1);
                ++b.state;
                if (arg == 0x53) {
                    if (b.early_press) {
                        b.state = 0xd4;
                    }
                    if (b.lose_arm_reply) {
                        return -1;
                    }
                }
            }
            [[fallthrough]];
        case 0x0f:
            if (b.state == 0xd5 && reg == 0x0f) {
                b.state = 0xd4;
            }
            return b.compatible ? (b.state << 8) | 15 : 0;
        default:
            assert(false);
            return -1;
    }
}

namespace standby::io {
void delay_ms(uint32_t ms) {
    board.now += ms;
}
bool claim_pin() {
    board.pin_in_use = board.pin_available;
    return board.pin_in_use;
}
bool pin_high() {
    assert(board.pin_in_use);
    return board.stuck_high || (board.state != 0xd1 && board.state != 0xd3);
}
void release_pin() {
    assert(board.pin_in_use);
    board.pin_in_use = false;
}
void panel(bool on) {
    assert(board.display != on);
    if (!on) {
        assert(board.keyboard == 0 && (board.lcd == 0 || board.lcd == 16));
    }
    board.display = on;
}
void wait_for_pin() {
    assert(!board.display && board.pin_in_use && board.state == 0xd3);
    board.now += 30000;
    if (++board.waits == 2) {
        board.state = 0xd4;
    }
}
}  // namespace standby::io
}  // namespace platform

int main() {
    platform::standby::Lights lights{};
    for (int i = 0; i < 5; ++i) {
        board = {};
        board.lcd = 0;
        board.keyboard = 0;
        board.pin_available = i != 1;
        board.stuck_high = i == 2;
        board.lose_arm_reply = i == 3;
        board.early_press = i == 4;
        assert(platform::standby::run(lights));
        assert(board.lcd == 16 && lights.lcd == 16 && board.keyboard == 0);
        assert(board.state == 0xd0 && board.display && !board.pin_in_use && board.fifo == 0);
        assert(board.waits == ((i == 0 || i == 3) ? 2 : 0));
    }
    board = {};
    board.compatible = false;
    board.reads_until_press = 30;
    assert(platform::standby::run(lights));
    assert(board.fifo == 31 && board.now < 1200 && board.keyboard == 64 && board.lcd == 128);
    board = {};
    board.compatible = false;
    board.reads_until_press = 9;
    assert(platform::standby::run(lights));
    assert(board.writes == 2 && board.fifo == 10);
    board = {};
    board.compatible = false;
    board.supports_zero = true;
    board.reads_until_press = 9;
    assert(platform::standby::run(lights));
    assert(board.writes == 3 && board.lcd == 128);
    board = {};
    board.compatible = false;
    board.failed_fifo = 4;
    assert(platform::standby::run(lights));
    assert(board.fifo == 4 && board.display && board.lcd == 128);
    board = {};
    board.missing_lcd = true;
    assert(!platform::standby::run(lights));
    assert(board.writes == 0 && board.display);
    board = {};
    board.reject_restore = true;
    assert(!platform::standby::run(lights));
    assert(board.keyboard == 64 && board.display && !board.pin_in_use && lights.lcd == 128);
    for (int i = 0; i < 2; ++i) {
        board = {};
        board.lose_off_reply = i != 0;
        platform::standby::power_off();
        assert(board.checks == 1 && board.writes == 1 && board.now >= 7000);
    }
    std::puts("Standby and power-off tests passed");
}
