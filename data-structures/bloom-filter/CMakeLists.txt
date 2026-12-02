cmake_minimum_required(VERSION 3.16)
project(bloom_filter_cpp CXX)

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

add_executable(bloom_filter_demo  src/bloom_filter_demo.cpp)
add_executable(fpr_experiment     src/fpr_experiment.cpp)
add_executable(test_bloom_filter  tests/test_bloom_filter.cpp)
add_executable(even_step_hash     pitfalls/even_step_hash.cpp)
add_executable(partial_clear      pitfalls/partial_clear.cpp)

enable_testing()
add_test(NAME bloom_filter_unit COMMAND test_bloom_filter)
# The article's printed output, checked byte for byte.
add_test(NAME output_ordered
         COMMAND ${CMAKE_COMMAND} -DPROG=$<TARGET_FILE:bloom_filter_demo>
                 -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/ordered.txt
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)
# Both pitfalls are deterministic programs, so each test asserts its failure line.
add_test(NAME pitfall_even_step_hash COMMAND even_step_hash)
set_tests_properties(pitfall_even_step_hash PROPERTIES
                     PASS_REGULAR_EXPRESSION
                     "violated invariant: an even step keeps every key in one parity class, so half the bit space is unreachable")
add_test(NAME pitfall_partial_clear COMMAND partial_clear)
set_tests_properties(pitfall_partial_clear PROPERTIES
                     PASS_REGULAR_EXPRESSION
                     "violated invariant: clear must zero every byte of the bit array")
# The experiment is deterministic and exits non-zero when an internal check fails.
add_test(NAME fpr_experiment COMMAND fpr_experiment)
