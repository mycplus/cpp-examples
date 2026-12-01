cmake_minimum_required(VERSION 3.16)
project(red_black_tree_cpp CXX)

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

add_executable(red_black_tree_demo    src/red_black_tree_demo.cpp)
add_executable(height_experiment      src/height_experiment.cpp)
add_executable(map_compare            src/map_compare.cpp)
add_executable(test_red_black_tree    tests/test_red_black_tree.cpp)
add_executable(red_root_after_insert  pitfalls/red_root_after_insert.cpp)
add_executable(uncle_ignored          pitfalls/uncle_ignored.cpp)
add_executable(delete_fixup_missing   pitfalls/delete_fixup_missing.cpp)

enable_testing()
add_test(NAME red_black_tree_unit COMMAND test_red_black_tree)
# The article's printed output, checked byte for byte.
add_test(NAME output_ordered
         COMMAND ${CMAKE_COMMAND} -DPROG=$<TARGET_FILE:red_black_tree_demo>
                 -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/ordered.txt
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)
# The three pitfalls are deterministic programs, so each test asserts its
# failure line. The height and map experiments are deterministic too, but the
# article captures their numbers rather than asserting them row by row; both
# exit non-zero if their own internal checks fail.
add_test(NAME pitfall_red_root_after_insert COMMAND red_root_after_insert)
set_tests_properties(pitfall_red_root_after_insert PROPERTIES
                     PASS_REGULAR_EXPRESSION "violated property: the root of a red-black tree must be black")
add_test(NAME pitfall_uncle_ignored COMMAND uncle_ignored)
set_tests_properties(pitfall_uncle_ignored PROPERTIES
                     PASS_REGULAR_EXPRESSION "first red-red violation: parent 20 has red child 10")
add_test(NAME pitfall_delete_fixup_missing COMMAND delete_fixup_missing)
set_tests_properties(pitfall_delete_fixup_missing PROPERTIES
                     PASS_REGULAR_EXPRESSION "violated property: equal black height on every root-to-nil path")
add_test(NAME height_experiment COMMAND height_experiment)
add_test(NAME map_compare COMMAND map_compare)
