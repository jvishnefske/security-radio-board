/*
 * The accessors of firmware.h. This file includes both firmware.h and the
 * firmware's own headers, so the compiler checks firmware.h's declarations
 * against them.
 */
#include "firmware.h"

#include "gpio.h"
#include "iwdg.h"
#include "main.h"
#include "spi.h"
#include "stm32f1xx_it.h"
#include "usart.h"

/* Defined in the firmware's sources without a declaration in Inc/. */
extern TIM_HandleTypeDef htim8;  /* stm32f1xx_hal_timebase_TIM.c */
extern uint32_t SystemCoreClock; /* system_stm32f1xx.c */

IWDG_HandleTypeDef *firmware_hiwdg(void) { return &hiwdg; }
SPI_HandleTypeDef *firmware_hspi2(void) { return &hspi2; }
UART_HandleTypeDef *firmware_huart1(void) { return &huart1; }
TIM_HandleTypeDef *firmware_htim8(void) { return &htim8; }
uint32_t *firmware_system_core_clock(void) { return &SystemCoreClock; }

const uint16_t firmware_led1_pin = led1_Pin;
const uint16_t firmware_led2_pin = led2_Pin;
const uint16_t firmware_led3_pin = led3_Pin;
const uint16_t firmware_led4_pin = led4_Pin;
const uint16_t firmware_led5_pin = led5_Pin;
const uint16_t firmware_led6_pin = led6_Pin;
const uint16_t firmware_led7_pin = led7_Pin;
