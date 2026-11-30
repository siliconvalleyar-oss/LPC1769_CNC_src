# LPC1769 CNC/Pick-and-Place Firmware
# mbed CMSIS-based build for NXP LPC1769
# Inspired by Smoothieware makefile and Marlin PlatformIO patterns

PROJECT=cnc_pickplace
BUILD_DIR=build

# Device target - LPC1769 mbed
DEVICE=LPC1769

# Build type options
BUILD_TYPE=Checked

# mbed CMSIS core configuration - using local paths
MBED_PLATFORM=hardware/lpc176x
MBED_CMSIS=hardware/lpc176x/cmsis

# Compiler - ARM GCC
CC=arm-none-eabi-gcc
AS=arm-none-eabi-as
LD=arm-none-eabi-ld
OC=arm-none-eabi-objcopy
SZ=arm-none-eabi-size

# Compiler flags for LPC1769/Cortex-M3
CFLAGS=-mcpu=cortex-m3 -mthumb -Wall -O2 -g3 -std=gnu11

# mbed include paths (using local hardware directory structure)
CFLAGS+=-I$(MBED_PLATFORM)
CFLAGS+=-I$(MBED_PLATFORM)/mbed_config
CFLAGS+=-I$(MBED_CMSIS)/core
CFLAGS+=-I$(MBED_CMSIS)

# LPC1766 specific includes
CFLAGS+=-Ihardware/lpc176x

# Define flags
CFLAGS+=-D__LPC1769__ -DPROJECT_NAME=\"$(PROJECT)\" -DARDUINO=108

# mbed source files (minimal - just CMSIS core for now)
MBED_SOURCES= \
    $(MBED_CMSIS)/core/core_cm3.c \

# Project source files
SRCS=src/main.cpp \
     src/nc_parser.cpp \
     src/pololu_controller.cpp \
     src/arm_controller.cpp

# Object files
OBJS=$(SRCS:.cpp=.o) $(MBED_SOURCES:.c=.o)

# Output binary
OUTPUT=$(BUILD_DIR)/$(PROJECT).elf

# Default target
all: $(OUTPUT)

# Build rule
$(OUTPUT): $(OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $^
	@echo "Build complete: $@"

# Compile .cpp to .o
src/%.o: src/%.cpp | src
	$(CC) $(CFLAGS) -Iinclude -Isrc -c -o $@ $<

# Compile .c to .o (mbed CMSIS)
%.o: %.c | .
	$(CC) $(CFLAGS) -Iinclude -Isrc -c -o $@ $<

# Build directory
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Clean
clean:
	rm -rf $(BUILD_DIR) src/*.o include/*.o

# Flash (using mbed or lpc21isp)
flash: $(OUTPUT)
	@echo "Flash: connect LPC1769 and run mbed flash or lpc21isp"

# Debug
debug: $(OUTPUT)
	@echo "Debug: attach GDB or mbed term"

# Dependencies
-include $(OBJS:.o=.d)

.PHONY: all clean flash debug