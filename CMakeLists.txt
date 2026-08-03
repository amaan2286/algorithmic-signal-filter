cmake_minimum_required(VERSION 3.20)
project(signal_filter_comparison VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(signal_filter
    src/filters.cpp
    src/simulation.cpp)
target_include_directories(signal_filter PUBLIC include)
target_compile_options(signal_filter PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive->
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>)

add_executable(signal_filter_demo src/main.cpp)
target_link_libraries(signal_filter_demo PRIVATE signal_filter)

enable_testing()
add_executable(signal_filter_tests tests/filter_tests.cpp)
target_link_libraries(signal_filter_tests PRIVATE signal_filter)
add_test(NAME signal_filter_tests COMMAND signal_filter_tests)
