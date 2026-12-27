# Security Radio Board

Embedded firmware for STM32F103VDTx-based security radio controller. Features FreeRTOS real-time scheduling, SPI radio interface, UART debug output, and visual status indication via 7-LED Gray code display. Designed for security system radio communication with watchdog-protected reliability.

## Quick Start

```bash
# Build firmware using Docker ARM toolchain
make build

# Clean build artifacts
make clean

# Flash to device (requires ST-Link)
make flash
```

## Hardware

- MCU: STM32F103VDTx (Cortex-M3, 72MHz, 384KB Flash, 64KB RAM)
- Package: LQFP100
- Clock: 8MHz external HSE oscillator with PLL to 72MHz
- Radio Interface: SPI2 (18Mbit/s, hardware NSS)
- Debug: USART1 (PA9/PA10)
- Status: 7 LEDs (PD0, PD1, PD14, PD15, PE7, PE8, PE9)
- Debug/Programming: JTAG (5-pin)

## Prerequisites

- Docker (for ARM cross-compilation toolchain)
- ST-Link utility (for flashing)
- STM32CubeMX (optional, for pin configuration changes)

## Project Structure

```
.
├── Inc/                    # Header files
│   ├── main.h             # Main application defines
│   ├── FreeRTOSConfig.h   # RTOS configuration
│   ├── gpio.h             # GPIO initialization
│   ├── spi.h              # SPI2 radio interface
│   ├── usart.h            # UART debug interface
│   └── iwdg.h             # Watchdog timer
├── Src/                    # Source files
│   ├── main.c             # Application entry point
│   ├── freertos.c         # RTOS tasks (LED status)
│   ├── gpio.c             # GPIO configuration
│   ├── spi.c              # SPI2 initialization
│   ├── usart.c            # UART initialization
│   └── iwdg.c             # Watchdog initialization
├── STM32F103VDTx_FLASH.ld # Linker script
├── security-radio-board.ioc # STM32CubeMX project
├── Makefile               # Docker-based build system
└── design.md              # MVP functional requirements
```

## License

STMicroelectronics licensed components. See individual source files for details.

## Tests

`tests/` builds the firmware in `Src/` on the host against a recording fake of the STM32F1 HAL and CMSIS-RTOS, and checks the peripheral set-up (clocks, GPIO, SPI2, USART1, watchdog, TIM8 time base, interrupt priorities, `SystemCoreClockUpdate`) and, from `main()` on, the default task's LED pattern:

```sh
cmake -S tests -B build-tests && cmake --build build-tests && ctest --test-dir build-tests
```

CI (`.github/workflows/ci.yml`) runs them with gcc `--coverage` and sends the gcovr report to SonarCloud.
