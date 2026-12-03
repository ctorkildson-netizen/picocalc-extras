# keytest -- every key event as it arrives, from the PicoCalc's keyboard and a
# paired Bluetooth keyboard side by side (Pico 2 W).
#
# Build (Pico SDK 2.x):
#   git submodule update --init --recursive
#   cmake -S . -B build -DPICO_SDK_PATH=/path/to/pico-sdk
#   cmake --build build          ->  build/keytest.uf2
cmake_minimum_required(VERSION 3.13)
set(CMAKE_C_STANDARD 11)
set(PICO_BOARD pico2_w CACHE STRING "Board type")
include(pico_sdk_import.cmake)
project(keytest C CXX ASM)
pico_sdk_init()

set(EXTRAS ${CMAKE_CURRENT_LIST_DIR}/../..)
# Blair Leduc's drivers and shell, submodules of this example
set(TS ${CMAKE_CURRENT_LIST_DIR}/modules/picocalc-text-starter)
set(SHELL ${CMAKE_CURRENT_LIST_DIR}/modules/picocalc-shell)
set(DRV ${TS}/drivers)

# the card (the drivers' C library needs it)
include(${EXTRAS}/fatfs/fatfs.cmake)
picocalc_fatfs(${TS})
# the Bluetooth keyboard, from bluetooth/ in this repository
include(${EXTRAS}/bluetooth/bluetooth.cmake)

add_executable(keytest
    main.c
    ${DRV}/picocalc.c ${DRV}/display.c ${DRV}/clib.c ${DRV}/audio.c ${DRV}/onboard_led.c
    ${DRV}/font-5x10.c ${DRV}/font-8x10.c
    ${DRV}/keyboard.c ${DRV}/lcd.c ${DRV}/southbridge.c
)
pico_generate_pio_header(keytest ${DRV}/audio.pio)
target_include_directories(keytest PRIVATE ${TS} ${DRV} ${SHELL}/include)
pico_set_program_name(keytest "keytest")
pico_set_program_version(keytest "1.0")
pico_enable_stdio_uart(keytest 0)
pico_enable_stdio_usb(keytest 0)
target_link_libraries(keytest picocalc_btkbd picocalc_fs
    pico_stdlib pico_status_led hardware_gpio hardware_i2c hardware_spi
    hardware_pio hardware_clocks hardware_powman)
pico_add_extra_outputs(keytest)
