# stackguard -- the Pico SDK's stack guard on a PicoCalc (Pico 2 W): a stack
# overflow becomes a message instead of a black screen.
#
# Build (Pico SDK 2.x):
#   git submodule update --init --recursive
#   cmake -S . -B build -DPICO_SDK_PATH=/path/to/pico-sdk
#   cmake --build build          ->  build/stackguard.uf2
cmake_minimum_required(VERSION 3.13)
set(CMAKE_C_STANDARD 11)
set(PICO_BOARD pico2_w CACHE STRING "Board type")
include(pico_sdk_import.cmake)
project(stackguard C CXX ASM)
pico_sdk_init()

set(EXTRAS ${CMAKE_CURRENT_LIST_DIR}/../..)
# Blair Leduc's drivers and shell, submodules of this example
set(TS ${CMAKE_CURRENT_LIST_DIR}/modules/picocalc-text-starter)
set(SHELL ${CMAKE_CURRENT_LIST_DIR}/modules/picocalc-shell)
set(DRV ${TS}/drivers)

# the card (the drivers' C library needs it)
include(${EXTRAS}/fatfs/fatfs.cmake)
picocalc_fatfs(${TS})

add_executable(stackguard
    main.c
    ${DRV}/picocalc.c ${DRV}/display.c ${DRV}/clib.c ${DRV}/audio.c ${DRV}/onboard_led.c
    ${DRV}/font-5x10.c ${DRV}/font-8x10.c
    ${DRV}/keyboard.c ${DRV}/lcd.c ${DRV}/southbridge.c
)
pico_generate_pio_header(stackguard ${DRV}/audio.pio)
target_include_directories(stackguard PRIVATE ${TS} ${DRV} ${SHELL}/include)
pico_set_program_name(stackguard "stackguard")
pico_set_program_version(stackguard "1.0")
# The two lines that matter: the guard, and the whole of SCRATCH_Y (4 KB) as
# the stack. With the guard on, the limit sits at PICO_STACK_SIZE, and the
# SDK's default of 2 KB would halve the stack.
target_compile_definitions(stackguard PRIVATE PICO_USE_STACK_GUARDS=1 PICO_STACK_SIZE=0x1000)
pico_enable_stdio_uart(stackguard 0)
pico_enable_stdio_usb(stackguard 0)
target_link_libraries(stackguard picocalc_fs
    pico_stdlib pico_status_led hardware_exception hardware_gpio hardware_i2c hardware_spi
    hardware_pio hardware_clocks hardware_powman)
pico_add_extra_outputs(stackguard)
