cmake_minimum_required(VERSION 4.5)
project(OnchainSiweVerificationCryptoConsumer LANGUAGES CXX)
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED
    COMPONENTS SiweVerification Keccak Secp256k1)
if(TARGET Qt6::Core OR TARGET OpenSSL::SSL OR TARGET OnchainBaseSdk::Https OR
   TARGET OnchainBaseSdk::Wss OR TARGET OnchainBaseSdk::RpcCodec)
    message(FATAL_ERROR "SIWE verification consumer unexpectedly loaded unrelated providers.")
endif()
add_executable(siwe_verification_crypto_consumer ../../siwe_verification_crypto_tests.cpp)
target_link_libraries(siwe_verification_crypto_consumer PRIVATE
    OnchainBaseSdk::SiweVerification OnchainBaseSdk::Keccak OnchainBaseSdk::Secp256k1Recovery)
set_target_properties(siwe_verification_crypto_consumer PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
enable_testing()
foreach(case IN ITEMS valid mutation)
    add_test(NAME installed.identity.siwe.verification.crypto.${case}
        COMMAND siwe_verification_crypto_consumer ${case})
endforeach()

option(ONCHAIN_RUN_ISOLATED_SIWE_EVM "Run read-only SIWE EVM qualification" OFF)
if(ONCHAIN_RUN_ISOLATED_SIWE_EVM)
    find_package(Python3 3.10 COMPONENTS Interpreter REQUIRED)
    add_test(NAME installed.identity.siwe.verification.evm
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/siwe_evm.py
            $<TARGET_FILE:siwe_verification_crypto_consumer>)
    set_tests_properties(installed.identity.siwe.verification.evm PROPERTIES TIMEOUT 180)
endif()
