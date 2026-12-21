#pragma once

#include <cstdint>

// Board operations kept separate so the protocol can run against a simulated
// keyboard controller on a desktop.
namespace platform::standby::io {

void panel(bool on);
void delay_ms(uint32_t ms);
bool claim_pin();
bool pin_high();
void release_pin();
void wait_for_pin();  // Returns on release or after the 30 s safety check interval

}  // namespace platform::standby::io
