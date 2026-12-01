cmake_minimum_required(VERSION 3.16)
project(union_find_cpp CXX)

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

add_executable(union_find_demo      src/union_find_demo.cpp)
add_executable(depth_experiment     src/depth_experiment.cpp)
add_executable(test_union_find      tests/test_union_find.cpp)
add_executable(missing_rank_increment pitfalls/missing_rank_increment.cpp)
add_executable(double_decrement     pitfalls/double_decrement.cpp)

enable_testing()
add_test(NAME union_find_unit COMMAND test_union_find)
# The article's printed output, checked byte for byte.
add_test(NAME output_ordered
         COMMAND ${CMAKE_COMMAND} -DPROG=$<TARGET_FILE:union_find_demo>
                 -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/ordered.txt
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)
# Both pitfalls are deterministic programs, so each test asserts its failure
# line. The depth experiment is deterministic too, but the article captures its
# numbers rather than asserting them as a test.
add_test(NAME pitfall_missing_rank COMMAND missing_rank_increment)
set_tests_properties(pitfall_missing_rank PROPERTIES
                     PASS_REGULAR_EXPRESSION "max depth with the missing increment: 9999")
add_test(NAME pitfall_double_decrement COMMAND double_decrement)
set_tests_properties(pitfall_double_decrement PROPERTIES
                     PASS_REGULAR_EXPRESSION "component count after a second double union: -1")
