cg_require_vendor(cmsis-core cmsis-device-g0 stm32g0xx-hal-driver)

add_library(cg_target OBJECT
    ${CG_VENDOR_DIR}/cmsis-device-g0/Source/Templates/gcc/startup_stm32g070xx.s
    ${CG_VENDOR_DIR}/cmsis-device-g0/Source/Templates/system_stm32g0xx.c
    board.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../common/cg_syscalls.c
)
target_include_directories(cg_target PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../common/include
    ${CG_VENDOR_DIR}/cmsis-core/Include
    ${CG_VENDOR_DIR}/cmsis-device-g0/Include
    ${CG_VENDOR_DIR}/stm32g0xx-hal-driver/Inc
)
target_compile_definitions(cg_target PUBLIC STM32G070xx CG_TARGET_G070_NUCLEO=1)
target_link_options(cg_target INTERFACE "-L${CMAKE_CURRENT_SOURCE_DIR}/../common")

set(CG_LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/g070_nucleo.ld CACHE INTERNAL "")
