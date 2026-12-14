cmake_minimum_required(VERSION 4.5)
project(OnchainBaseSepoliaReceiptConsumer LANGUAGES CXX)

option(ONCHAIN_RUN_LIVE_SEPOLIA "Enable read-only Base Sepolia receipt smoke" OFF)
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS BaseReceiptRpc BaseFees BaseOracleRpc RpcClient Https)
if(TARGET OnchainBaseSdk::Wss OR TARGET OnchainBaseSdk::Journal OR
   TARGET OnchainBaseSdk::Keccak OR TARGET libsecp256k1::secp256k1)
    message(FATAL_ERROR "Receipt consumer unexpectedly loaded unrelated providers.")
endif()
add_executable(base_sepolia_receipt_smoke smoke.cpp)
target_link_libraries(base_sepolia_receipt_smoke PRIVATE OnchainBaseSdk::BaseReceiptRpc
    OnchainBaseSdk::BaseFees OnchainBaseSdk::BaseOracleRpc OnchainBaseSdk::RpcClient OnchainBaseSdk::Https)
set_target_properties(base_sepolia_receipt_smoke PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_compile_options(base_sepolia_receipt_smoke PRIVATE -Wall -Wextra -Wpedantic)
enable_testing()
add_test(NAME installed.sepolia.receipt.offline COMMAND base_sepolia_receipt_smoke --offline)
set_tests_properties(installed.sepolia.receipt.offline PROPERTIES TIMEOUT 10)
if(ONCHAIN_RUN_LIVE_SEPOLIA)
    add_test(NAME installed.sepolia.receipt.live COMMAND base_sepolia_receipt_smoke --live)
    set_tests_properties(installed.sepolia.receipt.live PROPERTIES TIMEOUT 100 LABELS "live;read-only")
endif()

include("${CMAKE_CURRENT_LIST_DIR}/../live-trust.cmake")
