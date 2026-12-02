cmake_minimum_required(VERSION 3.16)
project(skip_list_cpp CXX)

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_compile_options(/W4 /WX /permissive-)
else()
  add_compile_options(-Wall -Wextra -pedantic -Werror)
endif()

include_directories(include)

add_executable(skip_list_demo       src/skip_list_demo.cpp)
add_executable(level_experiment     src/level_experiment.cpp)
add_executable(lookup_experiment    src/lookup_experiment.cpp)
add_executable(test_skip_list       tests/test_skip_list.cpp)
add_executable(stale_forward_pointer pitfalls/stale_forward_pointer.cpp)
add_executable(duplicate_insert     pitfalls/duplicate_insert.cpp)

enable_testing()
add_test(NAME skip_list_unit COMMAND test_skip_list)
# The article's printed output, checked byte for byte.
add_test(NAME output_ordered
         COMMAND ${CMAKE_COMMAND} -DPROG=$<TARGET_FILE:skip_list_demo>
                 -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/ordered.txt
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)
# Both pitfalls are deterministic programs, so each test asserts its failure line.
add_test(NAME pitfall_stale_forward_pointer COMMAND stale_forward_pointer)
set_tests_properties(pitfall_stale_forward_pointer PROPERTIES
                     PASS_REGULAR_EXPRESSION "buggy search 4 -> false")
add_test(NAME pitfall_duplicate_insert COMMAND duplicate_insert)
set_tests_properties(pitfall_duplicate_insert PROPERTIES
                     PASS_REGULAR_EXPRESSION "buggy inorder: 1 2 2 3")
# Both experiments are deterministic and exit non-zero when an internal check
# fails, so a plain run is the test.
add_test(NAME level_experiment COMMAND level_experiment)
add_test(NAME lookup_experiment COMMAND lookup_experiment)
