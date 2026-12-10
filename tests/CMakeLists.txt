include_directories(${CMAKE_SOURCE_DIR}/src)

set(COMPILE_OPTIONS "")
add_definitions(-DDEBUG)
add_link_options(-fsanitize=address,undefined)
add_compile_options(-std=c89 -ansi -pedantic -g3 -glldb -O0 -fsanitize=address,undefined -fno-omit-frame-pointer)


##################
# Test string ####
##################
set(test_index 1)
set(test_names
    "StringParser"
    "StringSerializer"
    "StringSet"
    "StringCopy"
)

add_executable(test_string_parser ${SRCS} test_string.c)
foreach(name IN LISTS test_names)
    add_test(NAME "${name}" COMMAND test_string_parser ${test_index})
    math(EXPR test_index "${test_index} + 1")
endforeach()


#########################
# Test number parser ####
#########################
set(test_index 1)
set(test_names
    "NumberParser"
    "NumberSerializer"
    "NumberSet"
    "NumberCopy"
)

add_executable(test_number_parser ${SRCS} test_number.c)
foreach(name IN LISTS test_names)
    add_test(NAME "${name}" COMMAND test_number_parser ${test_index})
    math(EXPR test_index "${test_index} + 1")
endforeach()


##########################
# Test literal parser ####
##########################
set(test_index 1)
set(test_names
    "LiteralParser"
    "LiteralSerializer"
    "LiteralCopy"
)

add_executable(literal_parser ${SRCS} test_literal.c)
foreach(name IN LISTS test_names)
    add_test(NAME "${name}" COMMAND literal_parser ${test_index})
    math(EXPR test_index "${test_index} + 1")
endforeach()


##################
# Test Object ####
##################
set(test_index 1)
set(test_names
    "ObjectParser"
    "ObjectSerializer"
    "ObjectSet"
    "ObjectCopy"
)

add_executable(test_object_parser ${SRCS} test_object.c)
foreach(name IN LISTS test_names)
    add_test(NAME "${name}" COMMAND test_object_parser ${test_index})
    math(EXPR test_index "${test_index} + 1")
endforeach()



#################
# Test Array ####
#################
set(test_index 1)
set(test_names
    "ArrayParser"
    "ArraySerializer"
    "ArrayCopy"
)

add_executable(test_array_parser ${SRCS} test_array.c)
foreach(name IN LISTS test_names)
    add_test(NAME "${name}" COMMAND test_array_parser ${test_index})
    math(EXPR test_index "${test_index} + 1")
endforeach()

