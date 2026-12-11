cmake_minimum_required(VERSION 4.5)
project(OnchainBaseSdkJournalConsumer LANGUAGES CXX)

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS LinuxJournal)
if(TARGET OnchainBaseSdk::RpcClient OR TARGET OnchainBaseSdk::TransactionRpc OR
   TARGET OnchainBaseSdk::Keccak OR TARGET OnchainBaseSdk::Secp256k1Recovery OR
   TARGET OnchainBaseSdk::Https OR TARGET OnchainBaseSdk::Wss)
    message(FATAL_ERROR "Journal consumer unexpectedly loaded unrelated optional components.")
endif()
add_executable(journal_consumer ../../linux_journal_tests.cpp)
target_link_libraries(journal_consumer PRIVATE OnchainBaseSdk::LinuxJournal)
set_target_properties(journal_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
enable_testing()
add_test(NAME installed.journal.linux COMMAND journal_consumer)
set_tests_properties(installed.journal.linux PROPERTIES TIMEOUT 15)
