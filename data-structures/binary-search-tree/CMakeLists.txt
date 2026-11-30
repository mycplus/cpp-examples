cmake_minimum_required(VERSION 3.16)
project(binary_search_tree_cpp CXX)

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

add_executable(bst_demo             src/bst_demo.cpp)
add_executable(test_bst             tests/test_bst.cpp)
add_executable(dangling_set_reference pitfalls/dangling_set_reference.cpp)

# The benchmark reports machine-specific timings, so it is built but not run by
# CTest. Its output is captured once for the article.
add_executable(set_bench            src/set_bench.cpp)

enable_testing()
add_test(NAME bst_unit COMMAND test_bst)
# The article's printed output, checked byte for byte
add_test(NAME output_ordered
         COMMAND ${CMAKE_COMMAND} -DPROG=$<TARGET_FILE:bst_demo>
                 -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/ordered.txt
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)

# The pitfall is a deliberate use-after-free: only the AddressSanitizer job in
# .github/workflows/binary-search-tree.yml asserts its failure, so it is built
# here but not registered as a test.
