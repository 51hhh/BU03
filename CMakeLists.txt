#此文件从模板自动生成! 请勿更改!
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_VERSION 1)
cmake_minimum_required(VERSION 4.2)

# specify cross-compilers and tools
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_CXX_COMPILER arm-none-eabi-g++)
set(CMAKE_ASM_COMPILER  arm-none-eabi-gcc)
set(CMAKE_AR arm-none-eabi-ar)
set(CMAKE_OBJCOPY arm-none-eabi-objcopy)
set(CMAKE_OBJDUMP arm-none-eabi-objdump)
set(SIZE arm-none-eabi-size)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# project settings
project(LED C CXX ASM)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_C_STANDARD 11)

#Uncomment for hardware floating point
#add_compile_definitions(ARM_MATH_CM4;ARM_MATH_MATRIX_CHECK;ARM_MATH_ROUNDING)
#add_compile_options(-mfloat-abi=hard -mfpu=fpv4-sp-d16)
#add_link_options(-mfloat-abi=hard -mfpu=fpv4-sp-d16)

#Uncomment for software floating point
#add_compile_options(-mfloat-abi=soft)

add_compile_options(-mcpu=cortex-m4 -mthumb -mthumb-interwork)
add_compile_options(-ffunction-sections -fdata-sections -fno-common -fmessage-length=0)

# uncomment to mitigate c++17 absolute addresses warnings
#set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-register")

# Enable assembler files preprocessing
add_compile_options($<$<COMPILE_LANGUAGE:ASM>:-x$<SEMICOLON>assembler-with-cpp>)

if ("${CMAKE_BUILD_TYPE}" STREQUAL "Release")
    message(STATUS "Maximum optimization for speed")
    add_compile_options(-Ofast)
elseif ("${CMAKE_BUILD_TYPE}" STREQUAL "RelWithDebInfo")
    message(STATUS "Maximum optimization for speed, debug info included")
    add_compile_options(-Ofast -g)
elseif ("${CMAKE_BUILD_TYPE}" STREQUAL "MinSizeRel")
    message(STATUS "Maximum optimization for size")
    add_compile_options(-Os)
else ()
    message(STATUS "Minimal optimization, debug info included")
    add_compile_options(-Og -g)
endif ()

include_directories(
    Core/Inc
    Core/platform
    Drivers/STM32F4xx_HAL_Driver/Inc
    Drivers/STM32F4xx_HAL_Driver/Inc/Legacy
    Drivers/CMSIS/Device/ST/STM32F4xx/Include
    Drivers/CMSIS/Include
    # decadriver headers
    Lib/dw3000-decadriver/dwt_uwb_driver
    Lib/dw3000-decadriver/dwt_uwb_driver/dw3000
    Lib/dw3000-decadriver/dwt_uwb_driver/lib/qmath/include
    Lib/dw3000-decadriver/platform
    # libdeca headers
    Lib/libdeca
)

add_definitions(-DDEBUG -DUSE_HAL_DRIVER -DSTM32F407xx -DCONFIG_DW3000_CHIP_DW3000=1)

# STM32 HAL + Core sources (exclude old application/ directory)
file(GLOB_RECURSE CORE_SOURCES "Core/Inc/*.*" "Core/Src/*.*" "Core/Startup/*.*" "Core/platform/*.*")
file(GLOB_RECURSE DRIVER_SOURCES "Drivers/*.*")

# Decadriver sources
set(DECADRIVER_SOURCES
    Lib/dw3000-decadriver/dwt_uwb_driver/deca_compat.c
    Lib/dw3000-decadriver/dwt_uwb_driver/deca_interface.c
    Lib/dw3000-decadriver/dwt_uwb_driver/deca_rsl.c
    Lib/dw3000-decadriver/dwt_uwb_driver/dw3000/dw3000_device.c
    Lib/dw3000-decadriver/dwt_uwb_driver/lib/qmath/src/qmath.c
    Lib/dw3000-decadriver/platform/deca_compat.c
)

# libdeca sources
set(LIBDECA_SOURCES
    Lib/libdeca/dwhw.c
    Lib/libdeca/dwphy.c
    Lib/libdeca/dwmac.c
    Lib/libdeca/dwmac_irq.c
    Lib/libdeca/dwproto.c
    Lib/libdeca/dwtime.c
    Lib/libdeca/dwutil.c
    Lib/libdeca/mac802154.c
    Lib/libdeca/ranging.c
    Lib/libdeca/blink.c
)

set(SOURCES ${CORE_SOURCES} ${DRIVER_SOURCES} ${DECADRIVER_SOURCES} ${LIBDECA_SOURCES})

set(LINKER_SCRIPT ${CMAKE_SOURCE_DIR}/STM32F407IGHX_FLASH.ld)

add_link_options(-Wl,-gc-sections,--print-memory-usage,-Map=${PROJECT_BINARY_DIR}/${PROJECT_NAME}.map)
add_link_options(-mcpu=cortex-m4 -mthumb -mthumb-interwork)
add_link_options(-T ${LINKER_SCRIPT})

add_executable(${PROJECT_NAME}.elf ${SOURCES} ${LINKER_SCRIPT})

set(HEX_FILE ${PROJECT_BINARY_DIR}/${PROJECT_NAME}.hex)
set(BIN_FILE ${PROJECT_BINARY_DIR}/${PROJECT_NAME}.bin)

add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -Oihex $<TARGET_FILE:${PROJECT_NAME}.elf> ${HEX_FILE}
        COMMAND ${CMAKE_OBJCOPY} -Obinary $<TARGET_FILE:${PROJECT_NAME}.elf> ${BIN_FILE}
        COMMENT "Building ${HEX_FILE}
Building ${BIN_FILE}")
