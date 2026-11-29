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

if(LVGL_DIR AND NOT IS_ABSOLUTE "${LVGL_DIR}")
    get_filename_component(LVGL_DIR "${LVGL_DIR}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
endif()
if(LV_CONF_DIR AND NOT IS_ABSOLUTE "${LV_CONF_DIR}")
    get_filename_component(LV_CONF_DIR "${LV_CONF_DIR}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

# Optional headless LVGL 9 UI test. Needs an LVGL 9 checkout and a dir with
# lv_conf.h (e.g. size-probe):
#   cmake -S . -B build-ui -DLVGL_DIR=/path/to/lvgl -DLV_CONF_DIR=size-probe
if(NOT BUILD_SIM AND LVGL_DIR AND LV_CONF_DIR)
    file(GLOB_RECURSE LVGL_SRC ${LVGL_DIR}/src/*.c)
    add_executable(ui_test host/ui_test.c src/ui.c ${LVGL_SRC})
    target_include_directories(ui_test PRIVATE include ${LVGL_DIR} ${LV_CONF_DIR})
    target_compile_definitions(ui_test PRIVATE LV_CONF_INCLUDE_SIMPLE)
    target_link_libraries(ui_test PRIVATE gaugex_core m)
    add_test(NAME ui COMMAND ui_test)
endif()

# Optional SDL2 simulator:
#   cmake -S . -B build-sim -DBUILD_SIM=ON -DLVGL_DIR=/path/to/lvgl -DLV_CONF_DIR=host/sim
option(BUILD_SIM "Build the SDL2 simulator" OFF)
if(BUILD_SIM AND LVGL_DIR AND LV_CONF_DIR)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED sdl2)
    file(GLOB_RECURSE LVGL_SRC ${LVGL_DIR}/src/*.c)
    add_executable(sim host/sim/main.c src/ui.c ${LVGL_SRC})
    target_include_directories(sim PRIVATE include ${LVGL_DIR} ${LV_CONF_DIR} ${SDL2_INCLUDE_DIRS})
    target_compile_definitions(sim PRIVATE LV_CONF_INCLUDE_SIMPLE
                                         "UI_FONT_BIG=&lv_font_montserrat_28")
    target_link_directories(sim PRIVATE ${SDL2_LIBRARY_DIRS})
    target_link_libraries(sim PRIVATE gaugex_core m ${SDL2_LIBRARIES})
endif()
