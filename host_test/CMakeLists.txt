cmake_minimum_required(VERSION 3.16)
project(answer_book_host_tests C)

enable_testing()

add_executable(test_scaffold test_scaffold.c)
target_compile_options(test_scaffold PRIVATE -Wall -Wextra -Werror -pedantic)
add_test(NAME scaffold COMMAND test_scaffold)

add_executable(
    test_audio_meter
    test_audio_meter.c
    ../components/core/src/audio_meter.c)
target_include_directories(
    test_audio_meter PRIVATE ../components/core/include)
target_compile_options(
    test_audio_meter PRIVATE -Wall -Wextra -Werror -pedantic)
target_link_libraries(test_audio_meter PRIVATE m)
add_test(NAME audio_meter COMMAND test_audio_meter)

add_executable(
    test_session
    test_session.c
    ../components/core/src/audio_meter.c
    ../components/core/src/session.c)
target_include_directories(
    test_session PRIVATE ../components/core/include)
target_compile_options(
    test_session PRIVATE -Wall -Wextra -Werror -pedantic)
target_link_libraries(test_session PRIVATE m)
add_test(NAME session COMMAND test_session)

add_executable(
    test_answer_picker
    test_answer_picker.c
    ../components/core/src/answer_picker.c)
target_include_directories(
    test_answer_picker PRIVATE ../components/core/include)
target_compile_options(
    test_answer_picker PRIVATE -Wall -Wextra -Werror -pedantic)
add_test(NAME answer_picker COMMAND test_answer_picker)
