/*
 * The firmware as the C++ tests see it: the functions they call, and its
 * handles, state and pin assignments through the accessors in firmware.c.
 * The C++ tests include this instead of the firmware's headers in Inc/,
 * which are C. firmware.c includes both this file and Inc/, so the C
 * compiler checks every declaration here against the firmware's own.
 */
#ifndef TESTS_FIRMWARE_H
#define TESTS_FIRMWARE_H

#include <stdint.h>

#include "cmsis_os.h"
#include "stm32f1xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Src/main.c, built with main() renamed firmware_main() ---- */
int firmware_main(void);
void SystemClock_Config(void);
void assert_failed(const uint8_t *file, uint32_t line);

/* ---- CubeMX peripheral set-up (Src/gpio.c, spi.c, usart.c, iwdg.c) ---- */
void MX_GPIO_Init(void);
void MX_SPI2_Init(void);
void MX_USART1_UART_Init(void);
void MX_IWDG_Init(void);

/* ---- Src/freertos.c ---- */
void MX_FREERTOS_Init(void);

/* ---- Src/stm32f1xx_it.c ---- */
void NMI_Handler(void);
void DebugMon_Handler(void);
void SysTick_Handler(void);
void TIM8_UP_IRQHandler(void);

/* ---- Src/system_stm32f1xx.c ---- */
void SystemInit(void);
void SystemCoreClockUpdate(void);

/* ---- The firmware's handles and state (firmware.c) ---- */
IWDG_HandleTypeDef *firmware_hiwdg(void);
SPI_HandleTypeDef *firmware_hspi2(void);
UART_HandleTypeDef *firmware_huart1(void);
TIM_HandleTypeDef *firmware_htim8(void);
uint32_t *firmware_system_core_clock(void);

/* ---- Inc/main.h's LED pins ---- */
extern const uint16_t firmware_led1_pin;
extern const uint16_t firmware_led2_pin;
extern const uint16_t firmware_led3_pin;
extern const uint16_t firmware_led4_pin;
extern const uint16_t firmware_led5_pin;
extern const uint16_t firmware_led6_pin;
extern const uint16_t firmware_led7_pin;

#ifdef __cplusplus
}
#endif

#endif
