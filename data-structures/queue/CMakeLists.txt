cmake_minimum_required(VERSION 3.16)
project(queue_cpp CXX)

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

add_executable(array_queue_demo  src/array_queue_demo.cpp)
add_executable(linked_queue_demo src/linked_queue_demo.cpp)
add_executable(deque_demo        src/deque_demo.cpp)
add_executable(test_queues       tests/test_queues.cpp)

# mallinfo2() is a glibc extension, so the benchmark is built on Linux only.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  add_executable(std_queue_bench src/std_queue_bench.cpp)
endif()

enable_testing()
add_test(NAME queues_unit COMMAND test_queues)
# The article's printed outputs, checked byte for byte
add_test(NAME output_array_queue
         COMMAND ${CMAKE_COMMAND} -DPROG=$<TARGET_FILE:array_queue_demo>
                 -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/array_queue.txt
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)
add_test(NAME output_linked_queue
         COMMAND ${CMAKE_COMMAND} -DPROG=$<TARGET_FILE:linked_queue_demo>
                 -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/linked_queue.txt
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)
add_test(NAME output_deque_demo
         COMMAND ${CMAKE_COMMAND} -DPROG=$<TARGET_FILE:deque_demo>
                 -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/deque_demo.txt
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)

# The benchmark's output is not asserted; the test only checks that both
# backends produce the same checksum.
if(TARGET std_queue_bench)
  add_test(NAME std_queue_bench COMMAND std_queue_bench)
endif()
