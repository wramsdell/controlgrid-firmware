cmake_minimum_required(VERSION 3.22)

# CG_TARGET selects what gets built:
#   native       host build of the protocol library and its unit tests
#   g070_nucleo  NUCLEO-G070RB prototype (runs at 48 MHz, links with C051 limits)
#   c051         STM32C051F8P6 production target
set(CG_TARGET "native" CACHE STRING "Build target: native, g070_nucleo, g071_nucleo or c051")
set_property(CACHE CG_TARGET PROPERTY STRINGS native g070_nucleo g071_nucleo c051)

project(ControlGrid VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON) # gnu11: CMSIS headers use GNU extensions
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(proto)

if(CG_TARGET STREQUAL "native")
    enable_testing()
    add_subdirectory(proto/test)
else()
    enable_language(ASM)
    include(cmake/firmware.cmake)
    add_subdirectory(targets/${CG_TARGET})
    add_subdirectory(fw/fader)
endif()
