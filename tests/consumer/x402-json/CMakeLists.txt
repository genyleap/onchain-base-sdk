cmake_minimum_required(VERSION 4.5)
project(OnchainX402JsonConsumer LANGUAGES CXX)

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS X402Json)
if(TARGET Qt6::Core OR TARGET OpenSSL::SSL OR TARGET OnchainBaseSdk::Https OR
   TARGET OnchainBaseSdk::Wss OR TARGET OnchainBaseSdk::Keccak OR
   TARGET OnchainBaseSdk::Secp256k1Recovery)
    message(FATAL_ERROR "X402 JSON consumer unexpectedly loaded an unrelated provider.")
endif()
add_executable(x402_json_consumer ../../x402_json_tests.cpp)
target_link_libraries(x402_json_consumer PRIVATE OnchainBaseSdk::X402Json)
set_target_properties(x402_json_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)

enable_testing()
foreach(case IN ITEMS profile malformed limits settlement settlement-invalid payload payload-invalid)
    add_test(NAME installed.payment.x402.json.${case} COMMAND x402_json_consumer ${case})
endforeach()
