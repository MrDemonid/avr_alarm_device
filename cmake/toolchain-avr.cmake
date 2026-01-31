## Указываем, что сборка для микроконтроллера
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR avr)

## Путь к AVR GCC
set(TOOLCHAIN_PATH "D:/Program Files (x86)/avr8-gnu-toolchain-win32_x86_64/bin")

## Компиляторы
set(CMAKE_C_COMPILER ${TOOLCHAIN_PATH}/avr-gcc.exe)
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PATH}/avr-g++.exe)
set(CMAKE_ASM_COMPILER ${TOOLCHAIN_PATH}/avr-gcc.exe)

# Утилиты
set(CMAKE_OBJCOPY ${TOOLCHAIN_PATH}/avr-objcopy.exe)
set(CMAKE_OBJDUMP ${TOOLCHAIN_PATH}/avr-objdump.exe)
set(CMAKE_SIZE    ${TOOLCHAIN_PATH}/avr-size.exe)

## Не пытаться компилировать исполняемые файлы на хосте
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
