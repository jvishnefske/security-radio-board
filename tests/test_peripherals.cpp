// The CubeMX peripheral set-up in Src/ (clocks, GPIO, SPI2, USART1, IWDG,
// the TIM8 time base, interrupts) against the recording fake HAL: each
// peripheral must be configured as security-radio-board.ioc describes.
#include <array>
#include <cstdlib>

#include "check.h"
#include "firmware.h"

namespace {

bool clock_on(int clock) { return (fake_hal().rcc.clocks & (1U << clock)) != 0; }

/** The GPIO_Init call for pins on port, or nullptr. */
const GPIO_InitTypeDef *gpio_init_of(const GPIO_TypeDef *port, uint32_t pins) {
    for (int i = 0; i < fake_hal().gpio.init_count; i++) {
        if (fake_hal().gpio.inits[i].port == port && fake_hal().gpio.inits[i].init.Pin == pins) {
            return &fake_hal().gpio.inits[i].init;
        }
    }
    return nullptr;
}

int priority_of(IRQn_Type irq) { return fake_hal().core.irq_priority[fake_irq_index(irq)]; }

void test_gpio(Checker &expect) {
    fake_hal_reset();
    GPIOD->ODR = 0xffff;
    GPIOE->ODR = 0xffff;
    MX_GPIO_Init();
    expect(clock_on(FAKE_CLOCK_GPIOA) && clock_on(FAKE_CLOCK_GPIOB) && clock_on(FAKE_CLOCK_GPIOD) &&
               clock_on(FAKE_CLOCK_GPIOE),
           "the GPIO ports in use are clocked");
    const GPIO_InitTypeDef *port_e = gpio_init_of(GPIOE, firmware_led4_pin | firmware_led5_pin | firmware_led6_pin);
    const GPIO_InitTypeDef *port_d =
        gpio_init_of(GPIOD, firmware_led7_pin | firmware_led1_pin | firmware_led2_pin | firmware_led3_pin);
    expect(port_e != nullptr && port_e->Mode == GPIO_MODE_OUTPUT_PP && port_e->Speed == GPIO_SPEED_FREQ_LOW,
           "LEDs 4 to 6 are slow push-pull outputs on port E");
    expect(port_d != nullptr && port_d->Mode == GPIO_MODE_OUTPUT_PP && port_d->Speed == GPIO_SPEED_FREQ_LOW,
           "LEDs 1 to 3 and 7 are slow push-pull outputs on port D");
    expect((GPIOE->ODR & (firmware_led4_pin | firmware_led5_pin | firmware_led6_pin)) == 0, "port E LEDs start low");
    expect((GPIOD->ODR & (firmware_led7_pin | firmware_led1_pin | firmware_led2_pin | firmware_led3_pin)) == 0,
           "port D LEDs start low");
    expect((GPIOD->ODR & GPIO_PIN_8) != 0, "pins that are not LEDs are left alone");
}

void test_spi(Checker &expect) {
    fake_hal_reset();
    MX_SPI2_Init();
    expect(fake_hal().periph.spi == firmware_hspi2() && firmware_hspi2()->Instance == SPI2, "SPI2 is initialised");
    expect(firmware_hspi2()->Init.Mode == SPI_MODE_MASTER && firmware_hspi2()->Init.Direction == SPI_DIRECTION_2LINES,
           "full-duplex master");
    expect(firmware_hspi2()->Init.DataSize == SPI_DATASIZE_8BIT && firmware_hspi2()->Init.FirstBit == SPI_FIRSTBIT_MSB,
           "8-bit, MSB first");
    expect(firmware_hspi2()->Init.CLKPolarity == SPI_POLARITY_LOW && firmware_hspi2()->Init.CLKPhase == SPI_PHASE_1EDGE,
           "SPI mode 0");
    expect(firmware_hspi2()->Init.NSS == SPI_NSS_HARD_OUTPUT &&
               firmware_hspi2()->Init.BaudRatePrescaler == SPI_BAUDRATEPRESCALER_2,
           "hardware NSS, clock divided by 2");
    expect(firmware_hspi2()->Init.CRCCalculation == SPI_CRCCALCULATION_DISABLE &&
               firmware_hspi2()->Init.CRCPolynomial == 10,
           "no CRC");
    expect(clock_on(FAKE_CLOCK_SPI2), "the SPI2 clock is on");
    const GPIO_InitTypeDef *outputs = gpio_init_of(GPIOB, GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_15);
    const GPIO_InitTypeDef *miso = gpio_init_of(GPIOB, GPIO_PIN_14);
    expect(outputs != nullptr && outputs->Mode == GPIO_MODE_AF_PP && outputs->Speed == GPIO_SPEED_FREQ_HIGH,
           "NSS, SCK and MOSI are fast alternate-function outputs");
    expect(miso != nullptr && miso->Mode == GPIO_MODE_INPUT && miso->Pull == GPIO_NOPULL, "MISO is a floating input");

    HAL_SPI_MspDeInit(firmware_hspi2());
    expect(!clock_on(FAKE_CLOCK_SPI2), "deinit stops the SPI2 clock");
    expect(fake_hal().gpio.deinit[1] == (GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15), "and frees its pins");

    SPI_HandleTypeDef other{};
    fake_hal_reset();
    HAL_SPI_MspInit(&other);
    HAL_SPI_MspDeInit(&other);
    expect(fake_hal().gpio.init_count == 0 && fake_hal().rcc.clocks == 0,
           "another SPI instance is not SPI2's business");
}

void test_uart(Checker &expect) {
    fake_hal_reset();
    MX_USART1_UART_Init();
    expect(fake_hal().periph.uart == firmware_huart1() && firmware_huart1()->Instance == USART1,
           "USART1 is initialised");
    expect(firmware_huart1()->Init.BaudRate == 115200 && firmware_huart1()->Init.WordLength == UART_WORDLENGTH_8B &&
               firmware_huart1()->Init.Parity == UART_PARITY_NONE &&
               firmware_huart1()->Init.StopBits == UART_STOPBITS_1,
           "115200 8N1");
    expect(firmware_huart1()->Init.Mode == UART_MODE_TX_RX && firmware_huart1()->Init.HwFlowCtl == UART_HWCONTROL_NONE,
           "both directions, no flow control");
    const GPIO_InitTypeDef *tx = gpio_init_of(GPIOA, GPIO_PIN_9);
    const GPIO_InitTypeDef *rx = gpio_init_of(GPIOA, GPIO_PIN_10);
    expect(tx != nullptr && tx->Mode == GPIO_MODE_AF_PP, "PA9 is TX");
    expect(rx != nullptr && rx->Mode == GPIO_MODE_INPUT, "PA10 is RX");
    expect(clock_on(FAKE_CLOCK_USART1), "the USART1 clock is on");
    HAL_UART_MspDeInit(firmware_huart1());
    expect(!clock_on(FAKE_CLOCK_USART1) && fake_hal().gpio.deinit[0] == (GPIO_PIN_9 | GPIO_PIN_10),
           "deinit stops the clock and frees PA9 and PA10");

    UART_HandleTypeDef other{};
    fake_hal_reset();
    HAL_UART_MspInit(&other);
    HAL_UART_MspDeInit(&other);
    expect(fake_hal().gpio.init_count == 0 && fake_hal().rcc.clocks == 0, "another UART is not USART1's business");
}

void test_iwdg(Checker &expect) {
    fake_hal_reset();
    MX_IWDG_Init();
    expect(fake_hal().periph.iwdg == firmware_hiwdg() && firmware_hiwdg()->Instance == IWDG,
           "the watchdog is initialised");
    expect(firmware_hiwdg()->Init.Prescaler == IWDG_PRESCALER_4 && firmware_hiwdg()->Init.Reload == 4095,
           "prescaler 4, longest reload");
}

void test_msp_and_clock(Checker &expect) {
    fake_hal_reset();
    HAL_MspInit();
    expect(clock_on(FAKE_CLOCK_AFIO) && fake_hal().core.swj_remapped == 1, "AFIO is clocked and SWJ remapped");
    expect(fake_hal().core.priority_group == NVIC_PRIORITYGROUP_4, "4 bits of preemption priority");
    expect(priority_of(PendSV_IRQn) == 15 && priority_of(SysTick_IRQn) == 15, "the kernel interrupts are lowest");
    expect(priority_of(MemoryManagement_IRQn) == 0 && priority_of(BusFault_IRQn) == 0 &&
               priority_of(UsageFault_IRQn) == 0 && priority_of(SVCall_IRQn) == 0 &&
               priority_of(DebugMonitor_IRQn) == 0,
           "fault and system handlers are highest");

    fake_hal_reset();
    fake_hal().rcc.hclk_hz = 72000000U;
    SystemClock_Config();
    expect(fake_hal().rcc.osc.OscillatorType == (RCC_OSCILLATORTYPE_LSI | RCC_OSCILLATORTYPE_HSE) &&
               fake_hal().rcc.osc.HSEState == RCC_HSE_ON && fake_hal().rcc.osc.LSIState == RCC_LSI_ON,
           "HSE and LSI (for the watchdog) are started");
    expect(fake_hal().rcc.osc.PLL.PLLState == RCC_PLL_ON && fake_hal().rcc.osc.PLL.PLLSource == RCC_PLLSOURCE_HSE &&
               fake_hal().rcc.osc.PLL.PLLMUL == RCC_PLL_MUL9,
           "the PLL multiplies HSE by 9 (72 MHz from 8 MHz)");
    expect(fake_hal().rcc.clk.SYSCLKSource == RCC_SYSCLKSOURCE_PLLCLK &&
               fake_hal().rcc.clk.APB1CLKDivider == RCC_HCLK_DIV2 &&
               fake_hal().rcc.clk.APB2CLKDivider == RCC_HCLK_DIV1 && fake_hal().rcc.flash_latency == FLASH_LATENCY_2,
           "PLL clock, APB1 at half speed, two flash wait states");
    expect(fake_hal().core.systick_reload == 72000 && fake_hal().core.systick_source == SYSTICK_CLKSOURCE_HCLK,
           "SysTick every millisecond from HCLK");
}

void test_time_base(Checker &expect) {
    fake_hal_reset();
    fake_hal().rcc.pclk2_hz = 72000000U;
    expect(HAL_InitTick(3) == HAL_OK, "the TIM8 time base starts");
    expect(fake_hal().periph.tim == firmware_htim8() && firmware_htim8()->Instance == TIM8 && clock_on(FAKE_CLOCK_TIM8),
           "on TIM8");
    expect(firmware_htim8()->Init.Prescaler == 71 && firmware_htim8()->Init.Period == 999 &&
               firmware_htim8()->Init.CounterMode == TIM_COUNTERMODE_UP,
           "a 1 MHz counter that wraps every millisecond");
    expect(priority_of(TIM8_UP_IRQn) == 3 && fake_hal().core.irq_enabled[fake_irq_index(TIM8_UP_IRQn)] == 1,
           "its interrupt has the tick priority and is enabled");
    expect((TIM8->DIER & TIM_IT_UPDATE) != 0, "the update interrupt is on");
    HAL_SuspendTick();
    expect((TIM8->DIER & TIM_IT_UPDATE) == 0, "suspending the tick masks it");
    HAL_ResumeTick();
    expect((TIM8->DIER & TIM_IT_UPDATE) != 0, "resuming unmasks it");

    fake_hal_reset();
    fake_hal().rcc.pclk2_hz = 36000000U;
    HAL_InitTick(0);
    expect(firmware_htim8()->Init.Prescaler == 35, "the prescaler follows the timer clock");

    fake_hal_reset();
    fake_hal().failing_call = "HAL_TIM_Base_Init";
    expect(HAL_InitTick(0) == HAL_ERROR && fake_hal().periph.tim_started == 0,
           "a timer that fails to init is not started");
}

void test_interrupts(Checker &expect) {
    fake_hal_reset();
    HAL_InitTick(0);
    TIM8_UP_IRQHandler();
    TIM8_UP_IRQHandler();
    expect(fake_hal().periph.tim_irq_calls == 2 && fake_hal().core.ticks == 2, "each TIM8 update is one HAL tick");
    expect(fake_hal().periph.tim_irq_handle == firmware_htim8(), "the HAL handles TIM8's interrupt");
    SysTick_Handler();
    expect(fake_rtos().systicks == 1, "SysTick drives the RTOS");
    NMI_Handler();
    DebugMon_Handler();
    expect(fake_hal().core.ticks == 2 && fake_rtos().systicks == 1, "NMI and debug monitor handlers do nothing");
    assert_failed(nullptr, 0); // reports nothing, and returns
}

void test_system_clock(Checker &expect) {
    fake_hal_reset();
    RCC->CR = 0xffffffffU;
    RCC->CFGR = 0xffffffffU;
    SystemInit();
    // HSION set; HSEON, CSSON, PLLON and HSEBYP cleared.
    expect(RCC->CR == 0xFEF2FFFFU, "SystemInit turns HSI on and HSE, CSS and the PLL off");
    // SW, HPRE, PPRE1/2, ADCPRE, MCO, PLLSRC, PLLXTPRE, PLLMUL and USBPRE cleared.
    expect(RCC->CFGR == 0xF8800000U, "and resets the clock selection and prescalers");
    expect(RCC->CIR == 0x009F0000U, "and clears and masks the clock interrupts");
    expect(SCB->VTOR == FLASH_BASE, "the vector table is in flash");

    struct Case {
        uint32_t cfgr;
        uint32_t hz;
        const char *what;
    };
    const auto cases = std::to_array<Case>({
        {0x00000000U, 8000000U, "HSI as system clock: 8 MHz"},
        {0x00000004U, 8000000U, "HSE as system clock: 8 MHz"},
        {0x00000008U | RCC_CFGR_PLLSRC | (7U << 18), 72000000U, "PLL from HSE times 9: 72 MHz"},
        {0x00000008U | RCC_CFGR_PLLSRC | RCC_CFGR_PLLXTPRE | (7U << 18), 36000000U, "PLL from HSE/2 times 9"},
        {0x00000008U | (14U << 18), 64000000U, "PLL from HSI/2 times 16: 64 MHz"},
        {0x0000000CU, 8000000U, "an invalid selection reads as HSI"},
        {0x00000004U | (0x8U << 4), 4000000U, "AHB prescaler 2 halves the core clock"},
        {0x00000004U | (0xFU << 4), 15625U, "AHB prescaler 512"},
    });
    for (const Case &c : cases) {
        RCC->CFGR = c.cfgr;
        SystemCoreClockUpdate();
        expect(*firmware_system_core_clock() == c.hz, c.what);
    }
}

} // namespace

int main() {
    Checker expect;
    test_gpio(expect);
    test_spi(expect);
    test_uart(expect);
    test_iwdg(expect);
    test_msp_and_clock(expect);
    test_time_base(expect);
    test_interrupts(expect);
    test_system_clock(expect);
    if (expect.failures() != 0) {
        std::cerr << expect.failures() << " expectation(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "all peripheral tests passed\n";
    return EXIT_SUCCESS;
}
