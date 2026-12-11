cmake_minimum_required(VERSION 4.5)
project(OnchainUpstreamKeccakVectors LANGUAGES CXX)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(ETHASH_SOURCE "" CACHE PATH "Clean pinned ethash source checkout")
if(NOT ETHASH_SOURCE)
    message(FATAL_ERROR "Explicit ETHASH_SOURCE required")
endif()
execute_process(COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/extract_vectors.py"
    "${ETHASH_SOURCE}" "${CMAKE_CURRENT_BINARY_DIR}/vectors.inc"
    COMMAND_ERROR_IS_FATAL ANY)
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS Keccak)
add_executable(upstream_keccak main.cpp)
target_include_directories(upstream_keccak PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(upstream_keccak PRIVATE OnchainBaseSdk::Keccak ethash::keccak)
set_target_properties(upstream_keccak PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
option(REPLAY_SANITIZERS "Instrument replay and link against instrumented provider/SDK" OFF)
if(REPLAY_SANITIZERS)
    target_compile_options(upstream_keccak PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(upstream_keccak PRIVATE -fsanitize=address,undefined)
endif()
enable_testing()
add_test(NAME upstream.keccak.vectors COMMAND upstream_keccak)
