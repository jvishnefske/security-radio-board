# Security Radio Board - MVP Functional Requirements

## Overview

This document defines the minimum viable product functional requirements for the security radio board firmware.

## Target Hardware

- MCU: STM32F103VDTx (Cortex-M3 @ 72MHz)
- Flash: 384KB
- RAM: 64KB
- Package: LQFP100

## MVP Functional Requirements

### FR-001: System Initialization
- [x] Configure system clock to 72MHz via HSE + PLL
- [x] Initialize HAL layer and peripheral clocks
- [x] Configure SysTick for 1ms tick resolution
- Traceability: `Src/main.c:SystemClock_Config()`

### FR-002: GPIO Configuration
- [x] Configure 7 LED outputs (PD0, PD1, PD14, PD15, PE7, PE8, PE9)
- [x] Initialize LED pins as push-pull outputs
- Traceability: `Src/gpio.c:MX_GPIO_Init()`, `Inc/main.h`

### FR-003: RTOS Task Scheduling
- [x] Initialize FreeRTOS kernel
- [x] Create default task with 128-word stack
- [x] Start RTOS scheduler after peripheral initialization
- Traceability: `Src/freertos.c:MX_FREERTOS_Init()`

### FR-004: LED Status Display
- [x] Implement 7-bit Gray code LED pattern
- [x] Update LED pattern in main RTOS task
- [x] Use toggle-based updates for power efficiency
- Traceability: `Src/freertos.c:update_led()`, `toggle_led()`

### FR-005: SPI Radio Interface
- [x] Configure SPI2 as master (18Mbit/s)
- [x] Enable hardware NSS (slave select)
- [x] Configure full-duplex mode
- Traceability: `Src/spi.c:MX_SPI2_Init()`

### FR-006: UART Debug Interface
- [x] Configure USART1 for asynchronous mode
- [x] Enable TX (PA9) and RX (PA10) pins
- Traceability: `Src/usart.c:MX_USART1_UART_Init()`

### FR-007: Watchdog Timer
- [x] Configure IWDG (Independent Watchdog)
- [x] Initialize watchdog in RTOS init
- Traceability: `Src/iwdg.c:MX_IWDG_Init()`, `Src/freertos.c`

### FR-008: JTAG Debug Support
- [x] Configure 5-pin JTAG interface
- [x] Reserve PA13, PA14, PA15, PB3, PB4 for debug
- Traceability: `security-radio-board.ioc`

## Future Requirements (Post-MVP)

### FR-100: Radio Protocol
- [ ] Implement radio packet TX/RX via SPI
- [ ] Define message format for security events
- [ ] Implement acknowledgment mechanism

### FR-101: Security Features
- [ ] Implement secure boot verification
- [ ] Add message authentication
- [ ] Implement replay attack prevention

### FR-102: Power Management
- [ ] Implement sleep modes between radio events
- [ ] Add battery voltage monitoring
- [ ] Implement low-power LED modes

## Validation Status

All MVP requirements validated through successful compilation and binary generation.
Build output: `Debug/security-radio-board.elf`, `Debug/security-radio-board.bin`
