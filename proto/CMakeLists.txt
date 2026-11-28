add_library(cg_proto STATIC
    src/cg_crc16.c
    src/cg_frame.c
)
target_include_directories(cg_proto PUBLIC include)

if(MSVC)
    target_compile_options(cg_proto PRIVATE /W4)
else()
    target_compile_options(cg_proto PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()
