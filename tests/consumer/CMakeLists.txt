cmake_minimum_required(VERSION 4.5)
project(OnchainBaseSdkConsumer LANGUAGES CXX)

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS Erc20 Erc721 Erc1155)
if(TARGET OnchainBaseSdk::Secp256k1Recovery OR TARGET libsecp256k1::secp256k1 OR
   TARGET OnchainBaseSdk::Keccak OR TARGET ethash::keccak OR
   TARGET OnchainBaseSdk::RpcCodec OR TARGET OnchainBaseSdk::RpcClient OR TARGET OnchainBaseSdk::TransactionRpc OR TARGET Boost::json OR
   TARGET OnchainBaseSdk::Https OR TARGET OnchainBaseSdk::Wss OR TARGET OpenSSL::SSL OR
   TARGET OnchainBaseSdk::LinuxJournal OR TARGET OnchainBaseSdk::Journal)
    message(FATAL_ERROR "Ordinary consumer unexpectedly loaded the experimental provider.")
endif()
add_executable(onchain_consumer main.cpp)
target_link_libraries(onchain_consumer PRIVATE OnchainBaseSdk::Core OnchainBaseSdk::Rlp OnchainBaseSdk::Abi OnchainBaseSdk::AbiAggregate OnchainBaseSdk::Crypto OnchainBaseSdk::Transport OnchainBaseSdk::Transaction)
set_target_properties(onchain_consumer PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
)
enable_testing()
add_test(NAME installed.core COMMAND onchain_consumer)
add_executable(onchain_signing_consumer ../signing_tests.cpp)
target_link_libraries(onchain_signing_consumer PRIVATE OnchainBaseSdk::TransactionSigning)
set_target_properties(onchain_signing_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
add_test(NAME installed.signing_digest COMMAND onchain_signing_consumer)

add_executable(onchain_erc20_consumer ../erc20_tests.cpp)
target_link_libraries(onchain_erc20_consumer PRIVATE OnchainBaseSdk::Erc20)
set_target_properties(onchain_erc20_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS calls results limits)
    add_test(NAME installed.erc20.${case} COMMAND onchain_erc20_consumer ${case})
endforeach()

add_executable(onchain_erc721_consumer ../erc721_tests.cpp)
target_link_libraries(onchain_erc721_consumer PRIVATE OnchainBaseSdk::Erc721)
set_target_properties(onchain_erc721_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS calls results limits)
    add_test(NAME installed.erc721.${case} COMMAND onchain_erc721_consumer ${case})
endforeach()

add_executable(onchain_erc1155_consumer ../erc1155_tests.cpp)
target_link_libraries(onchain_erc1155_consumer PRIVATE OnchainBaseSdk::Erc1155)
set_target_properties(onchain_erc1155_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS calls results limits)
    add_test(NAME installed.erc1155.${case} COMMAND onchain_erc1155_consumer ${case})
endforeach()

add_executable(onchain_events_consumer ../events_tests.cpp)
target_link_libraries(onchain_events_consumer PRIVATE OnchainBaseSdk::Events)
set_target_properties(onchain_events_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS continuity history replay replay_limits recovery checkpoint atomic_replay checkpoint_encoding)
    add_test(NAME installed.events.${case} COMMAND onchain_events_consumer ${case})
endforeach()
