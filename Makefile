TARGET = WaterQuality_Detect

# Compiler toolchain
CC = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE = arm-none-eabi-size

# MCU Flags
MCU = -mcpu=cortex-m3 -mthumb

# Defines
DEFS = -DSTM32F103xB

# Includes
INCLUDES = \
  -ICore/Inc \
  -IApplication \
  -IHardware/ADC \
  -IHardware/I2C \
  -IHardware/OLED \
  -IHardware/PH \
  -IHardware/TDS \
  -IDrivers/CMSIS/Device/ST/STM32F1xx/Include \
  -IDrivers/CMSIS/Include

# Compiler Flags
CFLAGS = $(MCU) $(DEFS) $(INCLUDES) -O2 -Wall -fdata-sections -ffunction-sections

# Linker Flags
LDSCRIPT = STM32F103C8TX_FLASH.ld
LDFLAGS = $(MCU) -T$(LDSCRIPT) -Wl,--gc-sections --specs=nano.specs -Wl,-Map=build/$(TARGET).map

# Sources
C_SOURCES = \
  Application/water_quality_app.c \
  Core/Src/main.c \
  Core/Src/stm32f1xx_it.c \
  Core/Src/system_stm32f1xx.c \
  Core/Src/syscalls.c \
  Core/Src/sysmem.c \
  Hardware/ADC/adc.c \
  Hardware/I2C/i2c_sw.c \
  Hardware/OLED/oled_font.c \
  Hardware/OLED/oled.c \
  Hardware/PH/ph_sensor.c \
  Hardware/TDS/tds_sensor.c

ASM_SOURCES = \
  Core/Startup/startup_stm32f103c8tx.s

# Objects
BUILD_DIR = build
OBJECTS = $(addprefix $(BUILD_DIR)/, $(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))
OBJECTS += $(addprefix $(BUILD_DIR)/, $(notdir $(ASM_SOURCES:.s=.o)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin

$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	$(CC) -c $(CFLAGS) $< -o $@

$(BUILD_DIR)/%.o: %.s | $(BUILD_DIR)
	$(CC) -c $(CFLAGS) $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) | $(BUILD_DIR)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(OBJCOPY) -O ihex $< $@

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(OBJCOPY) -O binary -S $< $@

$(BUILD_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean
