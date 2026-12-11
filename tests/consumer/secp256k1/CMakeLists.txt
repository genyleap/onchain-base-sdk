cmake_minimum_required(VERSION 4.5)
project(OnchainSecpConsumer LANGUAGES CXX)

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS Secp256k1)
add_executable(onchain_secp_consumer ../../secp256k1_tests.cpp)
target_link_libraries(onchain_secp_consumer PRIVATE
    OnchainBaseSdk::Secp256k1Recovery OnchainBaseSdk::Crypto OnchainBaseSdk::Core)
set_target_properties(onchain_secp_consumer PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
enable_testing()
add_test(NAME installed.secp256k1 COMMAND onchain_secp_consumer)
