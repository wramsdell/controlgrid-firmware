# cg_add_firmware(<name> <sources...>)
#
# Builds <name>.elf for the current CG_TARGET, linked against the target's
# startup/clock/board code (cg_target) and the protocol library (cg_proto),
# then writes <name>.hex and <name>.bin and prints the size.
# The target directory must set CG_LINKER_SCRIPT before this is called.

set(CG_VENDOR_DIR "${PROJECT_SOURCE_DIR}/vendor")

# Fail early, with the fix, if the ST submodules have not been fetched.
function(cg_require_vendor)
    foreach(dir IN LISTS ARGN)
        if(NOT EXISTS "${CG_VENDOR_DIR}/${dir}/.git" AND NOT EXISTS "${CG_VENDOR_DIR}/${dir}/Include" AND NOT EXISTS "${CG_VENDOR_DIR}/${dir}/Inc")
            message(FATAL_ERROR
                "vendor/${dir} is missing. Run:  python scripts/bootstrap.py")
        endif()
    endforeach()
endfunction()

function(cg_add_firmware name)
    if(NOT CG_LINKER_SCRIPT)
        message(FATAL_ERROR "CG_LINKER_SCRIPT is not set for target ${CG_TARGET}")
    endif()

    add_executable(${name} ${ARGN})
    set_target_properties(${name} PROPERTIES SUFFIX ".elf")
    target_link_libraries(${name} PRIVATE cg_target cg_proto)
    target_compile_options(${name} PRIVATE -Wall -Wextra)
    target_link_options(${name} PRIVATE
        "-T${CG_LINKER_SCRIPT}"
        "-Wl,-Map=$<TARGET_FILE_DIR:${name}>/${name}.map"
        "-Wl,--print-memory-usage"
    )
    set_property(TARGET ${name} APPEND PROPERTY LINK_DEPENDS "${CG_LINKER_SCRIPT}")

    add_custom_command(TARGET ${name} POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O ihex   $<TARGET_FILE:${name}> $<TARGET_FILE_DIR:${name}>/${name}.hex
        COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${name}> $<TARGET_FILE_DIR:${name}>/${name}.bin
        COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${name}>
        VERBATIM
    )
endfunction()
