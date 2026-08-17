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

add_executable(
    test_board
    test_board.c
    ../components/platform/src/board.c)
target_include_directories(
    test_board PRIVATE ../components/platform/include)
target_compile_options(
    test_board PRIVATE -Wall -Wextra -Werror -pedantic)
add_test(NAME board COMMAND test_board)

add_executable(
    test_ui_layout
    test_ui_layout.c
    ../components/ui/src/ui_layout.c)
target_include_directories(
    test_ui_layout PRIVATE
    ../components/core/include
    ../components/ui/include)
target_compile_options(
    test_ui_layout PRIVATE -Wall -Wextra -Werror -pedantic)
add_test(NAME ui_layout COMMAND test_ui_layout)

add_executable(
    test_mic_effect
    test_mic_effect.c
    ../components/ui/src/ui_layout.c)
target_include_directories(
    test_mic_effect PRIVATE
    ../components/core/include
    ../components/ui/include)
target_compile_options(
    test_mic_effect PRIVATE -Wall -Wextra -Werror -pedantic)
add_test(NAME mic_effect COMMAND test_mic_effect)

add_executable(
    test_app_policy
    test_app_policy.c
    ../components/app/src/app_policy.c)
target_include_directories(
    test_app_policy PRIVATE
    ../components/app/include
    ../components/core/include)
target_compile_options(
    test_app_policy PRIVATE -Wall -Wextra -Werror -pedantic)
add_test(NAME app_policy COMMAND test_app_policy)

add_executable(
    test_resource_pack
    test_resource_pack.c
    ../components/assets/src/resource_pack.c)
target_include_directories(
    test_resource_pack PRIVATE ../components/assets/include)
target_compile_options(
    test_resource_pack PRIVATE -Wall -Wextra -Werror -pedantic)
add_test(NAME resource_pack COMMAND test_resource_pack)

add_executable(
    test_asset_policy
    test_asset_policy.c
    ../components/assets/src/asset_policy.c)
target_include_directories(
    test_asset_policy PRIVATE ../components/assets/include)
target_compile_options(
    test_asset_policy PRIVATE -Wall -Wextra -Werror -pedantic)
add_test(NAME asset_policy COMMAND test_asset_policy)
