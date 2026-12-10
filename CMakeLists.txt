cmake_minimum_required(VERSION 3.10.5)
project(json VERSION 1.0.0 LANGUAGES C)


add_link_options(-lc -lm)
add_compile_options(-std=c89 -ansi -pedantic -Wall -Wextra)


if(NOT DEFINED JSON_MAX_STRING_LEN)
    set(JSON_MAX_STRING_LEN 128)
endif()

if(NOT DEFINED JSON_MAX_DEPTH)
    set(JSON_MAX_DEPTH 10)
endif()

if (NOT DEFINED JSON_DOUBLE_EPSILON)
    set(JSON_DOUBLE_EPSILON 0.0001)
endif()

add_definitions(
    -DJSON_MAX_STRING_LEN=${JSON_MAX_STRING_LEN}
    -DJSON_DOUBLE_EPSILON=${JSON_DOUBLE_EPSILON}
)


# lib ####
set(SRCS
    ${CMAKE_SOURCE_DIR}/src/json.c
    ${CMAKE_SOURCE_DIR}/src/json_object.c
    ${CMAKE_SOURCE_DIR}/src/json_array.c
    ${CMAKE_SOURCE_DIR}/src/json_string.c
    ${CMAKE_SOURCE_DIR}/src/json_number.c
    ${CMAKE_SOURCE_DIR}/src/json_literal.c
    ${CMAKE_SOURCE_DIR}/src/json_utils.c
)

include_directories(include)
add_library(json STATIC ${SRCS})

# Tests ####
include(CTest)
enable_testing()
add_subdirectory(tests)
