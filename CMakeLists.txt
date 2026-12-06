cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD waveshare_rp2040_zero CACHE STRING "Target board")

if (NOT DEFINED ENV{PICO_SDK_PATH})
    message(FATAL_ERROR "Set the PICO_SDK_PATH environment variable to your Pico SDK directory.")
endif()

include("$ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake")

project(sg90_servo C CXX ASM)

pico_sdk_init()

add_executable(sg90_servo
    main.c
)

target_link_libraries(sg90_servo
    pico_stdlib
    hardware_pwm
)

pico_enable_stdio_usb(sg90_servo 1)
pico_enable_stdio_uart(sg90_servo 0)

pico_add_extra_outputs(sg90_servo)
