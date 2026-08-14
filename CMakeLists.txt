cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS
    components/app
    components/core
    components/platform
    components/ui)

set(PROJECT_VER "0.1.0")

find_program(AB_PYTHON NAMES python3 python REQUIRED)
set(AB_GENERATED_DIR "${CMAKE_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${AB_GENERATED_DIR}")
execute_process(
    COMMAND "${AB_PYTHON}" "${CMAKE_SOURCE_DIR}/tools/build_answers.py"
        --input "${CMAKE_SOURCE_DIR}/assets/source/answers.txt"
        --header "${AB_GENERATED_DIR}/answer_book_answers.h"
        --source "${AB_GENERATED_DIR}/answer_book_answers.c"
        --glyphs "${AB_GENERATED_DIR}/answer_book_glyphs.txt"
    RESULT_VARIABLE AB_ANSWERS_RESULT)
if(NOT AB_ANSWERS_RESULT EQUAL 0)
    message(FATAL_ERROR "Failed to generate Answer Book corpus")
endif()

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(answer_book_firmware)
