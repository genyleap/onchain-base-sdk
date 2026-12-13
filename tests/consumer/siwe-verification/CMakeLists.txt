cmake_minimum_required(VERSION 4.5)
project(OnchainSiweVerificationConsumer LANGUAGES CXX)
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS SiweVerification)
if(TARGET Qt6::Core OR TARGET OpenSSL::SSL OR TARGET OnchainBaseSdk::Https OR
   TARGET OnchainBaseSdk::Wss OR TARGET OnchainBaseSdk::Keccak OR
   TARGET OnchainBaseSdk::Secp256k1Recovery)
    message(FATAL_ERROR "SIWE verification consumer unexpectedly loaded a concrete provider.")
endif()
add_executable(siwe_verification_consumer ../../siwe_verification_tests.cpp)
target_link_libraries(siwe_verification_consumer PRIVATE OnchainBaseSdk::SiweVerification)
set_target_properties(siwe_verification_consumer PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
enable_testing()
foreach(case IN ITEMS bytes policy checksum providers extended-bytes)
    add_test(NAME installed.identity.siwe.verification.${case}
        COMMAND siwe_verification_consumer ${case})
endforeach()
