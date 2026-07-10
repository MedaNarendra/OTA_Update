# Makefile for the STM32F407VG OTA bootloader (64 KB at 0x08000000).
# Uses arm-none-eabi-gcc and a shared top-level Drivers/ tree.

CROSS_COMPILE ?= arm-none-eabi-
CC      := $(CROSS_COMPILE)gcc
CXX     := $(CROSS_COMPILE)g++
AS      := $(CROSS_COMPILE)gcc -x assembler-with-cpp
OBJCOPY := $(CROSS_COMPILE)objcopy
OBJDUMP := $(CROSS_COMPILE)objdump
SIZE    := $(CROSS_COMPILE)size

# Project paths
PROJECT_DIR := $(CURDIR)
DRIVERS_DIR := $(PROJECT_DIR)/../Drivers
BUILD_DIR   := $(PROJECT_DIR)/build

TARGET      := $(PROJECT_DIR)/stm32-bootloader
LDSCRIPT    := $(PROJECT_DIR)/STM32F407VGTx_BOOTLOADER.ld

# CPU/FPU flags
CPU  := -mcpu=cortex-m4 -mthumb
FPU  := -mfpu=fpv4-sp-d16 -mfloat-abi=hard
MCU  := $(CPU) $(FPU)

# Preprocessor defines
DEFS := -DUSE_HAL_DRIVER -DSTM32F407xx

# Include paths
INCS := \
    -I$(PROJECT_DIR)/Core/Inc \
    -I$(DRIVERS_DIR)/STM32F4xx_HAL_Driver/Inc \
    -I$(DRIVERS_DIR)/STM32F4xx_HAL_Driver/Inc/Legacy \
    -I$(DRIVERS_DIR)/CMSIS/Include \
    -I$(DRIVERS_DIR)/CMSIS/Device/ST/STM32F4xx/Include

# C compiler flags
CFLAGS  := $(MCU) $(DEFS) $(INCS) -O2 -g -Wall -Wextra -ffunction-sections -fdata-sections -std=gnu11
# Assembler flags
ASFLAGS := $(MCU) $(DEFS) -Wall -fdata-sections
# Linker flags
LDFLAGS := $(MCU) -T$(LDSCRIPT) -lc -lm -lnosys -specs=nano.specs -specs=nosys.specs -Wl,-Map=$(TARGET).map,--cref -Wl,--gc-sections

# Sources
C_SOURCES := \
    $(wildcard $(PROJECT_DIR)/Core/Src/*.c) \
    $(wildcard $(DRIVERS_DIR)/STM32F4xx_HAL_Driver/Src/*.c)

ASM_SOURCES := $(PROJECT_DIR)/Core/Startup/startup_stm32f407xx.s

OBJECTS := $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o))) \
           $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))

vpath %.c $(sort $(dir $(C_SOURCES)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

.PHONY: all clean

all: $(TARGET).elf $(TARGET).bin $(TARGET).hex
	@echo "Build complete: $(TARGET).elf"
	@echo "Size summary:"
	@$(SIZE) $(TARGET).elf

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.s
	@mkdir -p $(BUILD_DIR)
	$(AS) $(ASFLAGS) -c $< -o $@

$(TARGET).elf: $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary -S $< $@

$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

clean:
	-rm -rf $(BUILD_DIR) $(TARGET).elf $(TARGET).bin $(TARGET).hex $(TARGET).map
