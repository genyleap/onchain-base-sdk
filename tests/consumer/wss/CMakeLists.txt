cmake_minimum_required(VERSION 4.5)
project(OnchainWssConsumer LANGUAGES CXX)
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS Wss)
if(TARGET OnchainBaseSdk::Https OR TARGET Boost::json OR TARGET OnchainBaseSdk::RpcClient OR
   TARGET ethash::keccak OR TARGET libsecp256k1::secp256k1)
    message(FATAL_ERROR "WSS-only consumer unexpectedly loaded other components.")
endif()
add_executable(wss_consumer ../../wss_tests.cpp)
target_link_libraries(wss_consumer PRIVATE OnchainBaseSdk::Wss
    Boost::headers OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
set_target_properties(wss_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
enable_testing()
foreach(case IN ITEMS success limits trust controls session session-failure session-peer session-trust session-controls session-frames)
    add_test(NAME installed.wss.${case} COMMAND wss_consumer ${case}
        "${CMAKE_CURRENT_BINARY_DIR}/wss-${case}-ca.pem")
    set_tests_properties(installed.wss.${case} PROPERTIES TIMEOUT 20)
endforeach()
