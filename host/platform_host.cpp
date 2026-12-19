// The platform:: seam's host half, minus display (display_headless.cpp)
// and storage (6.4.2). Phase 6.4.0.
//
// Every backend here is a stub, and each one is a stub for a stated
// reason rather than because it was easy: the host has no STM32, no
// battery, no watchdog and no second core. Spec section 3.5 is blunt that
// this is a development instrument and not a fidelity emulator, and these
// files are where that is literally true -- read them before trusting a
// host result about power, faults or stack depth.

#include <sys/resource.h>

#include <chrono>
#include <cmath>
#include <cstring>

#include "platform/fault.hpp"
#include "platform/keyboard.hpp"
#include "platform/platform.hpp"
#include "platform/power.hpp"
#include "platform/psram.hpp"
#include "platform/storage.hpp"
#include "platform/system.hpp"

namespace host {

namespace {
// -1 is the interface's own "unavailable"; see read_battery_info() below.
int g_battery_percent = -1;
}  // namespace

void set_battery_percent(int percent) {
    g_battery_percent = percent;
}

}  // namespace host

namespace platform {

// ---- system ----

uint64_t uptime_us() {
    // Monotonic and process-relative, matching time_us_64()'s contract of
    // "microseconds since the thing started running".
    static const auto t0 = std::chrono::steady_clock::now();
    const auto dt = std::chrono::steady_clock::now() - t0;
    return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(dt).count());
}

uint32_t uptime_ms() {
    return static_cast<uint32_t>(uptime_us() / 1000u);
}

BatteryInfo read_battery_info() {
    // -1 is the interface's own "unavailable", so the status bar renders
    // the no-battery case rather than an invented percentage. A desktop
    // reporting a plausible-looking charge would be a small lie in the
    // one place a screenshot is meant to be evidence.
    //
    // --battery overrides it, explicitly and per run. "--" is the NARROWEST
    // thing the bar ever shows there, so without it every title was tested
    // with up to 16 px more room than a board gives it.
    BatteryInfo info;
    info.percent = host::g_battery_percent;
    return info;
}

BatteryInfo battery_status() {
    return read_battery_info();
}

BatteryInfo battery_poll() {
    return read_battery_info();
}

float die_temp_c() {
    return std::nanf("");
}

// ---- fault ----

bool take_prior_fault(FaultInfo* /*out*/) {
    return false;  // No watchdog, no persisted crash record.
}

void clear_fault_streak() {}

void paint_stack() {}

uint32_t stack_peak_used() {
    return 0;
}

// Set by host::set_stack_top() from main, before anything else runs.
char* g_stack_top = nullptr;  // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

char* stack_top() {
    return g_stack_top;
}


uint32_t stack_total() {
    // The host's real main-thread stack, from getrlimit -- not the Pico's
    // 4 KB, and NOT zero.
    //
    // Zero was the first attempt, reasoning that a host screenshot of the
    // diagnostics screen should not claim SRAM the machine does not have.
    // That was the wrong answer to the right worry: this function reports a
    // fact about the platform it is compiled for, and on a desktop zero is
    // simply false. It also hung the build -- MicroPython derives its
    // recursion limit from here, so a budget of zero made mp_cstack_check
    // fail on its first call, and the raise happened while printing the
    // exception that raise produced.
    //
    // Section 3.5 still holds: the Pico 1's 15.2 KB of free SRAM is the
    // constraint that has bitten this project hardest and the host cannot
    // feel it. The way to be honest about that is to report the host's own
    // number, not to report a number that is true nowhere.
    static const uint32_t total = [] {
        rlimit rl{};
        if (::getrlimit(RLIMIT_STACK, &rl) == 0 && rl.rlim_cur != RLIM_INFINITY &&
            rl.rlim_cur > 0) {
            // Capped: the figure feeds a recursion budget, and a 64 MB
            // ulimit should not become a 64 MB licence to recurse.
            constexpr rlim_t kCap = 8u * 1024 * 1024;
            return static_cast<uint32_t>(rl.rlim_cur < kCap ? rl.rlim_cur : kCap);
        }
        return static_cast<uint32_t>(8u * 1024 * 1024);
    }();
    return total;
}

// ---- power ----

namespace power {

Settings& settings() {
    static Settings s;
    return s;
}

void request_apply() {}

void tick() {}

bool note_key(bool /*pressed*/) {
    return false;  // Never asleep, so no key is ever swallowed as a wake.
}

bool asleep() {
    return false;
}

bool save(const Storage& /*storage*/) {
    return false;
}

bool load(const Storage& /*storage*/) {
    return false;
}

}  // namespace power

// ---- psram ----
//
// math::psram_backend is the seam the array/list stack actually uses, and
// psram_arena.cpp implements that over malloc. This class is the lower
// layer, referenced only by the firmware's boot self-test, so on host it
// reports absent rather than pretending to be an 8 MB device.

bool Psram::init() {
    ok_ = false;
    return false;
}

bool Psram::reinit() {
    return false;
}

uint32_t Psram::alloc(size_t /*bytes*/, size_t /*alignment*/) {
    return kInvalid;
}

void Psram::reset() {
    next_ = 0;
}

void Psram::write_word(uint32_t /*addr*/, uint32_t /*value*/) {}

uint32_t Psram::read_word(uint32_t /*addr*/) {
    return 0;
}

void Psram::write(uint32_t /*addr*/, const uint8_t* /*data*/, size_t /*len*/) {}

void Psram::read(uint32_t /*addr*/, uint8_t* data, size_t len) {
    if (data != nullptr && len > 0) {
        std::memset(data, 0, len);
    }
}

Psram& psram() {
    static Psram instance;
    return instance;
}

// ---- init ----

}  // namespace platform

namespace host {

// MicroPython's GC scans for roots from the stack top DOWN to the current
// stack pointer, so this address must be above every frame a script can run
// in -- otherwise the scan range is empty or inverted and live objects get
// collected. On the board that is guaranteed by construction: __StackTop is
// the top of a linker-defined bank.
//
// A desktop has no such address, so main() captures one from its own frame
// before anything else runs. The obvious shortcut -- grabbing it lazily on
// first call -- is WRONG in a way that compiles and mostly works: the
// address would come from whatever frame happened to ask first, which is
// deeper than main, so every later frame would sit above the "top".
void set_stack_top(char* addr) {
    platform::g_stack_top = addr;
}

}  // namespace host

namespace host {
void request_exit();
}

namespace platform {

void reboot_bootloader() {
    host::request_exit();
}

InitStatus init() {
    // Same order as platform.cpp, so the host's bring-up reads against
    // the firmware's. Keyboard first is a hardware constraint there (the
    // backlight needs the I2C bus up) and free here; keeping it costs
    // nothing and keeps the two sequences comparable.
    InitStatus status;
    keyboard().init();
    status.keyboard = true;
    display().init();
    status.display = true;
    status.psram = psram().init();
    status.storage = storage().init();
    return status;
}

}  // namespace platform
