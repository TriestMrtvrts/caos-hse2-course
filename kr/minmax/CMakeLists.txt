enable_language(ASM)
add_catch_executable(test_minmax test.cpp solution.S call.S)
target_link_libraries(test_minmax PRIVATE caos_utils)
