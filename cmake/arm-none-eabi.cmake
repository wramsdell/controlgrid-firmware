# Toolchain file for Cortex-M0+ (STM32G0 / STM32C0) with arm-none-eabi-gcc.
#
# The compiler is taken from PATH, or from ARM_TOOLCHAIN_DIR if set
# (environment variable or -DARM_TOOLCHAIN_DIR=...), e.g. the
# GNU-tools-for-STM32/bin folder inside STM32CubeCLT.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

if(NOT ARM_TOOLCHAIN_DIR AND DEFINED ENV{ARM_TOOLCHAIN_DIR})
    set(ARM_TOOLCHAIN_DIR "$ENV{ARM_TOOLCHAIN_DIR}")
endif()
if(ARM_TOOLCHAIN_DIR)
    file(TO_CMAKE_PATH "${ARM_TOOLCHAIN_DIR}" ARM_TOOLCHAIN_DIR)
    set(_tc_hint HINTS "${ARM_TOOLCHAIN_DIR}" NO_DEFAULT_PATH)
endif()

find_program(CMAKE_C_COMPILER   arm-none-eabi-gcc     ${_tc_hint} REQUIRED)
find_program(CMAKE_ASM_COMPILER arm-none-eabi-gcc     ${_tc_hint} REQUIRED)
find_program(CMAKE_OBJCOPY      arm-none-eabi-objcopy ${_tc_hint} REQUIRED)
find_program(CMAKE_SIZE         arm-none-eabi-size    ${_tc_hint} REQUIRED)

# Cross-compiling: don't try to link test executables during configure
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(_cpu "-mcpu=cortex-m0plus -mthumb")
set(CMAKE_C_FLAGS_INIT   "${_cpu} -ffunction-sections -fdata-sections -fno-common")
set(CMAKE_ASM_FLAGS_INIT "${_cpu} -x assembler-with-cpp")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${_cpu} -specs=nano.specs -specs=nosys.specs -Wl,--gc-sections")

# -Og keeps timing realistic while staying debuggable
set(CMAKE_C_FLAGS_DEBUG_INIT   "-Og -g3")
set(CMAKE_C_FLAGS_RELEASE_INIT "-O2 -g")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
