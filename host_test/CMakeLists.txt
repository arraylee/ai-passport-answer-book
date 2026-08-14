cmake_minimum_required(VERSION 3.16)
project(answer_book_host_tests C)

enable_testing()

add_executable(test_scaffold test_scaffold.c)
target_compile_options(test_scaffold PRIVATE -Wall -Wextra -Werror -pedantic)
add_test(NAME scaffold COMMAND test_scaffold)

