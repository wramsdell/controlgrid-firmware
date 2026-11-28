add_executable(test_proto test_proto.c)
target_link_libraries(test_proto PRIVATE cg_proto)
add_test(NAME proto COMMAND test_proto)
