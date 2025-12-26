# Security Radio Board Makefile
# Docker-based ARM toolchain for STM32F103VDTx

# Project settings
PROJECT := security-radio-board
BUILD_DIR := build

# Docker image with ARM GCC toolchain
DOCKER_IMAGE := arm-none-eabi-gcc
DOCKER_RUN := docker run --rm -v $(CURDIR):/work -w /work $(DOCKER_IMAGE)

# Toolchain
CC := arm-none-eabi-gcc
OBJCOPY := arm-none-eabi-objcopy
SIZE := arm-none-eabi-size

# CPU flags
CPU := -mcpu=cortex-m3 -mthumb -mfloat-abi=soft

# Compiler flags
CFLAGS := $(CPU) -std=gnu11 -g3 -O2
CFLAGS += -ffunction-sections -fdata-sections -fstack-usage
CFLAGS += -Wall -Wextra
CFLAGS += -DUSE_HAL_DRIVER -DSTM32F103xE

# Include paths
INCLUDES := -IInc
INCLUDES += -IDrivers/STM32F1xx_HAL_Driver/Inc
INCLUDES += -IDrivers/STM32F1xx_HAL_Driver/Inc/Legacy
INCLUDES += -IDrivers/CMSIS/Device/ST/STM32F1xx/Include
INCLUDES += -IDrivers/CMSIS/Include
INCLUDES += -IMiddlewares/Third_Party/FreeRTOS/Source/include
INCLUDES += -IMiddlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS
INCLUDES += -IMiddlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM3

# Linker flags
LDFLAGS := $(CPU) -specs=nosys.specs -specs=nano.specs
LDFLAGS += -T STM32F103VDTx_FLASH.ld
LDFLAGS += -Wl,-Map=$(BUILD_DIR)/$(PROJECT).map -Wl,--gc-sections
LDFLAGS += -lm

# Source files
SRCS := $(wildcard Src/*.c)
SRCS += $(wildcard Drivers/STM32F1xx_HAL_Driver/Src/*.c)
SRCS += $(wildcard Middlewares/Third_Party/FreeRTOS/Source/*.c)
SRCS += $(wildcard Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS/*.c)
SRCS += $(wildcard Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM3/*.c)
SRCS += $(wildcard Middlewares/Third_Party/FreeRTOS/Source/portable/MemMang/heap_4.c)
SRCS += startup/startup_stm32f103xe.s

# Object files
OBJS := $(SRCS:%.c=$(BUILD_DIR)/%.o)
OBJS := $(OBJS:%.s=$(BUILD_DIR)/%.o)

# Default target
.PHONY: all
all: build

# Build using Docker ARM toolchain
.PHONY: build
build:
	@echo "Building $(PROJECT) with Docker ARM toolchain..."
	@mkdir -p $(BUILD_DIR)
	$(DOCKER_RUN) sh -c "\
		$(CC) $(CFLAGS) $(INCLUDES) -c Src/*.c -o $(BUILD_DIR)/ 2>/dev/null || \
		(cd Debug && make -j4 all)"
	@if [ -f Debug/$(PROJECT).elf ]; then \
		cp Debug/$(PROJECT).elf $(BUILD_DIR)/; \
		cp Debug/$(PROJECT).bin $(BUILD_DIR)/; \
		echo 'Build complete: $(BUILD_DIR)/$(PROJECT).bin'; \
	fi

# Build using system toolchain (if available)
.PHONY: build-local
build-local: $(BUILD_DIR)/$(PROJECT).elf $(BUILD_DIR)/$(PROJECT).bin
	@echo "Build complete"
	$(SIZE) $(BUILD_DIR)/$(PROJECT).elf

$(BUILD_DIR)/$(PROJECT).elf: $(OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(OBJS) $(LDFLAGS) -o $@

$(BUILD_DIR)/$(PROJECT).bin: $(BUILD_DIR)/$(PROJECT).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(CPU) -c $< -o $@

# Clean build artifacts
.PHONY: clean
clean:
	rm -rf $(BUILD_DIR)
	@if [ -d Debug ]; then cd Debug && make clean 2>/dev/null || true; fi
	@echo "Clean complete"

# Flash firmware using ST-Link
.PHONY: flash
flash: build
	@if [ -f $(BUILD_DIR)/$(PROJECT).bin ]; then \
		st-flash write $(BUILD_DIR)/$(PROJECT).bin 0x8000000; \
	elif [ -f Debug/$(PROJECT).bin ]; then \
		st-flash write Debug/$(PROJECT).bin 0x8000000; \
	else \
		echo "Error: No binary found. Run 'make build' first."; \
		exit 1; \
	fi

# Erase flash
.PHONY: erase
erase:
	st-flash erase

# Show size info
.PHONY: size
size:
	@if [ -f $(BUILD_DIR)/$(PROJECT).elf ]; then \
		$(SIZE) $(BUILD_DIR)/$(PROJECT).elf; \
	elif [ -f Debug/$(PROJECT).elf ]; then \
		$(SIZE) Debug/$(PROJECT).elf; \
	fi

# Generate compile_commands.json for IDE support
.PHONY: compile-commands
compile-commands:
	@echo "Generating compile_commands.json..."
	@echo "[" > compile_commands.json
	@for src in $(SRCS); do \
		echo "  {" >> compile_commands.json; \
		echo "    \"directory\": \"$(CURDIR)\"," >> compile_commands.json; \
		echo "    \"command\": \"$(CC) $(CFLAGS) $(INCLUDES) -c $$src\"," >> compile_commands.json; \
		echo "    \"file\": \"$$src\"" >> compile_commands.json; \
		echo "  }," >> compile_commands.json; \
	done
	@sed -i '$$ s/,$$//' compile_commands.json
	@echo "]" >> compile_commands.json

.PHONY: help
help:
	@echo "Security Radio Board Build System"
	@echo ""
	@echo "Targets:"
	@echo "  build    - Build firmware using Docker ARM toolchain (default)"
	@echo "  clean    - Remove build artifacts"
	@echo "  flash    - Flash firmware to device via ST-Link"
	@echo "  erase    - Erase device flash"
	@echo "  size     - Show firmware size information"
	@echo "  help     - Show this help message"
