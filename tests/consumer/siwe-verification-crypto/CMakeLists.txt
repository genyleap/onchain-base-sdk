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
