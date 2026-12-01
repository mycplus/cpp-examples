cmake_minimum_required(VERSION 3.16)
project(avl_tree_cpp CXX)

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

add_executable(avl_tree_demo        src/avl_tree_demo.cpp)
add_executable(height_experiment    src/height_experiment.cpp)
add_executable(test_avl_tree        tests/test_avl_tree.cpp)
add_executable(stale_height         pitfalls/stale_height.cpp)
add_executable(delete_without_rebalance pitfalls/delete_without_rebalance.cpp)
add_executable(duplicate_keys       pitfalls/duplicate_keys.cpp)

enable_testing()
add_test(NAME avl_tree_unit COMMAND test_avl_tree)
# The article's printed output, checked byte for byte.
add_test(NAME output_ordered
         COMMAND ${CMAKE_COMMAND} -DPROG=$<TARGET_FILE:avl_tree_demo>
                 -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/ordered.txt
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)
# The three pitfalls are deterministic programs, so each test asserts its
# failure line. The height experiment is deterministic too, but the article
# captures its numbers rather than asserting them as a test.
add_test(NAME pitfall_stale_height COMMAND stale_height)
set_tests_properties(pitfall_stale_height PROPERTIES
                     PASS_REGULAR_EXPRESSION "real height of the stale tree: 4")
add_test(NAME pitfall_delete_without_rebalance COMMAND delete_without_rebalance)
set_tests_properties(pitfall_delete_without_rebalance PROPERTIES
                     PASS_REGULAR_EXPRESSION "reported height 3, real height 2")
add_test(NAME pitfall_duplicate_keys COMMAND duplicate_keys)
set_tests_properties(pitfall_duplicate_keys PROPERTIES
                     PASS_REGULAR_EXPRESSION "inorder with duplicates: 10 10 10 20 20")
# The experiment exits non-zero when the measured AVL height exceeds the bound,
# so its exit code is the assertion.
add_test(NAME height_experiment COMMAND height_experiment)
