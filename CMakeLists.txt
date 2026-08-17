cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS
    components/assets
    components/app
    components/core
    components/platform
    components/ui)

set(PROJECT_VER "0.1.3")

if(EXISTS "/Library/Frameworks/Python.framework/Versions/3.13/bin/python3")
    set(AB_PYTHON "/Library/Frameworks/Python.framework/Versions/3.13/bin/python3")
else()
    find_program(AB_PYTHON NAMES python3 python REQUIRED)
endif()
execute_process(
    COMMAND "${AB_PYTHON}" -c "import PIL"
    RESULT_VARIABLE AB_PIL_RESULT
    OUTPUT_QUIET ERROR_QUIET)
if(NOT AB_PIL_RESULT EQUAL 0)
    message(FATAL_ERROR "AB_PYTHON needs Pillow to generate visual assets")
endif()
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

file(GLOB_RECURSE AB_TEXT_ART_INPUTS CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/assets/source/text_art/*.png"
    "${CMAKE_SOURCE_DIR}/assets/source/text_art/*.json")
set(AB_RESOURCE_PACK "${CMAKE_BINARY_DIR}/answer_book_assets.bin")
add_custom_command(
    OUTPUT "${AB_RESOURCE_PACK}"
    COMMAND "${AB_PYTHON}" "${CMAKE_SOURCE_DIR}/tools/build_resource_pack.py"
        --style "${CMAKE_SOURCE_DIR}/assets/source/visual_style.json"
        --answers "${CMAKE_SOURCE_DIR}/assets/source/answers.txt"
        --text-art "${CMAKE_SOURCE_DIR}/assets/source/text_art"
        --output "${AB_RESOURCE_PACK}"
    DEPENDS
        "${CMAKE_SOURCE_DIR}/tools/build_resource_pack.py"
        "${CMAKE_SOURCE_DIR}/tools/build_visual_assets.py"
        "${CMAKE_SOURCE_DIR}/tools/build_answers.py"
        "${CMAKE_SOURCE_DIR}/assets/source/visual_style.json"
        "${CMAKE_SOURCE_DIR}/assets/source/answers.txt"
        ${AB_TEXT_ART_INPUTS}
    VERBATIM)
add_custom_target(answer_book_assets ALL DEPENDS "${AB_RESOURCE_PACK}")
