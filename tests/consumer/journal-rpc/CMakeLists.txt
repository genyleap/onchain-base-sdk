cmake_minimum_required(VERSION 4.5)
project(OnchainBaseSdkJournalRpcConsumer LANGUAGES CXX)

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS Journal TransactionRpc Bundler)
if(TARGET OnchainBaseSdk::Https OR TARGET OnchainBaseSdk::Wss OR
   TARGET OnchainBaseSdk::Keccak OR TARGET OnchainBaseSdk::Secp256k1Recovery)
    message(FATAL_ERROR "Journal RPC consumer unexpectedly loaded unrelated optional components.")
endif()
add_executable(journal_rpc_consumer ../../journal_rpc_tests.cpp)
target_link_libraries(journal_rpc_consumer PRIVATE OnchainBaseSdk::Journal OnchainBaseSdk::TransactionRpc OnchainBaseSdk::Bundler)
set_target_properties(journal_rpc_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
enable_testing()
add_test(NAME installed.journal.restart COMMAND journal_rpc_consumer)
set_tests_properties(installed.journal.restart PROPERTIES TIMEOUT 15)
