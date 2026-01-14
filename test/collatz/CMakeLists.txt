add_catch_executable(test_collatz test.cpp collatz.cpp)
target_link_libraries(test_collatz PRIVATE caos_utils)
