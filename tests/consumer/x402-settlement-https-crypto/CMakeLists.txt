cmake_minimum_required(VERSION 4.5)
project(OnchainX402SettlementHttpsCryptoConsumer LANGUAGES CXX)
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED
    COMPONENTS X402Settlement X402Http RpcCodec Https Keccak Secp256k1)
if(TARGET Qt6::Core OR TARGET OnchainBaseSdk::Wss)
    message(FATAL_ERROR "Unexpected unrelated component.")
endif()
add_executable(x402_settlement_https_crypto_consumer ../../settlement_https_crypto_tests.cpp)
target_link_libraries(x402_settlement_https_crypto_consumer PRIVATE
    OnchainBaseSdk::X402Settlement OnchainBaseSdk::X402Http OnchainBaseSdk::RpcCodec
    OnchainBaseSdk::Https OnchainBaseSdk::Keccak OnchainBaseSdk::Secp256k1Recovery
    Boost::headers OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
set_target_properties(x402_settlement_https_crypto_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
enable_testing()
foreach(case IN ITEMS matched correlation fork)
    add_test(NAME installed.payment.x402.settlement.https-crypto.${case}
        COMMAND x402_settlement_https_crypto_consumer ${case}
        "${CMAKE_CURRENT_BINARY_DIR}/x402-settlement-${case}-ca.pem")
    set_tests_properties(installed.payment.x402.settlement.https-crypto.${case} PROPERTIES TIMEOUT 30)
endforeach()
