cmake_minimum_required(VERSION 4.5)
project(OnchainRpcHttpsConsumer LANGUAGES CXX)
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS RpcClient Https Bundler)
if(TARGET ethash::keccak OR TARGET libsecp256k1::secp256k1)
    message(FATAL_ERROR "RPC/HTTPS consumer unexpectedly loaded crypto candidates.")
endif()
add_executable(rpc_https_consumer ../../rpc_https_tests.cpp)
target_link_libraries(rpc_https_consumer PRIVATE OnchainBaseSdk::RpcClient OnchainBaseSdk::Https
    OnchainBaseSdk::Bundler Boost::headers OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
set_target_properties(rpc_https_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
enable_testing()
foreach(case IN ITEMS success remote-error correlation cancel rate-limit)
    add_test(NAME installed.rpc.https.${case} COMMAND rpc_https_consumer ${case}
        "${CMAKE_CURRENT_BINARY_DIR}/rpc-https-${case}-ca.pem")
    set_tests_properties(installed.rpc.https.${case} PROPERTIES TIMEOUT 15)
endforeach()
add_test(NAME installed.rpc.https.sponsorship COMMAND rpc_https_consumer sponsorship
    "${CMAKE_CURRENT_BINARY_DIR}/rpc-https-sponsorship-ca.pem")
set_tests_properties(installed.rpc.https.sponsorship PROPERTIES TIMEOUT 60)
