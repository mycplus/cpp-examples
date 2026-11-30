cmake_minimum_required(VERSION 3.16)
project(hash_table_cpp CXX)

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

add_executable(chain_demo      src/chain_demo.cpp)
add_executable(open_demo       src/open_demo.cpp)
add_executable(test_maps       tests/test_maps.cpp)
add_executable(operator_index  pitfalls/operator_index.cpp)

# mallinfo2() is a glibc extension, so the benchmark is built on Linux only.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  add_executable(unordered_map_bench src/unordered_map_bench.cpp)
endif()

enable_testing()
add_test(NAME hash_table_unit COMMAND test_maps)
# The article's printed outputs, checked byte for byte
add_test(NAME output_chaining
         COMMAND ${CMAKE_COMMAND} -DPROG=$<TARGET_FILE:chain_demo>
                 -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/chaining.txt
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)
add_test(NAME output_open_addressing
         COMMAND ${CMAKE_COMMAND} -DPROG=$<TARGET_FILE:open_demo>
                 -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/open_addressing.txt
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)
add_test(NAME pitfall_operator_index COMMAND operator_index)
set_tests_properties(pitfall_operator_index PROPERTIES
                     PASS_REGULAR_EXPRESSION "size after the lookup: 2")

# The benchmark's output is not asserted; the test checks that the four maps
# produce the same checksum.
if(TARGET unordered_map_bench)
  add_test(NAME unordered_map_bench COMMAND unordered_map_bench)
endif()
