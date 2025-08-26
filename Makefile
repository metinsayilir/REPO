# Makefile for STM32F4 Discovery Board ADC DMA UART Example
# This makefile is designed for ARM Cortex-M4 based STM32F4 series

# Project name
PROJECT = stm32f4_adc_dma_uart

# Define the MCU
MCU = cortex-m4

# Define the target processor family
STM32_FAMILY = STM32F4xx

# Toolchain
CC = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
OBJDUMP = arm-none-eabi-objdump
SIZE = arm-none-eabi-size

# Directories
HAL_DIR = STM32Cube_FW_F4_V1.27.1/Drivers/STM32F4xx_HAL_Driver
CMSIS_DIR = STM32Cube_FW_F4_V1.27.1/Drivers/CMSIS
STARTUP_DIR = startup

# Source files
SOURCES = main.c \
          stm32f4xx_it.c \
          stm32f4xx_hal_msp.c \
          system_stm32f4xx.c

# HAL Sources (add only what you need)
HAL_SOURCES = $(HAL_DIR)/Src/stm32f4xx_hal.c \
              $(HAL_DIR)/Src/stm32f4xx_hal_cortex.c \
              $(HAL_DIR)/Src/stm32f4xx_hal_rcc.c \
              $(HAL_DIR)/Src/stm32f4xx_hal_gpio.c \
              $(HAL_DIR)/Src/stm32f4xx_hal_dma.c \
              $(HAL_DIR)/Src/stm32f4xx_hal_adc.c \
              $(HAL_DIR)/Src/stm32f4xx_hal_uart.c \
              $(HAL_DIR)/Src/stm32f4xx_hal_pwr.c \
              $(HAL_DIR)/Src/stm32f4xx_hal_flash.c \
              $(HAL_DIR)/Src/stm32f4xx_hal_flash_ex.c \
              $(HAL_DIR)/Src/stm32f4xx_hal_pwr_ex.c

# Startup file
STARTUP_FILE = $(STARTUP_DIR)/startup_stm32f407xx.s

# Include paths
INCLUDES = -I. \
           -I$(HAL_DIR)/Inc \
           -I$(CMSIS_DIR)/Include \
           -I$(CMSIS_DIR)/Device/ST/STM32F4xx/Include

# Compiler flags
CFLAGS = -mcpu=$(MCU) \
         -mthumb \
         -mfloat-abi=hard \
         -mfpu=fpv4-sp-d16 \
         -DSTM32F407xx \
         -DUSE_HAL_DRIVER \
         -O2 \
         -Wall \
         -fdata-sections \
         -ffunction-sections \
         $(INCLUDES)

# Linker flags
LDFLAGS = -mcpu=$(MCU) \
          -mthumb \
          -mfloat-abi=hard \
          -mfpu=fpv4-sp-d16 \
          -specs=nano.specs \
          -specs=nosys.specs \
          -static \
          -Wl,-cref,-u,Reset_Handler \
          -Wl,-Map=$(PROJECT).map \
          -Wl,--gc-sections \
          -Wl,--defsym=malloc_getpagesize_P=0x80 \
          -TSTM32F407VGTx_FLASH.ld

# Object files
OBJECTS = $(SOURCES:.c=.o)
HAL_OBJECTS = $(HAL_SOURCES:.c=.o)
STARTUP_OBJECT = $(STARTUP_FILE:.s=.o)

# Default target
all: $(PROJECT).elf $(PROJECT).hex $(PROJECT).bin size

# Link
$(PROJECT).elf: $(OBJECTS) $(HAL_OBJECTS) $(STARTUP_OBJECT)
	$(CC) $(OBJECTS) $(HAL_OBJECTS) $(STARTUP_OBJECT) $(LDFLAGS) -o $@

# Compile C files
%.o: %.c
	$(CC) -c $(CFLAGS) $< -o $@

# Compile assembly files
%.o: %.s
	$(CC) -c $(CFLAGS) $< -o $@

# Generate hex file
%.hex: %.elf
	$(OBJCOPY) -O ihex $< $@

# Generate binary file
%.bin: %.elf
	$(OBJCOPY) -O binary $< $@

# Show size
size: $(PROJECT).elf
	$(SIZE) $<

# Clean
clean:
	rm -f $(OBJECTS) $(HAL_OBJECTS) $(STARTUP_OBJECT)
	rm -f $(PROJECT).elf $(PROJECT).hex $(PROJECT).bin $(PROJECT).map

# Flash the program (requires st-flash or openocd)
flash: $(PROJECT).bin
	st-flash write $(PROJECT).bin 0x8000000

# Alternative flash using openocd
flash-openocd: $(PROJECT).elf
	openocd -f interface/stlink-v2.cfg -f target/stm32f4x.cfg \
	        -c "init" -c "reset halt" \
	        -c "flash write_image erase $(PROJECT).elf" \
	        -c "reset run" -c "shutdown"

# Debug using gdb and openocd
debug:
	openocd -f interface/stlink-v2.cfg -f target/stm32f4x.cfg &
	arm-none-eabi-gdb $(PROJECT).elf -ex "target remote localhost:3333"

.PHONY: all clean flash flash-openocd debug size

# Note: Before using this Makefile, ensure you have:
# 1. ARM GNU Toolchain installed (arm-none-eabi-gcc)
# 2. STM32CubeF4 HAL library downloaded and extracted
# 3. Linker script file (STM32F407VGTx_FLASH.ld)
# 4. Startup file (startup_stm32f407xx.s)
# 5. system_stm32f4xx.c file
# 6. ST-Link utilities or OpenOCD for flashing