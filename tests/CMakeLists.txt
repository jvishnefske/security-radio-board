# Host-side tests of the firmware in Src/ against a recording fake STM32F1
# HAL and CMSIS-RTOS (fakes/). Not the firmware build, which needs the ARM
# toolchain and STM32Cube:
#   cmake -S tests -B build && cmake --build build && ctest --test-dir build
# -DCOVERAGE=ON adds gcc --coverage, for gcovr.
cmake_minimum_required(VERSION 3.16)
project(security_radio_board_tests C CXX)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(COVERAGE "Build with gcc --coverage" OFF)
if(COVERAGE)
    add_compile_options(--coverage -O0 -g)
    add_link_options(--coverage)
endif()
add_compile_options(-Wall -Wextra)

set(REPO ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(FIRMWARE_SOURCES
    ${REPO}/Src/freertos.c
    ${REPO}/Src/gpio.c
    ${REPO}/Src/iwdg.c
    ${REPO}/Src/main.c
    ${REPO}/Src/spi.c
    ${REPO}/Src/stm32f1xx_hal_msp.c
    ${REPO}/Src/stm32f1xx_hal_timebase_TIM.c
    ${REPO}/Src/stm32f1xx_it.c
    ${REPO}/Src/system_stm32f1xx.c
    ${REPO}/Src/usart.c)

# The firmware and the fakes, with main() renamed so that a test can call it.
add_library(firmware_host STATIC ${FIRMWARE_SOURCES} fakes/fake_hal.c firmware.c)
target_include_directories(firmware_host PUBLIC fakes ${REPO}/Inc ${CMAKE_CURRENT_SOURCE_DIR})
set_source_files_properties(${REPO}/Src/main.c PROPERTIES COMPILE_DEFINITIONS main=firmware_main)

add_executable(test_peripherals test_peripherals.cpp)
target_link_libraries(test_peripherals PRIVATE firmware_host)
add_executable(test_firmware test_firmware.cpp)
target_link_libraries(test_firmware PRIVATE firmware_host)

enable_testing()
add_test(NAME peripherals COMMAND test_peripherals)
add_test(NAME firmware COMMAND test_firmware)
