cmake_minimum_required(VERSION 3.16)
project(doubly_linked_list_cpp CXX)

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

add_executable(list_demo         src/list_demo.cpp)
add_executable(std_list_bench    src/std_list_bench.cpp)
add_executable(test_list         tests/test_list.cpp)
add_executable(erase_then_deref  pitfalls/erase_then_deref.cpp)

enable_testing()
add_test(NAME list_unit COMMAND test_list)
# The article's printed output, checked byte for byte
add_test(NAME output_ordered
         COMMAND ${CMAKE_COMMAND} -DPROG=$<TARGET_FILE:list_demo>
                 -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/ordered.txt
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)
# The benchmark's figures are not asserted; the test checks that the custom list,
# std::list and std::deque all produce the same checksum.
add_test(NAME std_list_bench COMMAND std_list_bench)

# The pitfall is a deliberate use-after-free: only the AddressSanitizer job in
# .github/workflows/doubly-linked-list.yml asserts its failure, so it is built
# here but not registered as a test.
