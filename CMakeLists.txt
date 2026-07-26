cmake_minimum_required(VERSION 3.20)

# Set cross-compilation system
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)
set(CMAKE_OBJCOPY arm-none-eabi-objcopy)
set(CMAKE_OBJDUMP arm-none-eabi-objdump)
set(CMAKE_SIZE arm-none-eabi-size)

# Skip full executable link check during compiler test (required for bare-metal cross compilers)
set(CMAKE_TRY_COMPILE_TARGET_TYPE "STATIC_LIBRARY")

# Generate compile_commands.json for Zed/VS Code LSP
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(WaterQuality_Detect C ASM)

# MCU compiler flags
add_compile_options(
    -mcpu=cortex-m3
    -mthumb
    -O2
    -Wall
    -fdata-sections
    -ffunction-sections
)

# MCU preprocessor definitions
add_compile_definitions(
    STM32F103xB
)

# Header include paths
include_directories(
    Application
    Core/Inc
    Hardware/ADC
    Hardware/I2C
    Hardware/OLED
    Hardware/PH
    Hardware/TDS
    Drivers/CMSIS/Device/ST/STM32F1xx/Include
    Drivers/CMSIS/Include
)

# Source files
set(SOURCES
    Application/water_quality_app.c
    Core/Src/main.c
    Core/Src/stm32f1xx_it.c
    Core/Src/system_stm32f1xx.c
    Core/Src/syscalls.c
    Core/Src/sysmem.c
    Hardware/ADC/adc.c
    Hardware/I2C/i2c_sw.c
    Hardware/OLED/oled_font.c
    Hardware/OLED/oled.c
    Hardware/PH/ph_sensor.c
    Hardware/TDS/tds_sensor.c
    Core/Startup/startup_stm32f103c8tx.s
)

# ELF target
add_executable(${PROJECT_NAME}.elf ${SOURCES})

# Linker options
set(LINKER_SCRIPT ${CMAKE_SOURCE_DIR}/STM32F103C8TX_FLASH.ld)
target_link_options(${PROJECT_NAME}.elf PRIVATE
    -mcpu=cortex-m3
    -mthumb
    -T${LINKER_SCRIPT}
    -Wl,--gc-sections
    --specs=nano.specs
    -Wl,-Map=${PROJECT_BINARY_DIR}/${PROJECT_NAME}.map
)

# Post-build step to output HEX, BIN and print size
add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${PROJECT_NAME}.elf> ${PROJECT_BINARY_DIR}/${PROJECT_NAME}.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary -S $<TARGET_FILE:${PROJECT_NAME}.elf> ${PROJECT_BINARY_DIR}/${PROJECT_NAME}.bin
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${PROJECT_NAME}.elf>
    COMMENT "Generating HEX, BIN, and printing size"
)
