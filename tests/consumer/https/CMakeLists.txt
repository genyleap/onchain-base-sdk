cmake_minimum_required(VERSION 4.5)
project(OnchainHttpsConsumer LANGUAGES CXX)
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS Https)
if(TARGET OnchainBaseSdk::Wss OR TARGET Boost::json OR TARGET OnchainBaseSdk::RpcClient OR
   TARGET ethash::keccak OR TARGET libsecp256k1::secp256k1)
    message(FATAL_ERROR "HTTPS-only consumer unexpectedly loaded other providers.")
endif()
add_executable(https_consumer ../../https_tests.cpp)
target_link_libraries(https_consumer PRIVATE
    OnchainBaseSdk::Https Boost::headers OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
set_target_properties(https_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
enable_testing()
foreach(case IN ITEMS success limits trust controls lifecycle dns http-status http-rejections http-controls http-chunked)
    add_test(NAME installed.https.${case} COMMAND https_consumer ${case}
        "${CMAKE_CURRENT_BINARY_DIR}/https-${case}-ca.pem")
    set_tests_properties(installed.https.${case} PROPERTIES TIMEOUT 15)
endforeach()
