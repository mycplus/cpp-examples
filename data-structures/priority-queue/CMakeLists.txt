cmake_minimum_required(VERSION 3.16)
project(priority_queue_cpp CXX)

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

add_executable(heap_demo                 src/heap_demo.cpp)
add_executable(test_heap                 tests/test_heap.cpp)
add_executable(priority_queue_max_default pitfalls/priority_queue_max_default.cpp)

# The benchmark reports machine-specific timings, so its numbers are captured
# once for the article and never compared. CTest still runs it: the program
# exits non-zero when the custom heap and std::priority_queue disagree on the
# ascending checksum.
add_executable(std_bench                 src/std_bench.cpp)

enable_testing()
add_test(NAME heap_unit COMMAND test_heap)
# The article's printed output, checked byte for byte
add_test(NAME output_ordered
         COMMAND ${CMAKE_COMMAND} -DPROG=$<TARGET_FILE:heap_demo>
                 -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/ordered.txt
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)
# The pitfall prints the max-heap order the article explains
add_test(NAME pitfall_max_default COMMAND priority_queue_max_default)
set_tests_properties(pitfall_max_default PROPERTIES
                     PASS_REGULAR_EXPRESSION "mismatch: 93 popped first where 8 was expected")
add_test(NAME std_bench_checksum COMMAND std_bench)
