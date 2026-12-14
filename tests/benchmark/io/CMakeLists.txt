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
find_package(ethash 1.1.0 EXACT CONFIG REQUIRED
    PATHS "${ONCHAIN_KECCAK_PREFIX}" NO_DEFAULT_PATH)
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

# Diagnostic only; the caller must select an existing trusted CA file.
set(ONCHAIN_RUNTIME_CA_FILE "" CACHE FILEPATH "Explicit local CA file for runtime evidence")
if(ONCHAIN_RUNTIME_CA_FILE)
    if(NOT EXISTS "${ONCHAIN_RUNTIME_CA_FILE}" OR IS_DIRECTORY "${ONCHAIN_RUNTIME_CA_FILE}")
        message(FATAL_ERROR "Existing CA file required")
    endif()
    add_executable(io_runtime_evidence runtime_evidence.cpp)
    target_link_libraries(io_runtime_evidence PRIVATE OnchainBaseSdk::Https OnchainBaseSdk::Keccak
        OpenSSL::SSL OpenSSL::Crypto Boost::headers ${CMAKE_DL_LIBS})
    set_target_properties(io_runtime_evidence PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(io_runtime_evidence PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    add_test(NAME evidence.runtime.selection COMMAND io_runtime_evidence
        "${ONCHAIN_RUNTIME_CA_FILE}" "$<TARGET_FILE:OpenSSL::SSL>"
        "$<TARGET_FILE:OpenSSL::Crypto>" "$<TARGET_FILE:ethash::keccak>")
    add_test(NAME evidence.runtime.mismatch COMMAND "${CMAKE_COMMAND}"
        "-DPROBE=$<TARGET_FILE:io_runtime_evidence>"
        "-DCA=${ONCHAIN_RUNTIME_CA_FILE}" "-DSSL=$<TARGET_FILE:OpenSSL::SSL>"
        "-DCRYPTO=$<TARGET_FILE:OpenSSL::Crypto>" "-DKECCAK=$<TARGET_FILE:ethash::keccak>"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/check_runtime_mismatch.cmake")
    set_tests_properties(evidence.runtime.selection evidence.runtime.mismatch PROPERTIES TIMEOUT 30)
endif()
