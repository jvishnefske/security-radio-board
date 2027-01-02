// The whole firmware, from main() (built as firmware_main()) through the
// RTOS start to the default task's LED pattern, against the fake HAL and a
// fake kernel that runs that task. The task never returns: the test checks
// the LEDs at every yield and ends the program after two full cycles.
#include <array>
#include <cstdlib>

#include "check.h"
#include "firmware.h"

namespace {

Checker &expect() {
    static Checker checker;
    return checker;
}

struct Led {
    GPIO_TypeDef *port;
    uint32_t pin;
};

// Bit n of the Gray code drives led(7 - n), as freertos.c's toggle_led does.
// Built on first use: the pins come from firmware.c, another translation unit.
const std::array<Led, 7> &by_bit() {
    static const std::array<Led, 7> leds{{{GPIOD, firmware_led7_pin},
                                          {GPIOE, firmware_led6_pin},
                                          {GPIOE, firmware_led5_pin},
                                          {GPIOE, firmware_led4_pin},
                                          {GPIOD, firmware_led3_pin},
                                          {GPIOD, firmware_led2_pin},
                                          {GPIOD, firmware_led1_pin}}};
    return leds;
}

bool lit(const Led &led) { return (led.port->ODR & led.pin) != 0; }

unsigned gray(unsigned n) { return (n ^ (n >> 1)) & 0x7fU; }

/**
 * After step k the LEDs are all on except the one for the bit that changed
 * last: toggling the new bit and, back, the previous one walks a single
 * dark LED through the seven in Gray-code order.
 */
void check_leds() {
    const auto steps = static_cast<unsigned>(fake_rtos().yields);
    const unsigned changed = steps == 1 ? 0 : gray(steps - 1) ^ gray(steps - 2);
    for (unsigned bit = 0; bit < by_bit().size(); bit++) {
        const bool dark = (changed & (1U << bit)) != 0;
        if (lit(by_bit()[bit]) == dark) {
            expect()(false, "exactly the LED of the last changed Gray-code bit is dark");
            return;
        }
    }
}

[[noreturn]] void finish() {
    expect()(fake_hal().core.hal_init_calls == 1, "main() initialises the HAL once");
    expect()(fake_hal().rcc.osc.PLL.PLLMUL == RCC_PLL_MUL9, "and configures the system clock");
    expect()(fake_hal().periph.uart != nullptr && fake_hal().periph.spi != nullptr && fake_hal().periph.iwdg != nullptr,
             "and USART1, SPI2 and the watchdog");
    expect()(fake_rtos().kernel_started == 1 && fake_rtos().thread != nullptr, "then starts the kernel with one task");
    expect()(fake_rtos().thread != nullptr && fake_rtos().thread->stacksize == 128 &&
                 fake_rtos().thread->tpriority == osPriorityNormal,
             "the default task: 128 words of stack, normal priority");
    if (expect().failures() != 0) {
        std::cerr << expect().failures() << " expectation(s) failed\n";
        std::exit(EXIT_FAILURE);
    }
    std::cout << "firmware test passed after " << fake_rtos().yields << " task steps\n";
    std::exit(EXIT_SUCCESS);
}

} // namespace

int main() {
    fake_hal_reset();
    fake_rtos().on_yield = &check_leds;
    fake_rtos().yield_limit = 2 * 128 + 3; // two full Gray-code cycles and a bit
    fake_rtos().at_yield_limit = &finish;
    firmware_main();
    expect()(false, "the default task never returns");
    return EXIT_FAILURE;
}
