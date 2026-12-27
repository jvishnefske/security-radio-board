// What the tests call in the firmware that no header in Inc/ declares.
#ifndef TESTS_FIRMWARE_H
#define TESTS_FIRMWARE_H

#include <cstdint>

#include "cmsis_os.h"
#include "stm32f1xx_hal.h"

extern "C" {
// main.c, built with main() renamed firmware_main().
int firmware_main(void);
void SystemClock_Config(void);
void assert_failed(const uint8_t *file, uint32_t line);
// freertos.c
void MX_FREERTOS_Init(void);
// stm32f1xx_hal_timebase_TIM.c
extern TIM_HandleTypeDef htim8;
// system_stm32f1xx.c
extern uint32_t SystemCoreClock;
void SystemInit(void);
void SystemCoreClockUpdate(void);
}

#endif
