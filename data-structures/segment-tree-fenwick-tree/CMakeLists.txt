cmake_minimum_required(VERSION 3.16)
project(segment_tree_fenwick_cpp CXX)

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

add_executable(range_sum_demo         src/range_sum_demo.cpp)
add_executable(workload_experiment    src/workload_experiment.cpp)
add_executable(test_range_sum         tests/test_range_sum.cpp)
add_executable(fenwick_wrong_lowbit   pitfalls/fenwick_wrong_lowbit.cpp)
add_executable(segment_tree_wrong_child pitfalls/segment_tree_wrong_child.cpp)
add_executable(prefix_update_forgets_suffix pitfalls/prefix_update_forgets_suffix.cpp)

enable_testing()
add_test(NAME range_sum_unit COMMAND test_range_sum)
# The article's printed output, checked byte for byte.
add_test(NAME output_ordered
         COMMAND ${CMAKE_COMMAND} -DPROG=$<TARGET_FILE:range_sum_demo>
                 -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/ordered.txt
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)
# The three pitfalls are deterministic programs, so each test asserts its
# failure line.
add_test(NAME pitfall_fenwick_wrong_lowbit COMMAND fenwick_wrong_lowbit)
set_tests_properties(pitfall_fenwick_wrong_lowbit PROPERTIES
                     PASS_REGULAR_EXPRESSION "wrong lowbit sum 0..7 after updates at 2 and 6: 36")
add_test(NAME pitfall_segment_tree_wrong_child COMMAND segment_tree_wrong_child)
set_tests_properties(pitfall_segment_tree_wrong_child PROPERTIES
                     PASS_REGULAR_EXPRESSION "wrong right-child sum 2..5: 25")
add_test(NAME pitfall_prefix_update_forgets_suffix COMMAND prefix_update_forgets_suffix)
set_tests_properties(pitfall_prefix_update_forgets_suffix PROPERTIES
                     PASS_REGULAR_EXPRESSION "stale sum 3..7: 20")
# The workload experiment is deterministic apart from the timings; it exits
# non-zero when the three checksums or the final totals disagree.
add_test(NAME workload_experiment COMMAND workload_experiment)
