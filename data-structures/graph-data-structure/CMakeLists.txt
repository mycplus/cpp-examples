cmake_minimum_required(VERSION 3.16)
project(graph_data_structure_cpp CXX)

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

add_executable(graph_demo             src/graph_demo.cpp)
add_executable(test_graph             tests/test_graph.cpp)
add_executable(dangling_list_pointer  pitfalls/dangling_list_pointer.cpp)

enable_testing()
add_test(NAME graph_unit COMMAND test_graph)
# The article's printed output, checked byte for byte
add_test(NAME output_ordered
         COMMAND ${CMAKE_COMMAND} -DPROG=$<TARGET_FILE:graph_demo>
                 -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/ordered.txt
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)

# The pitfall is a deliberate use-after-free: only the AddressSanitizer job in
# .github/workflows/graph-data-structure.yml asserts its failure, so it is built
# here but not registered as a test.
