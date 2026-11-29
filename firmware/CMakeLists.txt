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

# Optional headless LVGL 9 UI test. Needs an LVGL 9 checkout and a dir with
# lv_conf.h (e.g. size-probe):
#   cmake -S . -B build-ui -DLVGL_DIR=/path/to/lvgl -DLV_CONF_DIR=size-probe
if(LVGL_DIR AND LV_CONF_DIR)
    file(GLOB_RECURSE LVGL_SRC ${LVGL_DIR}/src/*.c)
    add_executable(ui_test host/ui_test.c src/ui.c ${LVGL_SRC})
    target_include_directories(ui_test PRIVATE include ${LVGL_DIR} ${LV_CONF_DIR})
    target_compile_definitions(ui_test PRIVATE LV_CONF_INCLUDE_SIMPLE)
    target_link_libraries(ui_test PRIVATE gaugex_core m)
    add_test(NAME ui COMMAND ui_test)
endif()
