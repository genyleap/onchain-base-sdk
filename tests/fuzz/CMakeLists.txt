cmake_minimum_required(VERSION 4.5)
project(OnchainFuzz LANGUAGES CXX)

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    message(FATAL_ERROR "The fuzz harness requires Clang/libFuzzer.")
endif()

# Separate test-only build: instrument production code as well as the harness.
# No normal test executables or installed package are produced/qualified here.
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(ONCHAIN_ENABLE_SANITIZERS ON CACHE BOOL "" FORCE)
add_compile_options(-fsanitize=fuzzer-no-link,address,undefined -fno-omit-frame-pointer)
add_subdirectory(../.. sdk EXCLUDE_FROM_ALL)

enable_testing()
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME fuzz.seed COMMAND Python3::Interpreter
    "${CMAKE_CURRENT_SOURCE_DIR}/seed_corpus.py" "${CMAKE_CURRENT_BINARY_DIR}/corpus")
set_tests_properties(fuzz.seed PROPERTIES FIXTURES_SETUP fuzz_corpus TIMEOUT 20)

function(onchain_fuzz name source runs)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE ${ARGN})
    set_target_properties(${name} PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic)
    target_link_options(${name} PRIVATE -fsanitize=fuzzer,address,undefined)
    string(REGEX REPLACE "^fuzz_" "" corpus "${name}")
    add_test(NAME fuzz.${corpus} COMMAND ${name}
        "-seed=20261211" "-runs=${runs}" "-max_len=4096" "-timeout=5"
        "-rss_limit_mb=1024" "-print_final_stats=1"
        "-artifact_prefix=${CMAKE_CURRENT_BINARY_DIR}/corpus/${corpus}/"
        "${CMAKE_CURRENT_BINARY_DIR}/corpus/${corpus}")
    set_tests_properties(fuzz.${corpus} PROPERTIES
        FIXTURES_REQUIRED fuzz_corpus TIMEOUT 120
        ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0:halt_on_error=1;UBSAN_OPTIONS=halt_on_error=1")
endfunction()

onchain_fuzz(fuzz_rlp rlp.cpp 25000 OnchainBaseSdk::Rlp)
onchain_fuzz(fuzz_abi abi.cpp 25000 OnchainBaseSdk::AbiAggregate OnchainBaseSdk::Abi OnchainBaseSdk::Core)
onchain_fuzz(fuzz_core core.cpp 25000 OnchainBaseSdk::Crypto OnchainBaseSdk::Core)
onchain_fuzz(fuzz_events events.cpp 25000 OnchainBaseSdk::Events OnchainBaseSdk::Core)
onchain_fuzz(fuzz_ensip15 ensip15.cpp 25000 OnchainBaseSdk::BasenamesEnsip15 OnchainBaseSdk::Basenames)
if(ONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1 AND ONCHAIN_ENABLE_EXPERIMENTAL_KECCAK)
    onchain_fuzz(fuzz_crypto crypto.cpp 5000 OnchainBaseSdk::Secp256k1Recovery OnchainBaseSdk::Keccak
        OnchainBaseSdk::Crypto OnchainBaseSdk::Core)
endif()

if(ONCHAIN_ENABLE_EXPERIMENTAL_RPC)
    onchain_fuzz(fuzz_rpc rpc.cpp 25000 OnchainBaseSdk::RpcCodec)
    onchain_fuzz(fuzz_reference reference.cpp 25000 OnchainBaseSdk::Earn OnchainBaseSdk::Stocks
        OnchainBaseSdk::Verify OnchainBaseSdk::Core)
endif()
