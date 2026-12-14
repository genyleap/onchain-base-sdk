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

add_executable(onchain_defi_crypto_consumer ../../defi_crypto_tests.cpp)
target_link_libraries(onchain_defi_crypto_consumer PRIVATE
    OnchainBaseSdk::Defi OnchainBaseSdk::Keccak OnchainBaseSdk::Secp256k1Recovery)
set_target_properties(onchain_defi_crypto_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_compile_options(onchain_defi_crypto_consumer PRIVATE -Wall -Wextra -Wpedantic)
add_test(NAME installed.defi.crypto.permit2 COMMAND onchain_defi_crypto_consumer)

add_executable(onchain_x402_verification_crypto_consumer ../../authorization_verification_crypto_tests.cpp)
target_link_libraries(onchain_x402_verification_crypto_consumer PRIVATE
    OnchainBaseSdk::X402Verification OnchainBaseSdk::Keccak OnchainBaseSdk::Secp256k1Recovery)
set_target_properties(onchain_x402_verification_crypto_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS valid signature policy)
    add_test(NAME installed.payment.x402.verification.crypto.${case} COMMAND onchain_x402_verification_crypto_consumer ${case})
endforeach()

option(ONCHAIN_RUN_ISOLATED_EVM "Run read-only x402 EVM qualification" OFF)
if(ONCHAIN_RUN_ISOLATED_EVM)
    find_package(Python3 3.10 COMPONENTS Interpreter REQUIRED)
    add_test(NAME installed.payment.x402.verification.evm
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/x402_evm.py
            $<TARGET_FILE:onchain_x402_verification_crypto_consumer>)
    set_tests_properties(installed.payment.x402.verification.evm PROPERTIES TIMEOUT 180)
endif()

option(ONCHAIN_RUN_ISOLATED_X402_STATE "Run historical isolated x402 token fixture" OFF)
if(ONCHAIN_RUN_ISOLATED_X402_STATE)
    find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS X402Settlement)
    find_package(Python3 3.10 COMPONENTS Interpreter REQUIRED)
    add_executable(onchain_x402_settlement_evm_consumer x402_settlement_evm.cpp)
    target_link_libraries(onchain_x402_settlement_evm_consumer PRIVATE
        OnchainBaseSdk::X402Settlement OnchainBaseSdk::Keccak OnchainBaseSdk::Secp256k1Recovery)
    set_target_properties(onchain_x402_settlement_evm_consumer PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_x402_settlement_evm_consumer PRIVATE -Wall -Wextra -Wpedantic)
    option(ONCHAIN_FIXTURE_SANITIZERS "Instrument the isolated x402 consumer" OFF)
    if(ONCHAIN_FIXTURE_SANITIZERS)
        target_compile_options(onchain_x402_settlement_evm_consumer PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_x402_settlement_evm_consumer PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME installed.payment.x402.settlement.evm
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/x402_state.py
            $<TARGET_FILE:onchain_x402_settlement_evm_consumer>)
    set_tests_properties(installed.payment.x402.settlement.evm PROPERTIES TIMEOUT 180)
endif()

foreach(kind IN ITEMS external async)
    add_executable(onchain_${kind}_signer_consumer ${kind}_signer_tests.cpp)
    target_link_libraries(onchain_${kind}_signer_consumer PRIVATE
        OnchainBaseSdk::TransactionSigning OnchainBaseSdk::Keccak OnchainBaseSdk::Secp256k1Recovery)
    set_target_properties(onchain_${kind}_signer_consumer PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_${kind}_signer_consumer PRIVATE -Wall -Wextra -Wpedantic)
endforeach()
foreach(case IN ITEMS success malformed oversized parity scalar high-s rejected unknown unavailable
        stale wrong-signer exception)
    add_test(NAME installed.signer.${case} COMMAND onchain_external_signer_consumer ${case})
endforeach()
foreach(case IN ITEMS success cancel-before cancel-after stale-before stale-after wrong-id
        null-id rejected unavailable unknown malformed wrong-signer digest-before
        digest-after exception-before exception-after early-reply)
    add_test(NAME installed.async-signer.${case} COMMAND onchain_async_signer_consumer ${case})
endforeach()
