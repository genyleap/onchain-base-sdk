cmake_minimum_required(VERSION 4.5)
project(OnchainKeccakConsumer LANGUAGES CXX)

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS Keccak UserOperation BaseBridge)
if(TARGET libsecp256k1::secp256k1 OR TARGET OnchainBaseSdk::Secp256k1Recovery)
    message(FATAL_ERROR "Keccak-only consumer loaded secp256k1.")
endif()
add_executable(onchain_keccak_consumer ../../keccak_tests.cpp)
target_link_libraries(onchain_keccak_consumer PRIVATE
    OnchainBaseSdk::Keccak OnchainBaseSdk::Crypto OnchainBaseSdk::Core
    OnchainBaseSdk::TransactionSigning OnchainBaseSdk::Transaction)
set_target_properties(onchain_keccak_consumer PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
enable_testing()
add_test(NAME installed.keccak COMMAND onchain_keccak_consumer)
add_executable(onchain_base_bridge_keccak_consumer ../../base_bridge_keccak_tests.cpp)
target_link_libraries(onchain_base_bridge_keccak_consumer PRIVATE
    OnchainBaseSdk::BaseBridge OnchainBaseSdk::Keccak)
set_target_properties(onchain_base_bridge_keccak_consumer PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
add_test(NAME installed.base.bridge.keccak COMMAND onchain_base_bridge_keccak_consumer)
add_executable(onchain_user_operation_keccak_consumer ../../user_operation_keccak_tests.cpp)
target_link_libraries(onchain_user_operation_keccak_consumer PRIVATE
    OnchainBaseSdk::UserOperation OnchainBaseSdk::Keccak)
set_target_properties(onchain_user_operation_keccak_consumer PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
add_test(NAME installed.account.operation.keccak COMMAND onchain_user_operation_keccak_consumer)
add_executable(onchain_x402_digest_keccak_consumer ../../authorization_digest_keccak_tests.cpp)
target_link_libraries(onchain_x402_digest_keccak_consumer PRIVATE OnchainBaseSdk::X402Approval OnchainBaseSdk::Keccak)
set_target_properties(onchain_x402_digest_keccak_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
add_test(NAME installed.payment.x402.digest.keccak COMMAND onchain_x402_digest_keccak_consumer)
add_test(NAME installed.payment.x402.approval.keccak COMMAND onchain_x402_digest_keccak_consumer approval)
