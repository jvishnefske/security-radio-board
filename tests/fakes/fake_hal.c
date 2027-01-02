/* The recording fake HAL and RTOS: see stm32f1xx_hal.h and cmsis_os.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cmsis_os.h"
#include "stm32f1xx_hal.h"

static fake_registers_t fake_regs;
static fake_hal_t fake_hal;
static fake_rtos_t fake_rtos;

fake_registers_t *fake_registers(void) { return &fake_regs; }
fake_hal_t *fake_hal_state(void) { return &fake_hal; }
fake_rtos_t *fake_rtos_state(void) { return &fake_rtos; }

void fake_hal_reset(void) {
    memset(fake_regs.gpio, 0, sizeof(fake_regs.gpio));
    memset(&fake_regs.tim8, 0, sizeof(fake_regs.tim8));
    memset(&fake_regs.rcc, 0, sizeof(fake_regs.rcc));
    memset(&fake_regs.scb, 0, sizeof(fake_regs.scb));
    memset(&fake_hal, 0, sizeof(fake_hal));
    memset(&fake_rtos, 0, sizeof(fake_rtos));
    for (int i = 0; i < FAKE_IRQ_COUNT; i++) {
        fake_hal.core.irq_priority[i] = -1;
    }
    fake_hal.rcc.hclk_hz = 72000000U;
    fake_hal.rcc.pclk2_hz = 72000000U;
}

int fake_irq_index(IRQn_Type irq) { return (int)irq + FAKE_IRQ_OFFSET; }

static HAL_StatusTypeDef result_of(const char *call) {
    return fake_hal.failing_call != NULL && strcmp(fake_hal.failing_call, call) == 0 ? HAL_ERROR : HAL_OK;
}

static int port_index(const GPIO_TypeDef *port) { return (int)(port - fake_regs.gpio); }

void HAL_GPIO_Init(GPIO_TypeDef *port, const GPIO_InitTypeDef *init) {
    if (fake_hal.gpio.init_count < FAKE_MAX_GPIO_INITS) {
        fake_hal.gpio.inits[fake_hal.gpio.init_count].port = port;
        fake_hal.gpio.inits[fake_hal.gpio.init_count].init = *init;
        fake_hal.gpio.init_count++;
    }
}

void HAL_GPIO_DeInit(const GPIO_TypeDef *port, uint32_t pin) { fake_hal.gpio.deinit[port_index(port)] |= pin; }

void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state) {
    if (state == GPIO_PIN_RESET) {
        port->ODR &= ~(uint32_t)pin;
    } else {
        port->ODR |= pin;
    }
    fake_hal.gpio.writes++;
}

void HAL_GPIO_TogglePin(GPIO_TypeDef *port, uint16_t pin) {
    port->ODR ^= pin;
    fake_hal.gpio.toggles++;
}

HAL_StatusTypeDef HAL_SPI_Init(SPI_HandleTypeDef *hspi) {
    fake_hal.periph.spi = hspi;
    HAL_SPI_MspInit(hspi);
    return result_of("HAL_SPI_Init");
}

HAL_StatusTypeDef HAL_UART_Init(UART_HandleTypeDef *huart) {
    fake_hal.periph.uart = huart;
    HAL_UART_MspInit(huart);
    return result_of("HAL_UART_Init");
}

HAL_StatusTypeDef HAL_IWDG_Init(IWDG_HandleTypeDef *hiwdg) {
    fake_hal.periph.iwdg = hiwdg;
    return result_of("HAL_IWDG_Init");
}

HAL_StatusTypeDef HAL_TIM_Base_Init(TIM_HandleTypeDef *htim) {
    fake_hal.periph.tim = htim;
    return result_of("HAL_TIM_Base_Init");
}

HAL_StatusTypeDef HAL_TIM_Base_Start_IT(TIM_HandleTypeDef *htim) {
    __HAL_TIM_ENABLE_IT(htim, TIM_IT_UPDATE);
    fake_hal.periph.tim_started++;
    return HAL_OK;
}

void HAL_TIM_IRQHandler(TIM_HandleTypeDef *htim) {
    fake_hal.periph.tim_irq_calls++;
    fake_hal.periph.tim_irq_handle = htim;
}

HAL_StatusTypeDef HAL_RCC_OscConfig(const RCC_OscInitTypeDef *osc) {
    fake_hal.rcc.osc = *osc;
    return result_of("HAL_RCC_OscConfig");
}

HAL_StatusTypeDef HAL_RCC_ClockConfig(const RCC_ClkInitTypeDef *clk, uint32_t flash_latency) {
    fake_hal.rcc.clk = *clk;
    fake_hal.rcc.flash_latency = flash_latency;
    return result_of("HAL_RCC_ClockConfig");
}

void HAL_RCC_GetClockConfig(RCC_ClkInitTypeDef *clk, uint32_t *flash_latency) {
    *clk = fake_hal.rcc.clk;
    *flash_latency = fake_hal.rcc.flash_latency;
}

uint32_t HAL_RCC_GetHCLKFreq(void) { return fake_hal.rcc.hclk_hz; }

uint32_t HAL_RCC_GetPCLK2Freq(void) { return fake_hal.rcc.pclk2_hz; }

void fake_clock(int clock, int on) {
    if (on) {
        fake_hal.rcc.clocks |= 1U << clock;
    } else {
        fake_hal.rcc.clocks &= ~(1U << clock);
    }
}

void fake_swj_remap(void) { fake_hal.core.swj_remapped++; }

HAL_StatusTypeDef HAL_Init(void) {
    fake_hal.core.hal_init_calls++;
    HAL_MspInit();
    return HAL_InitTick(0);
}

void HAL_IncTick(void) { fake_hal.core.ticks++; }

void HAL_NVIC_SetPriorityGrouping(uint32_t group) { fake_hal.core.priority_group = group; }

void HAL_NVIC_SetPriority(IRQn_Type irq, uint32_t preempt, uint32_t sub) {
    (void)sub;
    fake_hal.core.irq_priority[fake_irq_index(irq)] = (int)preempt;
}

void HAL_NVIC_EnableIRQ(IRQn_Type irq) { fake_hal.core.irq_enabled[fake_irq_index(irq)] = 1; }

uint32_t HAL_SYSTICK_Config(uint32_t ticks) {
    fake_hal.core.systick_reload = ticks;
    return 0;
}

void HAL_SYSTICK_CLKSourceConfig(uint32_t source) { fake_hal.core.systick_source = source; }

osThreadId osThreadCreate(const osThreadDef_t *thread_def, void *argument) {
    fake_rtos.thread_def = *thread_def;
    fake_rtos.thread = &fake_rtos.thread_def;
    fake_rtos.argument = argument;
    return fake_rtos.thread;
}

osStatus osKernelStart(void) {
    fake_rtos.kernel_started++;
    if (fake_rtos.thread != NULL) {
        fake_rtos.thread->pthread(fake_rtos.argument);
    }
    return osOK;
}

osStatus osThreadYield(void) {
    fake_rtos.yields++;
    if (fake_rtos.on_yield != NULL) {
        fake_rtos.on_yield();
    }
    if (fake_rtos.yield_limit > 0 && fake_rtos.yields >= fake_rtos.yield_limit) {
        if (fake_rtos.at_yield_limit != NULL) {
            fake_rtos.at_yield_limit();
        }
        fputs("yield limit reached but the program was not ended\n", stderr);
        exit(EXIT_FAILURE);
    }
    return osOK;
}

osStatus osDelay(uint32_t millisec) {
    (void)millisec;
    return osThreadYield();
}

void osSystickHandler(void) { fake_rtos.systicks++; }
