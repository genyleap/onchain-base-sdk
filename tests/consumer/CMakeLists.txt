cmake_minimum_required(VERSION 4.5)
project(OnchainBaseSdkConsumer LANGUAGES CXX)

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS Defi SimpleAccount Erc20 Erc721 Erc1155 BaseFees BaseExecutionReview BaseBridge BaseOracle BaseFinality BaseAttribution BaseAttributionTransaction X402)
if(TARGET Qt6::Core OR TARGET OnchainBaseSdk::Secp256k1Recovery OR TARGET libsecp256k1::secp256k1 OR
   TARGET OnchainBaseSdk::Keccak OR TARGET ethash::keccak OR
   TARGET OnchainBaseSdk::Json OR TARGET OnchainBaseSdk::X402Json OR TARGET OnchainBaseSdk::X402Http OR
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
add_executable(onchain_http_consumer ../http_transport_tests.cpp)
target_link_libraries(onchain_http_consumer PRIVATE OnchainBaseSdk::Http)
set_target_properties(onchain_http_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS ownership invalid limits lifecycle)
    add_test(NAME installed.transport.http.${case} COMMAND onchain_http_consumer ${case})
endforeach()
add_executable(onchain_base64_consumer ../base64_tests.cpp)
target_link_libraries(onchain_base64_consumer PRIVATE OnchainBaseSdk::Base64)
set_target_properties(onchain_base64_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS vectors malformed limits)
    add_test(NAME installed.base64.${case} COMMAND onchain_base64_consumer ${case})
endforeach()
add_executable(onchain_x402_approval_consumer ../approval_tests.cpp)
target_link_libraries(onchain_x402_approval_consumer PRIVATE OnchainBaseSdk::X402Verification)
set_target_properties(onchain_x402_approval_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS lifecycle observations current verification)
    add_test(NAME installed.payment.x402.approval.${case} COMMAND onchain_x402_approval_consumer ${case})
endforeach()
add_executable(onchain_x402_digest_consumer ../authorization_digest_tests.cpp)
target_link_libraries(onchain_x402_digest_consumer PRIVATE OnchainBaseSdk::X402Digest)
set_target_properties(onchain_x402_digest_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS encoding failures)
    add_test(NAME installed.payment.x402.digest.${case} COMMAND onchain_x402_digest_consumer ${case})
endforeach()
add_executable(onchain_x402_authorization_consumer ../authorization_tests.cpp)
target_link_libraries(onchain_x402_authorization_consumer PRIVATE OnchainBaseSdk::X402Authorization)
set_target_properties(onchain_x402_authorization_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS ownership invalid window)
    add_test(NAME installed.payment.x402.authorization.${case} COMMAND onchain_x402_authorization_consumer ${case})
endforeach()
add_executable(onchain_x402_consumer ../x402_tests.cpp)
target_link_libraries(onchain_x402_consumer PRIVATE OnchainBaseSdk::X402)
set_target_properties(onchain_x402_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS profile invalid limits ownership)
    add_test(NAME installed.payment.x402.${case} COMMAND onchain_x402_consumer ${case})
endforeach()

add_executable(onchain_signing_consumer ../signing_tests.cpp)
target_link_libraries(onchain_signing_consumer PRIVATE OnchainBaseSdk::TransactionSigning)
set_target_properties(onchain_signing_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
add_test(NAME installed.signing_digest COMMAND onchain_signing_consumer)

add_executable(onchain_base_bridge_consumer ../base_bridge_tests.cpp)
target_link_libraries(onchain_base_bridge_consumer PRIVATE OnchainBaseSdk::BaseBridge)
set_target_properties(onchain_base_bridge_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS transfers rejection withdrawal portal)
    add_test(NAME installed.base.bridge.${case} COMMAND onchain_base_bridge_consumer ${case})
endforeach()

add_executable(onchain_base_oracle_consumer ../base_oracle_tests.cpp)
target_link_libraries(onchain_base_oracle_consumer PRIVATE OnchainBaseSdk::BaseOracle)
set_target_properties(onchain_base_oracle_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS calls limits results)
    add_test(NAME installed.base.oracle.${case} COMMAND onchain_base_oracle_consumer ${case})
endforeach()

add_executable(onchain_base_attribution_transaction_consumer ../base_attribution_transaction_tests.cpp)
target_link_libraries(onchain_base_attribution_transaction_consumer PRIVATE OnchainBaseSdk::BaseAttributionTransaction)
set_target_properties(onchain_base_attribution_transaction_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS vectors invalid ownership)
    add_test(NAME installed.base.attribution.transaction.${case} COMMAND onchain_base_attribution_transaction_consumer ${case})
endforeach()

add_executable(onchain_base_attribution_consumer ../base_attribution_tests.cpp)
target_link_libraries(onchain_base_attribution_consumer PRIVATE OnchainBaseSdk::BaseAttribution)
set_target_properties(onchain_base_attribution_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS vectors boundaries invalid structured structured_invalid structured_limits reference_vectors)
    add_test(NAME installed.base.attribution.${case} COMMAND onchain_base_attribution_consumer ${case})
endforeach()

add_executable(onchain_base_finality_consumer ../base_finality_tests.cpp)
target_link_libraries(onchain_base_finality_consumer PRIVATE OnchainBaseSdk::BaseFinality)
set_target_properties(onchain_base_finality_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS classification invalid)
    add_test(NAME installed.base.finality.${case} COMMAND onchain_base_finality_consumer ${case})
endforeach()

add_executable(onchain_base_fees_consumer ../base_fees_tests.cpp)
target_link_libraries(onchain_base_fees_consumer PRIVATE OnchainBaseSdk::BaseFees)
set_target_properties(onchain_base_fees_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS composition boundaries operator)
    add_test(NAME installed.base.fees.${case} COMMAND onchain_base_fees_consumer ${case})
endforeach()

add_executable(onchain_base_execution_review_consumer ../base_execution_review_tests.cpp)
target_link_libraries(onchain_base_execution_review_consumer PRIVATE OnchainBaseSdk::BaseExecutionReview OnchainBaseSdk::Defi)
set_target_properties(onchain_base_execution_review_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
add_test(NAME installed.base.execution_review COMMAND onchain_base_execution_review_consumer)

# Test-only protocol probe; no network or EVM dependency in the installed SDK.
option(ONCHAIN_BUILD_DEFI_REFERENCE_PROBE "Build external read-only/reference EVM test adapter" OFF)
if(ONCHAIN_BUILD_DEFI_REFERENCE_PROBE)
    add_executable(onchain_defi_reference_probe defi_reference_probe.cpp)
    target_link_libraries(onchain_defi_reference_probe PRIVATE OnchainBaseSdk::Defi OnchainBaseSdk::BaseExecutionReview)
    set_target_properties(onchain_defi_reference_probe PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_defi_reference_probe PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(onchain_defi_consumer ../defi_tests.cpp)
target_link_libraries(onchain_defi_consumer PRIVATE OnchainBaseSdk::Defi)
set_target_properties(onchain_defi_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS exchange liquidity lending rejection v3 v4 v4-paths router02 v4-native permit2 v4-hooks permit2-batch signature-transfer signature-transfer-batch signature-transfer-witness signature-transfer-batch-witness v4-hook-paths v4-hook-liquidity)
    add_test(NAME installed.defi.${case} COMMAND onchain_defi_consumer ${case})
endforeach()

add_executable(onchain_simple_account_consumer ../simple_account_tests.cpp)
target_link_libraries(onchain_simple_account_consumer PRIVATE OnchainBaseSdk::SimpleAccount)
set_target_properties(onchain_simple_account_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
foreach(case IN ITEMS vectors limits)
    add_test(NAME installed.account.simple.${case} COMMAND onchain_simple_account_consumer ${case})
endforeach()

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

find_package(Python3 3.10 COMPONENTS Interpreter REQUIRED)
set(ONCHAIN_CONSUMER_CODEGEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated/abi-codegen")
set(ONCHAIN_CONSUMER_CODEGEN_INTERFACE "${ONCHAIN_CONSUMER_CODEGEN_DIR}/sample.cppm")
set(ONCHAIN_CONSUMER_CODEGEN_IMPLEMENTATION "${ONCHAIN_CONSUMER_CODEGEN_DIR}/sample.cpp")
add_custom_command(
    OUTPUT "${ONCHAIN_CONSUMER_CODEGEN_INTERFACE}" "${ONCHAIN_CONSUMER_CODEGEN_IMPLEMENTATION}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${ONCHAIN_CONSUMER_CODEGEN_DIR}"
    COMMAND ${Python3_EXECUTABLE} "${OnchainBaseSdk_ABI_CODEGEN_EXECUTABLE}"
        --input "${CMAKE_CURRENT_SOURCE_DIR}/../fixtures/generated_sample_abi.json"
        --module-name onchain.generated.sample
        --output-dir "${ONCHAIN_CONSUMER_CODEGEN_DIR}"
        --stem sample
    DEPENDS
        "${OnchainBaseSdk_ABI_CODEGEN_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/../fixtures/generated_sample_abi.json"
    VERBATIM
)
add_library(onchain_codegen_bindings STATIC)
target_compile_features(onchain_codegen_bindings PUBLIC cxx_std_26)
set_target_properties(onchain_codegen_bindings PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_sources(onchain_codegen_bindings
    PUBLIC FILE_SET CXX_MODULES BASE_DIRS "${ONCHAIN_CONSUMER_CODEGEN_DIR}"
    FILES "${ONCHAIN_CONSUMER_CODEGEN_INTERFACE}"
    PRIVATE "${ONCHAIN_CONSUMER_CODEGEN_IMPLEMENTATION}")
target_link_libraries(onchain_codegen_bindings PUBLIC
    OnchainBaseSdk::Contract OnchainBaseSdk::Core OnchainBaseSdk::Abi
    OnchainBaseSdk::AbiAggregate)

add_executable(onchain_codegen_consumer ../abi_codegen_tests.cpp)
target_link_libraries(onchain_codegen_consumer PRIVATE onchain_codegen_bindings)
set_target_properties(onchain_codegen_consumer PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
add_test(NAME installed.abi.codegen COMMAND onchain_codegen_consumer)
