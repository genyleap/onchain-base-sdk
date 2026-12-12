cmake_minimum_required(VERSION 4.5)
project(OnchainLocalEvmTransactionsConsumer LANGUAGES CXX)

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS
    Journal TransactionRpc Secp256k1 Keccak EventsRpc)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
option(ONCHAIN_RUN_ISOLATED_EVM "Enable disposable network-disabled EVM tests" OFF)
option(ONCHAIN_FIXTURE_SANITIZERS "Instrument the standalone fixture" OFF)
add_executable(local_evm_transactions main.cpp)
target_link_libraries(local_evm_transactions PRIVATE OnchainBaseSdk::Journal
    OnchainBaseSdk::TransactionRpc OnchainBaseSdk::Secp256k1Recovery
    OnchainBaseSdk::Keccak OnchainBaseSdk::EventsRpc)
set_target_properties(local_evm_transactions PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_compile_options(local_evm_transactions PRIVATE -Wall -Wextra -Wpedantic)
if(ONCHAIN_FIXTURE_SANITIZERS)
    target_compile_options(local_evm_transactions PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(local_evm_transactions PRIVATE -fsanitize=address,undefined)
endif()
enable_testing()
if(ONCHAIN_RUN_ISOLATED_EVM)
    foreach(case IN ITEMS acknowledged unknown)
        add_test(NAME installed.transactions.local-evm.${case}
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/run.py"
                    "$<TARGET_FILE:local_evm_transactions>" ${case})
        set_tests_properties(installed.transactions.local-evm.${case} PROPERTIES TIMEOUT 150)
    endforeach()
endif()
