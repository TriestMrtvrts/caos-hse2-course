add_catch_executable(test_utf_trim utf-trim.cpp test.cpp)
target_link_libraries(test_utf_trim PRIVATE caos_utils benchmark)
