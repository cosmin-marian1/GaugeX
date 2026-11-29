cmake_minimum_required(VERSION 3.16)
project(gaugex_firmware C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Host-testable core: no HAL, no board.
add_library(gaugex_core STATIC
    src/can_decode.c
    src/gauges.c
    src/frame_ring.c
    src/debounce.c
    src/drivers/clock.c
    src/drivers/fdcan.c
    src/drivers/spi_dma.c
    src/drivers/gc9a01.c
    src/drivers/adc.c
    src/drivers/buttons.c)
target_include_directories(gaugex_core PUBLIC include)
target_compile_options(gaugex_core PRIVATE -Wall -Wextra -Werror)

add_executable(test_core host/test_main.c)
target_link_libraries(test_core PRIVATE gaugex_core m)
target_compile_options(test_core PRIVATE -Wall -Wextra -Werror)

enable_testing()
add_test(NAME core COMMAND test_core)
