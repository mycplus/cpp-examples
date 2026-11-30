cmake_minimum_required(VERSION 3.16)
project(k_means CXX)

set(CMAKE_CXX_STANDARD 17 CACHE STRING "C++ standard")
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
  add_compile_options(/W4 /WX /permissive-)
else()
  add_compile_options(-Wall -Wextra -pedantic -Werror)
endif()

add_executable(kmeans_digits src/kmeans_digits.cpp)  # the article's report
add_executable(kmeans_bench src/kmeans_bench.cpp)    # timing; CTest checks it runs
add_executable(test_kmeans tests/test_kmeans.cpp)

set(TRAIN ${CMAKE_CURRENT_SOURCE_DIR}/data/digits_train.csv)
set(START ${CMAKE_CURRENT_SOURCE_DIR}/data/digits_start.csv)
enable_testing()
add_test(NAME test_kmeans COMMAND test_kmeans ${TRAIN})
set_tests_properties(test_kmeans PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
# tests/expected/lloyd_report.txt is the same file the Python version is checked against
add_test(NAME report_matches_python COMMAND ${CMAKE_COMMAND}
  -DPROG=$<TARGET_FILE:kmeans_digits>
  -DARG=${TRAIN}
  -DARG2=${START}
  -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/expected/lloyd_report.txt
  -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)
add_test(NAME bench_runs COMMAND ${CMAKE_COMMAND}
  -DPROG=$<TARGET_FILE:kmeans_bench>
  -DARG=${TRAIN}
  -DARG2=${START}
  -DCONTAINS=21\ iterations,\ inertia\ 873910.3355
  -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_output.cmake)
