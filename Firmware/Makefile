TARGET := firmware

CC      := arm-none-eabi-gcc
OBJCOPY := arm-none-eabi-objcopy
SIZE    := arm-none-eabi-size

CPU := -mcpu=cortex-m0plus -mthumb

SRC_DIR   := src
INC_DIR   := include
BUILD_DIR := build

CFLAGS := \
	$(CPU) \
	-O2 \
	-Wall \
	-Wextra \
	-ffreestanding \
	-fdata-sections \
	-ffunction-sections \
	-DSTM32G030xx \
	-I$(INC_DIR)

LDFLAGS := \
	$(CPU) \
	-TSTM32G030xx.ld \
	-nostdlib \
	-Wl,--gc-sections \
	-Wl,-Map=$(BUILD_DIR)/$(TARGET).map

# Automatically find all C and assembly source files
C_SOURCES := $(wildcard $(SRC_DIR)/*.c)
S_SOURCES := $(wildcard $(SRC_DIR)/*.s)

SOURCES := $(C_SOURCES) $(S_SOURCES)

# Put all object files in build/
OBJECTS := \
	$(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(C_SOURCES)) \
	$(patsubst $(SRC_DIR)/%.s,$(BUILD_DIR)/%.o,$(S_SOURCES))


.PHONY: all clean

all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).bin


# Link
$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) STM32G030xx.ld
	@mkdir -p $(BUILD_DIR)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SIZE) $@


# Generate binary
$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@


# Compile
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@


# Assemble
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.s
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@


clean:
	rm -rf $(BUILD_DIR)/*
