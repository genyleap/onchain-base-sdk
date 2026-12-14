cmake_minimum_required(VERSION 4.5)
project(OnchainInstalledEnsip15Benchmark LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE STREQUAL "Release")
    message(FATAL_ERROR "Use an optimized Release build for measurements.")
endif()
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS BasenamesEnsip15)
find_package(Threads REQUIRED)

add_executable(ensip15_benchmark main.cpp)
target_link_libraries(ensip15_benchmark PRIVATE OnchainBaseSdk::BasenamesEnsip15 Threads::Threads)
set_target_properties(ensip15_benchmark PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_compile_options(ensip15_benchmark PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

enable_testing()
add_test(NAME benchmark.installed.ensip15 COMMAND ensip15_benchmark)
set_tests_properties(benchmark.installed.ensip15 PROPERTIES TIMEOUT 60 LABELS "benchmark")
