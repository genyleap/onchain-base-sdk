cmake_minimum_required(VERSION 4.5)
project(OnchainIoBenchmark LANGUAGES CXX)

# This is a test-only Linux measurement profile, not an installed SDK target.
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT CMAKE_BUILD_TYPE STREQUAL "Release")
    message(FATAL_ERROR "Use an optimized native Linux Release build.")
endif()
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(ONCHAIN_ENABLE_SANITIZERS OFF CACHE BOOL "" FORCE)
set(ONCHAIN_ENABLE_JOURNAL ON CACHE BOOL "" FORCE)
set(ONCHAIN_ENABLE_EXPERIMENTAL_HTTPS ON CACHE BOOL "" FORCE)
set(ONCHAIN_ENABLE_EXPERIMENTAL_KECCAK ON CACHE BOOL "" FORCE)

# Expose the existing fixture dependencies in this directory. The SDK's own
# provider selection and prefix checks also run in its subdirectory.
find_package(Boost 1.83.0 EXACT CONFIG REQUIRED
    PATHS "${ONCHAIN_HTTPS_BOOST_PREFIX}" NO_DEFAULT_PATH)
set(OPENSSL_ROOT_DIR "${ONCHAIN_HTTPS_OPENSSL_PREFIX}")
find_package(OpenSSL 3.5 REQUIRED MODULE COMPONENTS SSL Crypto)
find_package(Threads REQUIRED)
add_subdirectory(../../.. sdk EXCLUDE_FROM_ALL)

add_executable(io_benchmark main.cpp)
target_link_libraries(io_benchmark PRIVATE OnchainBaseSdk::Journal OnchainBaseSdk::Keccak
    OnchainBaseSdk::Https Boost::headers OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
target_include_directories(io_benchmark PRIVATE ../..)
set_target_properties(io_benchmark PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_compile_options(io_benchmark PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

enable_testing()
add_test(NAME benchmark.io COMMAND io_benchmark)
set_tests_properties(benchmark.io PROPERTIES TIMEOUT 120 LABELS "benchmark")
