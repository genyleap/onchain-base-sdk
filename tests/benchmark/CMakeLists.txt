cmake_minimum_required(VERSION 4.5)
project(OnchainReferenceBenchmark LANGUAGES CXX)

# Isolated measurement target. Never imported by the production SDK.
if(NOT CMAKE_BUILD_TYPE STREQUAL "Release")
    message(FATAL_ERROR "Use a separate optimized Release build for measurements.")
endif()
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(ONCHAIN_ENABLE_SANITIZERS OFF CACHE BOOL "" FORCE)
set(ONCHAIN_ENABLE_EXPERIMENTAL_RPC ON CACHE BOOL "" FORCE)
set(ONCHAIN_ENABLE_EXPERIMENTAL_KECCAK ON CACHE BOOL "" FORCE)
set(ONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1 ON CACHE BOOL "" FORCE)
add_subdirectory(../.. sdk EXCLUDE_FROM_ALL)

add_executable(reference_benchmark reference.cpp)
target_link_libraries(reference_benchmark PRIVATE OnchainBaseSdk::Earn OnchainBaseSdk::Stocks
    OnchainBaseSdk::Verify OnchainBaseSdk::Core OnchainBaseSdk::Abi OnchainBaseSdk::RpcCodec
    OnchainBaseSdk::Crypto OnchainBaseSdk::Keccak OnchainBaseSdk::Secp256k1Recovery)
set_target_properties(reference_benchmark PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_compile_options(reference_benchmark PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()
add_test(NAME benchmark.reference COMMAND reference_benchmark)
set_tests_properties(benchmark.reference PROPERTIES TIMEOUT 90 LABELS "benchmark")
