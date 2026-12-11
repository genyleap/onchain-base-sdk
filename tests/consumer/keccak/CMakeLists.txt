cmake_minimum_required(VERSION 4.5)
project(OnchainKeccakConsumer LANGUAGES CXX)

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS Keccak)
if(TARGET libsecp256k1::secp256k1 OR TARGET OnchainBaseSdk::Secp256k1Recovery)
    message(FATAL_ERROR "Keccak-only consumer loaded secp256k1.")
endif()
add_executable(onchain_keccak_consumer ../../keccak_tests.cpp)
target_link_libraries(onchain_keccak_consumer PRIVATE OnchainBaseSdk::Keccak)
set_target_properties(onchain_keccak_consumer PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
enable_testing()
add_test(NAME installed.keccak COMMAND onchain_keccak_consumer)
