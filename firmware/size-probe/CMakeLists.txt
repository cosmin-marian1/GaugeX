cmake_minimum_required(VERSION 3.20)

# A0 size probe. Usage:
#   cmake -S firmware/size-probe -B build \
#         -DARM_GCC_DIR=/path/to/arm-none-eabi/bin \
#         -DLVGL_DIR=/path/to/lvgl
#   cmake --build build -j
#   $ARM_GCC_DIR/arm-none-eabi-size build/a0
#
# LVGL 9.6.0 sources are NOT vendored; clone them separately.

if(NOT ARM_GCC_DIR)
  set(ARM_GCC_DIR "$ENV{ARM_GCC_DIR}")
endif()
if(NOT ARM_GCC_DIR)
  message(FATAL_ERROR "Set -DARM_GCC_DIR=/.../bin (arm-none-eabi-gcc)")
endif()
if(NOT LVGL_DIR)
  set(LVGL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lvgl")
endif()

set(CMAKE_C_COMPILER   ${ARM_GCC_DIR}/arm-none-eabi-gcc)
set(CMAKE_ASM_COMPILER ${ARM_GCC_DIR}/arm-none-eabi-gcc)
set(CMAKE_AR           ${ARM_GCC_DIR}/arm-none-eabi-ar)
set(CMAKE_C_COMPILER_WORKS 1)
set(CMAKE_ASM_COMPILER_WORKS 1)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

project(gaugex_size_probe C ASM)

set(CPU_FLAGS "-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard")
set(CMAKE_C_FLAGS "${CPU_FLAGS} -Os -g0 -ffunction-sections -fdata-sections -Wall -DLV_CONF_INCLUDE_SIMPLE")
set(CMAKE_EXE_LINKER_FLAGS "${CPU_FLAGS} -T ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld -nostartfiles -Wl,--gc-sections -Wl,-Map=${CMAKE_BINARY_DIR}/a0.map -specs=nano.specs -specs=nosys.specs")

file(GLOB_RECURSE LVGL_SRC ${LVGL_DIR}/src/*.c)
add_executable(a0 main.c startup.c custom_font_28.c ${LVGL_SRC})
target_include_directories(a0 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${LVGL_DIR})

add_custom_command(TARGET a0 POST_BUILD
  COMMAND ${ARM_GCC_DIR}/arm-none-eabi-size ${CMAKE_BINARY_DIR}/a0
  COMMENT "arm-none-eabi-size")
