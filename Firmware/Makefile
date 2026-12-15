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
	-nostartfiles \
	--specs=nano.specs \
	--specs=rdimon.specs \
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


.PHONY: all clean flash

all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).bin


# Link
$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) STM32G030xx.ld
	@mkdir -p $(BUILD_DIR)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@


# Generate binary
$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@
	@$(MAKE) --no-print-directory size


# Compile
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@


# Assemble
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.s
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@


# Display memory usage
size: $(BUILD_DIR)/$(TARGET).elf
	@flash_size=$$(awk '$$1 == "FLASH" {print $$3}' $(BUILD_DIR)/$(TARGET).map); \
	ram_size=$$(awk '$$1 == "RAM" {print $$3}' $(BUILD_DIR)/$(TARGET).map); \
	flash_size=$$(printf "%d" "$$flash_size"); \
	ram_size=$$(printf "%d" "$$ram_size"); \
	$(SIZE) -B $< | awk -v flash_size="$$flash_size" -v ram_size="$$ram_size" 'NR == 2 { \
		flash = $$1 + $$2; \
		ram = $$2 + $$3; \
		printf "Flash: %6d / %5d bytes  (%5.1f%%)\n", flash, flash_size, 100 * flash / flash_size; \
		printf "RAM:   %6d / %5d bytes  (%5.1f%%)\n\n", ram, ram_size, 100 * ram / ram_size; \
	}'


# Flash firmware using OpenOCD 
flash: $(BUILD_DIR)/$(TARGET).bin 
	openocd -f interface/cmsis-dap.cfg \
	        -f target/stm32g0x.cfg \
	        -c "reset_config none" \
	        -c "program $< 0x08000000 verify reset exit"


# Montiro using semihosting
monitor: $(BUILD_DIR)/$(TARGET).elf
	openocd \
	    -f interface/cmsis-dap.cfg \
	    -f target/stm32g0x.cfg \
	    -c "reset_config none" \
	    -c "init" \
	    -c "reset halt" \
	    -c "arm semihosting enable" \
	    -c "program $(BUILD_DIR)/$(TARGET).elf verify" \
	    -c "reset run"

clean:
	rm -rf $(BUILD_DIR)/*
