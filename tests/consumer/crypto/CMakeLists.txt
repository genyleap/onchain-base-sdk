cmake_minimum_required(VERSION 4.5)
project(OnchainCryptoConsumer LANGUAGES CXX)

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS Secp256k1 Keccak)
add_executable(onchain_crypto_consumer main.cpp)
target_link_libraries(onchain_crypto_consumer PRIVATE
    OnchainBaseSdk::Secp256k1Recovery OnchainBaseSdk::Keccak OnchainBaseSdk::TransactionSigning)
set_target_properties(onchain_crypto_consumer PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
enable_testing()
add_test(NAME installed.crypto COMMAND onchain_crypto_consumer)
