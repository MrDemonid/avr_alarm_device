cmake_minimum_required(VERSION 3.20)
project(avr_alarm_device C)

set(CMAKE_C_STANDARD 11)
enable_language(ASM)

## Задаем тип МК и его конфигурацию
set(AVR_MCU atmega128)
set(AVR_F_CPU 16000000UL)

set(AVR_LFUSE 0xBF)
set(AVR_HFUSE 0xC1)
set(AVR_EFUSE 0xFF)


## Сорсы
add_executable(${PROJECT_NAME}.elf
        src/main.c
        src/hardware/5807m.c
        src/hardware/bmp280.c
        src/hardware/ds18b20.c
        src/hardware/i2c.c
        src/hardware/pcf8583.c
        src/screens/pressure.c
        src/screens/radio.c
        src/screens/clock.c
        src/screens/calend.c
        src/screens/dallas.c
        src/sd/diskio.c
        src/sd/pff.c
        src/alarms.c
        src/fonts.c
        src/keyb.c
        src/lcd.c
        src/settings.c
        src/text.c
        src/timers.c
        src/ui.c
        src/wav.c
        src/fardata.s
        src/lstdio.s
)

target_include_directories(${PROJECT_NAME}.elf PRIVATE
        "D:/Program Files (x86)/avr8-gnu-toolchain-win32_x86_64/avr/include"
        ${CMAKE_SOURCE_DIR}/bitmap
        ${CMAKE_SOURCE_DIR}/fonts
        ${CMAKE_SOURCE_DIR}/hardware
        ${CMAKE_SOURCE_DIR}/screens
        ${CMAKE_SOURCE_DIR}/sd
)

# Компиляция
target_compile_options(${PROJECT_NAME}.elf PRIVATE
        -mmcu=${AVR_MCU}
        -DF_CPU=${AVR_F_CPU}
        -Os
        -Wall
        -funsigned-char
        -funsigned-bitfields
        -fpack-struct
        -fshort-enums
        -ffunction-sections
        -fdata-sections
        $<$<CONFIG:Debug>:-gdwarf-2>

)
# Assembler with CPP preprocessor
target_compile_options(${PROJECT_NAME}.elf PRIVATE
        $<$<COMPILE_LANGUAGE:ASM>:-x assembler-with-cpp>
)

# Сборка
target_link_options(${PROJECT_NAME}.elf PRIVATE
        -mmcu=${AVR_MCU}
        -Wl,--gc-sections
        -Wl,-Map=${CMAKE_BINARY_DIR}/out/${PROJECT_NAME}.map
)

target_link_libraries(${PROJECT_NAME}.elf PRIVATE gcc)

set_target_properties(${PROJECT_NAME}.elf PROPERTIES
        OUTPUT_NAME "${PROJECT_NAME}.elf"
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/out
)

# Постобработка - переносим в папку назначения.
add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O ihex -R .eeprom
        $<TARGET_FILE:${PROJECT_NAME}.elf>
        ${CMAKE_BINARY_DIR}/out/${PROJECT_NAME}.hex

        COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${PROJECT_NAME}.elf>
)

# Прошивка микроконтроллера.
add_custom_target(Flash
        COMMAND avrdude -p m128 -c usbasp
        -U flash:w:${CMAKE_BINARY_DIR}/out/${PROJECT_NAME}.hex:i
        DEPENDS ${PROJECT_NAME}.elf
)

# Прошивка фьюзов
add_custom_target(fuses
        COMMAND avrdude -c usbasp -p m128
        -U lfuse:w:${AVR_LFUSE}:m
        -U hfuse:w:${AVR_HFUSE}:m
        -U efuse:w:${AVR_EFUSE}:m
)
