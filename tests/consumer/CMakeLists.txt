cmake_minimum_required(VERSION 4.5)
project(OnchainBaseSdkConsumer LANGUAGES CXX)

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED)
add_executable(onchain_consumer main.cpp)
target_link_libraries(onchain_consumer PRIVATE OnchainBaseSdk::Core OnchainBaseSdk::Rlp OnchainBaseSdk::Abi OnchainBaseSdk::AbiAggregate OnchainBaseSdk::Crypto)
set_target_properties(onchain_consumer PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
)
enable_testing()
add_test(NAME installed.core COMMAND onchain_consumer)
