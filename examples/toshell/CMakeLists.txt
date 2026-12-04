# toshell -- straight back to the shell: the way out for a PicoCalc stuck in
# a program with no exit (Pico 2 W).
#
# Build (Pico SDK 2.x):
#   git submodule update --init --recursive
#   cmake -S . -B build -DPICO_SDK_PATH=/path/to/pico-sdk
#   cmake --build build          ->  build/toshell.uf2
cmake_minimum_required(VERSION 3.13)
set(CMAKE_C_STANDARD 11)
set(PICO_BOARD pico2_w CACHE STRING "Board type")
include(pico_sdk_import.cmake)
project(toshell C CXX ASM)
pico_sdk_init()

set(EXTRAS ${CMAKE_CURRENT_LIST_DIR}/../..)
# Blair Leduc's drivers and shell, submodules of this example
set(TS ${CMAKE_CURRENT_LIST_DIR}/modules/picocalc-text-starter)
set(SHELL ${CMAKE_CURRENT_LIST_DIR}/modules/picocalc-shell)
set(DRV ${TS}/drivers)

# the card (the drivers' C library needs it)
include(${EXTRAS}/fatfs/fatfs.cmake)
picocalc_fatfs(${TS})

add_executable(toshell
    main.c
    ${DRV}/picocalc.c ${DRV}/display.c ${DRV}/clib.c ${DRV}/audio.c ${DRV}/onboard_led.c
    ${DRV}/font-5x10.c ${DRV}/font-8x10.c
    ${DRV}/keyboard.c ${DRV}/lcd.c ${DRV}/southbridge.c
)
pico_generate_pio_header(toshell ${DRV}/audio.pio)
target_include_directories(toshell PRIVATE ${TS} ${DRV} ${SHELL}/include)
pico_set_program_name(toshell "toshell")
pico_set_program_version(toshell "1.0")
pico_enable_stdio_uart(toshell 0)
pico_enable_stdio_usb(toshell 0)
target_link_libraries(toshell picocalc_fs
    pico_stdlib pico_status_led hardware_gpio hardware_i2c hardware_spi
    hardware_pio hardware_clocks hardware_powman)
pico_add_extra_outputs(toshell)
