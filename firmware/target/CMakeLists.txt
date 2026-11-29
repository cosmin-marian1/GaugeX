cmake_minimum_required(VERSION 3.20)

# Target build for STM32G474CB. Requires:
#   -DARM_GCC_DIR=/.../bin            (arm-none-eabi-gcc)
#   -DCMSIS_CORE=/.../Drivers/CMSIS/Include
#   -DCMSIS_DEVICE=/.../cmsis_device_g4
#   -DHAL_DIR=/.../stm32g4xx_hal_driver
#
# CMSIS core, device and HAL/LL are STM32CubeG4 submodules; they are not
# vendored here.

if(NOT ARM_GCC_DIR)
  message(FATAL_ERROR "Set -DARM_GCC_DIR=/.../bin")
endif()
if(NOT CMSIS_CORE OR NOT CMSIS_DEVICE OR NOT HAL_DIR)
  message(FATAL_ERROR "Set CMSIS_CORE, CMSIS_DEVICE and HAL_DIR")
endif()

set(CMAKE_C_COMPILER   ${ARM_GCC_DIR}/arm-none-eabi-gcc)
set(CMAKE_ASM_COMPILER ${ARM_GCC_DIR}/arm-none-eabi-gcc)
set(CMAKE_AR           ${ARM_GCC_DIR}/arm-none-eabi-ar)
set(CMAKE_C_COMPILER_WORKS 1)
set(CMAKE_ASM_COMPILER_WORKS 1)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

project(gaugex_target C ASM)

set(CPU_FLAGS "-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard")

set(CMAKE_C_FLAGS "${CPU_FLAGS} -Os -g0 -ffunction-sections -fdata-sections \
    -Wall -Wextra -Wno-unused-parameter \
    -DGAUGEX_TARGET -DSTM32G474xx -DUSE_FULL_LL_DRIVER -DUSE_HAL_DRIVER")
set(CMAKE_ASM_FLAGS "${CPU_FLAGS} -g0")
set(CMAKE_EXE_LINKER_FLAGS "${CPU_FLAGS} -T ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld \
    -Wl,--gc-sections -Wl,-Map=${CMAKE_BINARY_DIR}/gaugex.map \
    -specs=nano.specs -specs=nosys.specs")

set(FW ${CMAKE_CURRENT_SOURCE_DIR}/..)

add_executable(gaugex.elf
    main.c
    ${CMSIS_DEVICE}/Source/Templates/gcc/startup_stm32g474xx.s
    ${CMSIS_DEVICE}/Source/Templates/system_stm32g4xx.c
    ${FW}/src/can_decode.c
    ${FW}/src/gauges.c
    ${FW}/src/frame_ring.c
    ${FW}/src/debounce.c
    ${FW}/src/drivers/clock.c
    ${FW}/src/drivers/fdcan.c
    ${FW}/src/drivers/spi_dma.c
    ${FW}/src/drivers/gc9a01.c
    ${FW}/src/drivers/adc.c
    ${FW}/src/drivers/buttons.c
    ${HAL_DIR}/Src/stm32g4xx_ll_spi.c
    ${HAL_DIR}/Src/stm32g4xx_ll_adc.c
    ${HAL_DIR}/Src/stm32g4xx_ll_dma.c
    ${HAL_DIR}/Src/stm32g4xx_ll_utils.c
    ${HAL_DIR}/Src/stm32g4xx_hal.c
    ${HAL_DIR}/Src/stm32g4xx_hal_cortex.c
    ${HAL_DIR}/Src/stm32g4xx_hal_rcc.c
    ${HAL_DIR}/Src/stm32g4xx_hal_rcc_ex.c
    ${HAL_DIR}/Src/stm32g4xx_hal_gpio.c
    ${HAL_DIR}/Src/stm32g4xx_hal_dma.c
    ${HAL_DIR}/Src/stm32g4xx_hal_dma_ex.c
    ${HAL_DIR}/Src/stm32g4xx_hal_pwr.c
    ${HAL_DIR}/Src/stm32g4xx_hal_pwr_ex.c
    ${HAL_DIR}/Src/stm32g4xx_hal_exti.c
    ${HAL_DIR}/Src/stm32g4xx_hal_fdcan.c)

target_include_directories(gaugex.elf PRIVATE
    ${FW}/include
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMSIS_CORE}
    ${CMSIS_DEVICE}/Include
    ${HAL_DIR}/Inc)

# Optional: build LVGL + UI into the target.
#   -DGAUGEX_WITH_LVGL=ON -DLVGL_DIR=/path/to/lvgl
if(GAUGEX_WITH_LVGL AND LVGL_DIR)
    file(GLOB_RECURSE LVGL_SRC ${LVGL_DIR}/src/*.c)
    target_sources(gaugex.elf PRIVATE
        ${LVGL_SRC}
        ${FW}/src/ui.c
        ${CMAKE_CURRENT_SOURCE_DIR}/lvgl_port.c
        ${FW}/size-probe/custom_font_28.c)
    target_include_directories(gaugex.elf PRIVATE ${LVGL_DIR} ${FW}/size-probe)
    target_compile_definitions(gaugex.elf PRIVATE
        GAUGEX_WITH_LVGL LV_CONF_INCLUDE_SIMPLE "UI_FONT_BIG=&custom_font_28")
endif()

add_custom_command(TARGET gaugex.elf POST_BUILD
  COMMAND ${ARM_GCC_DIR}/arm-none-eabi-size ${CMAKE_BINARY_DIR}/gaugex.elf
  COMMENT "arm-none-eabi-size")
