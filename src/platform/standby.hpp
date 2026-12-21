#pragma once

#include <cstdint>

namespace platform::standby {

struct Lights {
    uint8_t lcd;
    uint8_t keyboard;
};

// Run on core 0 between frames, with the keyboard bus and display idle.
// A false result asks the caller to retry light restoration.
bool run(Lights& resume);

// Request shutdown once. A return means power is still present.
void power_off();

// Core 1 handles the reserved display FIFO message between DMA jobs.
void park_display();

}  // namespace platform::standby
