cmake_minimum_required(VERSION 3.16)
project(circular_buffer_cpp CXX)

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

find_package(Threads REQUIRED)

add_executable(ring_demo  src/ring_demo.cpp)
add_executable(test_ring  tests/test_ring.cpp)
add_executable(test_spsc  tests/test_spsc.cpp)
target_link_libraries(test_spsc PRIVATE Threads::Threads)

enable_testing()
add_test(NAME ring_unit COMMAND test_ring)
# The article's printed output, checked byte for byte
add_test(NAME output_ordered
         COMMAND ${CMAKE_COMMAND} -DPROG=$<TARGET_FILE:ring_demo>
                 -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/ordered.txt
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)
add_test(NAME spsc_unit COMMAND test_spsc)

# The ThreadSanitizer build of the SPSC test. The workflow turns this on; the
# regular build does not link the TSan runtime.
option(ENABLE_TSAN "Build the SPSC test with ThreadSanitizer" OFF)
if(ENABLE_TSAN)
  if(MSVC)
    message(FATAL_ERROR "ENABLE_TSAN needs GCC or Clang")
  endif()
  add_executable(test_spsc_tsan tests/test_spsc.cpp)
  target_compile_options(test_spsc_tsan PRIVATE -fsanitize=thread -g -O1)
  target_link_options(test_spsc_tsan PRIVATE -fsanitize=thread)
  target_link_libraries(test_spsc_tsan PRIVATE Threads::Threads)
  add_test(NAME spsc_tsan COMMAND test_spsc_tsan)
  set_tests_properties(spsc_tsan PROPERTIES ENVIRONMENT "TSAN_OPTIONS=halt_on_error=1")
endif()
