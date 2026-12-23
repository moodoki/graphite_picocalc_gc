#include "platform/standby_io.hpp"

#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/spi.h"
#include "hardware/structs/pads_bank0.h"
#include "hardware/structs/watchdog.h"
#include "hardware/sync.h"
#include "pico/multicore.h"
#include "pico/stdio_usb.h"
#include "pico/time.h"

#include "config.hpp"
#include "platform/standby.hpp"

#if PICOCALC_PICO1
#include "hardware/pio.h"
#include "hardware/pwm.h"
#include "hardware/structs/clocks.h"
#include "hardware/structs/scb.h"
#endif

extern "C" {
#include "lcdspi/lcdspi.h"
}

namespace platform::standby {

// A zero FIFO word is reserved for standby. Core 0 has already drained
// every strip/frame acknowledgement. Return one ack at each boundary.
void __not_in_flash_func(park_display)() {
#if PICOCALC_PICO1
    const uint32_t saved = scb_hw->scr;
    scb_hw->scr = saved | M0PLUS_SCR_SLEEPDEEP_BITS;
    __dsb();
#endif
    multicore_fifo_push_blocking_inline(0);
    (void)multicore_fifo_pop_blocking_inline();
#if PICOCALC_PICO1
    scb_hw->scr = saved;
    __dsb();
#endif
    multicore_fifo_push_blocking_inline(0);
}

namespace io {
namespace {

constexpr uint kPin = 9;
uint32_t g_saved_pad;
bool g_bank_enabled;

void on_pin() {
    if ((gpio_get_irq_event_mask(kPin) & GPIO_IRQ_EDGE_RISE) != 0) {
        gpio_acknowledge_irq(kPin, GPIO_IRQ_EDGE_RISE);
        __sev();
    }
}

int64_t on_check(alarm_id_t /*alarm*/, void* /*user_data*/) {
    __sev();
    return 0;
}

void wait_until_released(absolute_time_t deadline) {
    // A short press stays latched until the host acknowledges it. Both
    // callbacks signal an event even if they run just before the WFE.
    while (!gpio_get(kPin) && !time_reached(deadline)) {
        __wfe();
    }
}

#if PICOCALC_PICO1
bool can_gate_clocks() {
    if (stdio_usb_connected() || (watchdog_hw->ctrl & WATCHDOG_CTRL_ENABLE_BITS) ||
        spi_is_busy(spi0) || spi_is_busy(spi1)) {
        return false;
    }
    for (uint ch = 0; ch < NUM_DMA_CHANNELS; ++ch) {
        if (dma_channel_is_busy(ch)) {
            return false;
        }
    }
    return true;
}

void sleep_until_released(absolute_time_t deadline) {
    multicore_fifo_push_blocking(0);
    (void)multicore_fifo_pop_blocking();

    const uint32_t saved_ctrl = scb_hw->scr;
    const uint32_t saved0 = clocks_hw->sleep_en0;
    const uint32_t saved1 = clocks_hw->sleep_en1;
    // The timer is the independent wake path. Keep USB hot-plug and
    // enabled state machines (notably the PSRAM interface) clocked.
    uint32_t mask = CLOCKS_SLEEP_EN0_CLK_SYS_IO_BITS | CLOCKS_SLEEP_EN0_CLK_SYS_PADS_BITS |
                    CLOCKS_SLEEP_EN0_CLK_SYS_SIO_BITS | CLOCKS_SLEEP_EN0_CLK_SYS_RTC_BITS |
                    CLOCKS_SLEEP_EN0_CLK_RTC_RTC_BITS;
    if (pio0->ctrl & PIO_CTRL_SM_ENABLE_BITS) {
        mask |= CLOCKS_SLEEP_EN0_CLK_SYS_PIO0_BITS;
    }
    if (pio1->ctrl & PIO_CTRL_SM_ENABLE_BITS) {
        mask |= CLOCKS_SLEEP_EN0_CLK_SYS_PIO1_BITS;
    }
    if (pwm_hw->en) {
        mask |= CLOCKS_SLEEP_EN0_CLK_SYS_PWM_BITS;
    }
    clocks_hw->sleep_en0 = mask;
    clocks_hw->sleep_en1 =
        CLOCKS_SLEEP_EN1_CLK_SYS_TIMER_BITS | CLOCKS_SLEEP_EN1_CLK_SYS_WATCHDOG_BITS |
        CLOCKS_SLEEP_EN1_CLK_SYS_USBCTRL_BITS | CLOCKS_SLEEP_EN1_CLK_USB_USBCTRL_BITS;
    scb_hw->scr = saved_ctrl | M0PLUS_SCR_SLEEPDEEP_BITS;
    __dsb();
    wait_until_released(deadline);
    scb_hw->scr = saved_ctrl;
    clocks_hw->sleep_en0 = saved0;
    clocks_hw->sleep_en1 = saved1;
    __dsb();

    multicore_fifo_push_blocking(0);
    (void)multicore_fifo_pop_blocking();
}
#endif

}  // namespace

void panel(bool on) {
    spi_write_command(on ? TFT_DISPON : TFT_DISPOFF);
}

void delay_ms(uint32_t ms) {
    sleep_ms(ms);
}

bool claim_pin() {
    const auto function = gpio_get_function(kPin);
    if ((function != GPIO_FUNC_NULL && function != GPIO_FUNC_SIO) || gpio_get_dir(kPin) ||
        irq_get_exclusive_handler(IO_IRQ_BANK0)) {
        return false;
    }
    for (const auto& bank : io_bank0_hw->irq_ctrl) {
        if (bank.inte[kPin / 8] & (0xfU << (4 * (kPin % 8)))) {
            return false;
        }
    }
    g_saved_pad = pads_bank0_hw->io[kPin];
    gpio_set_input_enabled(kPin, true);
    gpio_pull_up(kPin);
#if PICOCALC_PICO2
    hw_clear_bits(&pads_bank0_hw->io[kPin], PADS_BANK0_GPIO0_ISO_BITS);
#endif
    busy_wait_us(50);
    g_bank_enabled = irq_is_enabled(IO_IRQ_BANK0);
    return true;
}

bool pin_high() {
    return gpio_get(kPin);
}

void release_pin() {
    pads_bank0_hw->io[kPin] = g_saved_pad;
}

void wait_for_pin() {
    const auto deadline = make_timeout_time_ms(30'000);
    const auto alarm = add_alarm_at(deadline, on_check, nullptr, false);
    if (alarm <= 0) {
        sleep_ms(200);  // No safety timer available. Check the register instead.
        return;
    }
    gpio_add_raw_irq_handler(kPin, on_pin);
    gpio_set_irq_enabled(kPin, GPIO_IRQ_EDGE_RISE, true);
    irq_set_enabled(IO_IRQ_BANK0, true);
#if PICOCALC_PICO1
    if (can_gate_clocks()) {
        sleep_until_released(deadline);
    } else
#endif
    {
        wait_until_released(deadline);
    }
    gpio_set_irq_enabled(kPin, GPIO_IRQ_EDGE_RISE, false);
    irq_set_enabled(IO_IRQ_BANK0, g_bank_enabled);
    gpio_remove_raw_irq_handler(kPin, on_pin);
    cancel_alarm(alarm);
}

}  // namespace io
}  // namespace platform::standby
