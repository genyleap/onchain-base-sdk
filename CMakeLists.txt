cmake_minimum_required(VERSION 4.5)
project(Onchain_Base_SDK VERSION 0.1.0 LANGUAGES CXX)

if(NOT CMAKE_GENERATOR MATCHES "^Ninja")
    message(FATAL_ERROR "C++ module baseline requires Ninja; observed: ${CMAKE_GENERATOR}")
endif()

if(NOT ((CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND
         CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 22) OR
        (CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND
         CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 15)))
    message(FATAL_ERROR
        "Unqualified compiler candidate: ${CMAKE_CXX_COMPILER_ID} "
        "${CMAKE_CXX_COMPILER_VERSION}; use Clang 22+ or GCC 15+ with Ninja.")
endif()

include(CTest)
include(CheckCXXSourceCompiles)
set(CMAKE_REQUIRED_FLAGS "-std=c++26")
check_cxx_source_compiles([=[
#include <expected>
#ifndef __cpp_lib_expected
#error std::expected is required
#endif
int main() {
    std::expected<int, int> result{42};
    return result.value() == 42 ? 0 : 1;
}
]=] ONCHAIN_HAS_EXPECTED)
unset(CMAKE_REQUIRED_FLAGS)
if(NOT ONCHAIN_HAS_EXPECTED)
    message(FATAL_ERROR "The selected C++26 compiler/STL must provide std::expected.")
endif()

set(CMAKE_REQUIRED_FLAGS "-std=c++26")
check_cxx_source_compiles([=[
#include <functional>
#include <memory>
#include <stop_token>
#ifndef __cpp_lib_move_only_function
#error std::move_only_function is required
#endif
int main() {
    std::stop_source stop;
    std::move_only_function<void() noexcept> done{
        [owner = std::make_unique<int>(1)]() noexcept { (void)*owner; }
    };
    done();
    return stop.get_token().stop_requested() ? 1 : 0;
}
]=] ONCHAIN_HAS_TRANSPORT_CONTRACT)
unset(CMAKE_REQUIRED_FLAGS)
if(NOT ONCHAIN_HAS_TRANSPORT_CONTRACT)
    message(FATAL_ERROR "The transport contract requires std::stop_token and std::move_only_function.")
endif()

add_library(onchain_core STATIC)
add_library(OnchainBaseSdk::Core ALIAS onchain_core)
target_compile_features(onchain_core PUBLIC cxx_std_26)
set_target_properties(onchain_core PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
    POSITION_INDEPENDENT_CODE ON
)
target_sources(onchain_core
    PUBLIC FILE_SET CXX_MODULES FILES src/core/core.cppm
    PRIVATE src/core/core.cpp
)
target_compile_options(onchain_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_base64 STATIC)
add_library(OnchainBaseSdk::Base64 ALIAS onchain_base64)
target_compile_features(onchain_base64 PUBLIC cxx_std_26)
set_target_properties(onchain_base64 PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Base64)
target_sources(onchain_base64
    PUBLIC FILE_SET CXX_MODULES FILES src/encoding/base64.cppm
    PRIVATE src/encoding/base64.cpp)
target_compile_options(onchain_base64 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_rlp STATIC)
add_library(OnchainBaseSdk::Rlp ALIAS onchain_rlp)
target_compile_features(onchain_rlp PUBLIC cxx_std_26)
set_target_properties(onchain_rlp PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
    POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Rlp
)
target_sources(onchain_rlp
    PUBLIC FILE_SET CXX_MODULES FILES src/encoding/rlp.cppm
    PRIVATE src/encoding/rlp.cpp
)
target_compile_options(onchain_rlp PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_abi STATIC)
add_library(OnchainBaseSdk::Abi ALIAS onchain_abi)
target_compile_features(onchain_abi PUBLIC cxx_std_26)
set_target_properties(onchain_abi PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
    POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Abi
)
target_sources(onchain_abi
    PUBLIC FILE_SET CXX_MODULES FILES src/encoding/abi.cppm
    PRIVATE src/encoding/abi.cpp
)
target_link_libraries(onchain_abi PUBLIC OnchainBaseSdk::Core)
target_compile_options(onchain_abi PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_abi_aggregate STATIC)
add_library(OnchainBaseSdk::AbiAggregate ALIAS onchain_abi_aggregate)
target_compile_features(onchain_abi_aggregate PUBLIC cxx_std_26)
set_target_properties(onchain_abi_aggregate PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
    POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME AbiAggregate
)
target_sources(onchain_abi_aggregate
    PUBLIC FILE_SET CXX_MODULES FILES src/encoding/abi_aggregate.cppm
    PRIVATE src/encoding/abi_aggregate.cpp
)
target_link_libraries(onchain_abi_aggregate PUBLIC OnchainBaseSdk::Abi)
target_compile_options(onchain_abi_aggregate PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_crypto STATIC)
add_library(OnchainBaseSdk::Crypto ALIAS onchain_crypto)
target_compile_features(onchain_crypto PUBLIC cxx_std_26)
set_target_properties(onchain_crypto PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
    POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Crypto
)
target_sources(onchain_crypto
    PUBLIC FILE_SET CXX_MODULES FILES src/crypto/crypto.cppm
    PRIVATE src/crypto/crypto.cpp
)
target_link_libraries(onchain_crypto PUBLIC OnchainBaseSdk::Core)
target_compile_options(onchain_crypto PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_transaction STATIC)
add_library(OnchainBaseSdk::Transaction ALIAS onchain_transaction)
target_compile_features(onchain_transaction PUBLIC cxx_std_26)
set_target_properties(onchain_transaction PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
    POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Transaction
)
target_sources(onchain_transaction
    PUBLIC FILE_SET CXX_MODULES FILES src/evm/transaction.cppm
    PRIVATE src/evm/transaction.cpp
)
target_link_libraries(onchain_transaction PUBLIC OnchainBaseSdk::Core PRIVATE OnchainBaseSdk::Rlp)
target_compile_options(onchain_transaction PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_basenames STATIC)
add_library(OnchainBaseSdk::Basenames ALIAS onchain_basenames)
target_compile_features(onchain_basenames PUBLIC cxx_std_26)
set_target_properties(onchain_basenames PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Basenames)
target_sources(onchain_basenames
    PUBLIC FILE_SET CXX_MODULES FILES src/identity/basenames.cppm
    PRIVATE src/identity/basenames.cpp)
target_link_libraries(onchain_basenames PUBLIC OnchainBaseSdk::Core OnchainBaseSdk::Crypto)
target_compile_options(onchain_basenames PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_basenames_ensip15 STATIC)
add_library(OnchainBaseSdk::BasenamesEnsip15 ALIAS onchain_basenames_ensip15)
target_compile_features(onchain_basenames_ensip15 PUBLIC cxx_std_26)
set_target_properties(onchain_basenames_ensip15 PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME BasenamesEnsip15)
target_sources(onchain_basenames_ensip15
    PUBLIC FILE_SET CXX_MODULES FILES src/identity/basenames_ensip15.cppm
    PRIVATE src/identity/basenames_ensip15.cpp src/identity/ensip15_data.inc)
target_link_libraries(onchain_basenames_ensip15 PUBLIC OnchainBaseSdk::Basenames OnchainBaseSdk::Crypto)
target_compile_options(onchain_basenames_ensip15 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_basenames_resolver STATIC)
add_library(OnchainBaseSdk::BasenamesResolver ALIAS onchain_basenames_resolver)
target_compile_features(onchain_basenames_resolver PUBLIC cxx_std_26)
set_target_properties(onchain_basenames_resolver PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME BasenamesResolver)
target_sources(onchain_basenames_resolver
    PUBLIC FILE_SET CXX_MODULES FILES src/identity/basenames_resolver.cppm
    PRIVATE src/identity/basenames_resolver.cpp)
target_link_libraries(onchain_basenames_resolver PUBLIC OnchainBaseSdk::Core OnchainBaseSdk::Abi OnchainBaseSdk::Contract PRIVATE OnchainBaseSdk::Basenames)
target_compile_options(onchain_basenames_resolver PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_siwe STATIC)
add_library(OnchainBaseSdk::Siwe ALIAS onchain_siwe)
target_compile_features(onchain_siwe PUBLIC cxx_std_26)
set_target_properties(onchain_siwe PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Siwe)
target_sources(onchain_siwe
    PUBLIC FILE_SET CXX_MODULES FILES src/identity/siwe.cppm
    PRIVATE src/identity/siwe.cpp)
target_link_libraries(onchain_siwe PUBLIC OnchainBaseSdk::Core)
target_compile_options(onchain_siwe PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_siwe_verification STATIC)
add_library(OnchainBaseSdk::SiweVerification ALIAS onchain_siwe_verification)
target_compile_features(onchain_siwe_verification PUBLIC cxx_std_26)
set_target_properties(onchain_siwe_verification PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME SiweVerification)
target_sources(onchain_siwe_verification
    PUBLIC FILE_SET CXX_MODULES FILES src/identity/siwe_verification.cppm
    PRIVATE src/identity/siwe_verification.cpp)
target_link_libraries(onchain_siwe_verification PUBLIC OnchainBaseSdk::Siwe OnchainBaseSdk::Crypto)
target_compile_options(onchain_siwe_verification PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_siwe_challenge STATIC)
add_library(OnchainBaseSdk::SiweChallenge ALIAS onchain_siwe_challenge)
target_compile_features(onchain_siwe_challenge PUBLIC cxx_std_26)
set_target_properties(onchain_siwe_challenge PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME SiweChallenge)
target_sources(onchain_siwe_challenge
    PUBLIC FILE_SET CXX_MODULES FILES src/identity/siwe_challenge.cppm
    PRIVATE src/identity/siwe_challenge.cpp)
target_link_libraries(onchain_siwe_challenge PUBLIC OnchainBaseSdk::SiweVerification)
target_compile_options(onchain_siwe_challenge PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_siwe_account STATIC)
add_library(OnchainBaseSdk::SiweAccount ALIAS onchain_siwe_account)
target_compile_features(onchain_siwe_account PUBLIC cxx_std_26)
set_target_properties(onchain_siwe_account PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME SiweAccount)
target_sources(onchain_siwe_account
    PUBLIC FILE_SET CXX_MODULES FILES src/identity/siwe_account.cppm
    PRIVATE src/identity/siwe_account.cpp)
target_link_libraries(onchain_siwe_account PUBLIC OnchainBaseSdk::SiweVerification OnchainBaseSdk::BaseFinality OnchainBaseSdk::SiweChallenge)
target_compile_options(onchain_siwe_account PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_x402 STATIC)
add_library(OnchainBaseSdk::X402 ALIAS onchain_x402)
target_compile_features(onchain_x402 PUBLIC cxx_std_26)
set_target_properties(onchain_x402 PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME X402)
target_sources(onchain_x402
    PUBLIC FILE_SET CXX_MODULES FILES src/payment/x402.cppm
    PRIVATE src/payment/x402.cpp)
target_link_libraries(onchain_x402 PUBLIC OnchainBaseSdk::Core)
target_compile_options(onchain_x402 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_x402_authorization STATIC)
add_library(OnchainBaseSdk::X402Authorization ALIAS onchain_x402_authorization)
target_compile_features(onchain_x402_authorization PUBLIC cxx_std_26)
set_target_properties(onchain_x402_authorization PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME X402Authorization)
target_sources(onchain_x402_authorization
    PUBLIC FILE_SET CXX_MODULES FILES src/payment/authorization.cppm
    PRIVATE src/payment/authorization.cpp)
target_link_libraries(onchain_x402_authorization PUBLIC OnchainBaseSdk::X402)
target_compile_options(onchain_x402_authorization PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_x402_digest STATIC)
add_library(OnchainBaseSdk::X402Digest ALIAS onchain_x402_digest)
target_compile_features(onchain_x402_digest PUBLIC cxx_std_26)
set_target_properties(onchain_x402_digest PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME X402Digest)
target_sources(onchain_x402_digest
    PUBLIC FILE_SET CXX_MODULES FILES src/payment/digest.cppm
    PRIVATE src/payment/digest.cpp)
target_link_libraries(onchain_x402_digest PUBLIC OnchainBaseSdk::X402Authorization OnchainBaseSdk::Crypto)
target_compile_options(onchain_x402_digest PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_x402_approval STATIC)
add_library(OnchainBaseSdk::X402Approval ALIAS onchain_x402_approval)
target_compile_features(onchain_x402_approval PUBLIC cxx_std_26)
set_target_properties(onchain_x402_approval PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME X402Approval)
target_sources(onchain_x402_approval
    PUBLIC FILE_SET CXX_MODULES FILES src/payment/approval.cppm
    PRIVATE src/payment/approval.cpp)
target_link_libraries(onchain_x402_approval PUBLIC OnchainBaseSdk::X402Digest)
target_compile_options(onchain_x402_approval PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_x402_verification STATIC)
add_library(OnchainBaseSdk::X402Verification ALIAS onchain_x402_verification)
target_compile_features(onchain_x402_verification PUBLIC cxx_std_26)
set_target_properties(onchain_x402_verification PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME X402Verification)
target_sources(onchain_x402_verification
    PUBLIC FILE_SET CXX_MODULES FILES src/payment/verification.cppm
    PRIVATE src/payment/verification.cpp)
target_link_libraries(onchain_x402_verification PUBLIC OnchainBaseSdk::X402Approval)
target_compile_options(onchain_x402_verification PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_base_attribution_transaction STATIC)
add_library(OnchainBaseSdk::BaseAttributionTransaction ALIAS onchain_base_attribution_transaction)
target_compile_features(onchain_base_attribution_transaction PUBLIC cxx_std_26)
set_target_properties(onchain_base_attribution_transaction PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME BaseAttributionTransaction)
target_sources(onchain_base_attribution_transaction
    PUBLIC FILE_SET CXX_MODULES FILES src/base/attribution_transaction.cppm
    PRIVATE src/base/attribution_transaction.cpp)
target_link_libraries(onchain_base_attribution_transaction PUBLIC OnchainBaseSdk::Core
    OnchainBaseSdk::BaseAttribution OnchainBaseSdk::Transaction)
target_compile_options(onchain_base_attribution_transaction PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_base_attribution STATIC)
add_library(OnchainBaseSdk::BaseAttribution ALIAS onchain_base_attribution)
target_compile_features(onchain_base_attribution PUBLIC cxx_std_26)
set_target_properties(onchain_base_attribution PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME BaseAttribution)
target_sources(onchain_base_attribution
    PUBLIC FILE_SET CXX_MODULES FILES src/base/attribution.cppm
    PRIVATE src/base/attribution.cpp)
target_link_libraries(onchain_base_attribution PUBLIC OnchainBaseSdk::Core)
target_compile_options(onchain_base_attribution PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_base_finality STATIC)
add_library(OnchainBaseSdk::BaseFinality ALIAS onchain_base_finality)
target_compile_features(onchain_base_finality PUBLIC cxx_std_26)
set_target_properties(onchain_base_finality PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME BaseFinality)
target_sources(onchain_base_finality
    PUBLIC FILE_SET CXX_MODULES FILES src/base/finality.cppm
    PRIVATE src/base/finality.cpp)
target_link_libraries(onchain_base_finality PUBLIC OnchainBaseSdk::Core OnchainBaseSdk::Events)
target_compile_options(onchain_base_finality PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_base_fees STATIC)
add_library(OnchainBaseSdk::BaseFees ALIAS onchain_base_fees)
target_compile_features(onchain_base_fees PUBLIC cxx_std_26)
set_target_properties(onchain_base_fees PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME BaseFees)
target_sources(onchain_base_fees
    PUBLIC FILE_SET CXX_MODULES FILES src/base/fees.cppm
    PRIVATE src/base/fees.cpp)
target_link_libraries(onchain_base_fees PUBLIC OnchainBaseSdk::Core)
target_compile_options(onchain_base_fees PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_base_execution_review STATIC)
add_library(OnchainBaseSdk::BaseExecutionReview ALIAS onchain_base_execution_review)
target_compile_features(onchain_base_execution_review PUBLIC cxx_std_26)
set_target_properties(onchain_base_execution_review PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME BaseExecutionReview)
target_sources(onchain_base_execution_review
    PUBLIC FILE_SET CXX_MODULES FILES src/base/execution_review.cppm
    PRIVATE src/base/execution_review.cpp)
target_link_libraries(onchain_base_execution_review PUBLIC OnchainBaseSdk::Core
    OnchainBaseSdk::BaseFees OnchainBaseSdk::Contract OnchainBaseSdk::Transaction)
target_compile_options(onchain_base_execution_review PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_base_bridge STATIC)
add_library(OnchainBaseSdk::BaseBridge ALIAS onchain_base_bridge)
target_compile_features(onchain_base_bridge PUBLIC cxx_std_26)
set_target_properties(onchain_base_bridge PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME BaseBridge)
target_sources(onchain_base_bridge
    PUBLIC FILE_SET CXX_MODULES FILES src/base/bridge.cppm
    PRIVATE src/base/bridge.cpp)
target_link_libraries(onchain_base_bridge PUBLIC OnchainBaseSdk::Contract OnchainBaseSdk::Core OnchainBaseSdk::Abi OnchainBaseSdk::Crypto OnchainBaseSdk::Events PRIVATE OnchainBaseSdk::AbiAggregate OnchainBaseSdk::Rlp)
target_compile_options(onchain_base_bridge PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_base_oracle STATIC)
add_library(OnchainBaseSdk::BaseOracle ALIAS onchain_base_oracle)
target_compile_features(onchain_base_oracle PUBLIC cxx_std_26)
set_target_properties(onchain_base_oracle PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME BaseOracle)
target_sources(onchain_base_oracle
    PUBLIC FILE_SET CXX_MODULES FILES src/base/gas_price_oracle.cppm
    PRIVATE src/base/gas_price_oracle.cpp)
target_link_libraries(onchain_base_oracle PUBLIC OnchainBaseSdk::Contract OnchainBaseSdk::Core OnchainBaseSdk::Abi)
target_compile_options(onchain_base_oracle PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_contract STATIC)
add_library(OnchainBaseSdk::Contract ALIAS onchain_contract)
target_compile_features(onchain_contract PUBLIC cxx_std_26)
set_target_properties(onchain_contract PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Contract)
target_sources(onchain_contract
    PUBLIC FILE_SET CXX_MODULES FILES src/evm/contract/contract.cppm
    PRIVATE src/evm/contract/contract.cpp)
target_link_libraries(onchain_contract PUBLIC OnchainBaseSdk::Core PRIVATE OnchainBaseSdk::Abi)
target_compile_options(onchain_contract PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_user_operation STATIC)
add_library(OnchainBaseSdk::UserOperation ALIAS onchain_user_operation)
target_compile_features(onchain_user_operation PUBLIC cxx_std_26)
set_target_properties(onchain_user_operation PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME UserOperation)
target_sources(onchain_user_operation
    PUBLIC FILE_SET CXX_MODULES FILES src/evm/user_operation.cppm
    PRIVATE src/evm/user_operation.cpp)
target_link_libraries(onchain_user_operation PUBLIC OnchainBaseSdk::Core OnchainBaseSdk::Crypto)
target_compile_options(onchain_user_operation PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_defi STATIC)
add_library(OnchainBaseSdk::Defi ALIAS onchain_defi)
target_compile_features(onchain_defi PUBLIC cxx_std_26)
set_target_properties(onchain_defi PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Defi)
target_sources(onchain_defi
    PUBLIC FILE_SET CXX_MODULES FILES src/evm/contract/defi.cppm
    PRIVATE src/evm/contract/defi.cpp)
target_link_libraries(onchain_defi PUBLIC OnchainBaseSdk::Contract OnchainBaseSdk::Core OnchainBaseSdk::Abi OnchainBaseSdk::Crypto
    PRIVATE OnchainBaseSdk::AbiAggregate)
target_compile_options(onchain_defi PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_simple_account STATIC)
add_library(OnchainBaseSdk::SimpleAccount ALIAS onchain_simple_account)
target_compile_features(onchain_simple_account PUBLIC cxx_std_26)
set_target_properties(onchain_simple_account PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME SimpleAccount)
target_sources(onchain_simple_account
    PUBLIC FILE_SET CXX_MODULES FILES src/evm/contract/simple_account.cppm
    PRIVATE src/evm/contract/simple_account.cpp)
target_link_libraries(onchain_simple_account PUBLIC OnchainBaseSdk::Contract OnchainBaseSdk::Core OnchainBaseSdk::Abi)
target_compile_options(onchain_simple_account PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_erc20 STATIC)
add_library(OnchainBaseSdk::Erc20 ALIAS onchain_erc20)
target_compile_features(onchain_erc20 PUBLIC cxx_std_26)
set_target_properties(onchain_erc20 PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Erc20)
target_sources(onchain_erc20
    PUBLIC FILE_SET CXX_MODULES FILES src/evm/contract/erc20.cppm
    PRIVATE src/evm/contract/erc20.cpp)
target_link_libraries(onchain_erc20 PUBLIC OnchainBaseSdk::Contract OnchainBaseSdk::Core OnchainBaseSdk::Abi)
target_compile_options(onchain_erc20 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_erc721 STATIC)
add_library(OnchainBaseSdk::Erc721 ALIAS onchain_erc721)
target_compile_features(onchain_erc721 PUBLIC cxx_std_26)
set_target_properties(onchain_erc721 PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Erc721)
target_sources(onchain_erc721
    PUBLIC FILE_SET CXX_MODULES FILES src/evm/contract/erc721.cppm
    PRIVATE src/evm/contract/erc721.cpp)
target_link_libraries(onchain_erc721 PUBLIC OnchainBaseSdk::Contract OnchainBaseSdk::Core OnchainBaseSdk::Abi)
target_compile_options(onchain_erc721 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_erc1155 STATIC)
add_library(OnchainBaseSdk::Erc1155 ALIAS onchain_erc1155)
target_compile_features(onchain_erc1155 PUBLIC cxx_std_26)
set_target_properties(onchain_erc1155 PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Erc1155)
target_sources(onchain_erc1155
    PUBLIC FILE_SET CXX_MODULES FILES src/evm/contract/erc1155.cppm
    PRIVATE src/evm/contract/erc1155.cpp)
target_link_libraries(onchain_erc1155 PUBLIC OnchainBaseSdk::Contract OnchainBaseSdk::Core
    OnchainBaseSdk::Abi OnchainBaseSdk::AbiAggregate)
target_compile_options(onchain_erc1155 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_events STATIC)
add_library(OnchainBaseSdk::Events ALIAS onchain_events)
target_compile_features(onchain_events PUBLIC cxx_std_26)
set_target_properties(onchain_events PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Events)
target_sources(onchain_events
    PUBLIC FILE_SET CXX_MODULES FILES src/evm/events.cppm
    PRIVATE src/evm/events.cpp)
target_link_libraries(onchain_events PUBLIC OnchainBaseSdk::Core)
target_compile_options(onchain_events PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_transaction_signing STATIC)
add_library(OnchainBaseSdk::TransactionSigning ALIAS onchain_transaction_signing)
target_compile_features(onchain_transaction_signing PUBLIC cxx_std_26)
set_target_properties(onchain_transaction_signing PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME TransactionSigning)
target_sources(onchain_transaction_signing
    PUBLIC FILE_SET CXX_MODULES FILES src/evm/signing.cppm
    PRIVATE src/evm/signing.cpp)
target_link_libraries(onchain_transaction_signing PUBLIC OnchainBaseSdk::Transaction
    OnchainBaseSdk::Crypto OnchainBaseSdk::Core PRIVATE OnchainBaseSdk::Rlp)
target_compile_options(onchain_transaction_signing PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

option(ONCHAIN_ENABLE_JOURNAL "Build experimental native durable attempt journal" OFF)
option(ONCHAIN_ENABLE_LINUX_JOURNAL "Deprecated Linux-only journal compatibility option" OFF)
if(ONCHAIN_ENABLE_LINUX_JOURNAL)
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
        message(FATAL_ERROR "Legacy LinuxJournal option requires Linux; use ONCHAIN_ENABLE_JOURNAL for other candidates.")
    endif()
    set(ONCHAIN_ENABLE_JOURNAL ON)
endif()
if(ONCHAIN_ENABLE_JOURNAL)
    if(NOT CMAKE_SYSTEM_NAME MATCHES "^(Linux|Darwin|Windows)$")
        message(FATAL_ERROR "Journal has no qualified native backend candidate for ${CMAKE_SYSTEM_NAME}; supply an application-owned AttemptJournal instead.")
    endif()
    add_library(onchain_journal STATIC)
    add_library(OnchainBaseSdk::Journal ALIAS onchain_journal)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_library(OnchainBaseSdk::LinuxJournal ALIAS onchain_journal)
    endif()
    target_compile_features(onchain_journal PUBLIC cxx_std_26)
    set_target_properties(onchain_journal PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME Journal)
    target_sources(onchain_journal
        PUBLIC FILE_SET CXX_MODULES FILES src/evm/journal/journal.cppm
        PRIVATE FILE_SET journal_private_modules TYPE CXX_MODULES
            FILES src/evm/journal/journal_backend.cppm
        PRIVATE src/evm/journal/journal.cpp)
    target_link_libraries(onchain_journal PUBLIC OnchainBaseSdk::TransactionSigning
        OnchainBaseSdk::Core OnchainBaseSdk::Crypto)
    if(WIN32)
        target_sources(onchain_journal PRIVATE src/evm/journal/platform/windows.cpp)
        target_link_libraries(onchain_journal PRIVATE advapi32)
    elseif(CMAKE_SYSTEM_NAME MATCHES "^(Linux|Darwin)$")
        target_sources(onchain_journal PRIVATE src/evm/journal/platform/posix.cpp)
    endif()
    target_compile_options(onchain_journal PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

add_library(onchain_transport STATIC)
add_library(OnchainBaseSdk::Transport ALIAS onchain_transport)
target_compile_features(onchain_transport PUBLIC cxx_std_26)
set_target_properties(onchain_transport PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
    POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Transport
)
target_sources(onchain_transport
    PUBLIC FILE_SET CXX_MODULES FILES src/transport/transport.cppm
    PRIVATE src/transport/transport.cpp
)
target_compile_options(onchain_transport PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_http STATIC)
add_library(OnchainBaseSdk::Http ALIAS onchain_http)
target_compile_features(onchain_http PUBLIC cxx_std_26)
set_target_properties(onchain_http PROPERTIES
    CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Http)
target_sources(onchain_http
    PUBLIC FILE_SET CXX_MODULES FILES src/transport/http.cppm
    PRIVATE src/transport/http.cpp)
target_link_libraries(onchain_http PUBLIC OnchainBaseSdk::Transport)
target_compile_options(onchain_http PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

option(ONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1 "Build unreviewed secp256k1 recovery candidate" OFF)
set(ONCHAIN_SECP_PREFIX "" CACHE PATH "Explicit libsecp256k1 0.8.0 install prefix")
if(ONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1)
    if(NOT ONCHAIN_SECP_PREFIX OR NOT IS_DIRECTORY "${ONCHAIN_SECP_PREFIX}")
        message(FATAL_ERROR "Experimental secp256k1 requires an explicit installed provider prefix.")
    endif()
    find_package(libsecp256k1 0.8.0 EXACT CONFIG REQUIRED
        PATHS "${ONCHAIN_SECP_PREFIX}" NO_DEFAULT_PATH)
    file(REAL_PATH "${ONCHAIN_SECP_PREFIX}" secpPrefix)
    file(REAL_PATH "${libsecp256k1_DIR}" secpConfigDir)
    cmake_path(IS_PREFIX secpPrefix "${secpConfigDir}" NORMALIZE secpWithinPrefix)
    if(NOT secpWithinPrefix)
        message(FATAL_ERROR "Selected libsecp256k1 config is outside the explicit prefix.")
    endif()

    add_library(onchain_secp256k1 STATIC)
    add_library(OnchainBaseSdk::Secp256k1Recovery ALIAS onchain_secp256k1)
    target_compile_features(onchain_secp256k1 PUBLIC cxx_std_26)
    set_target_properties(onchain_secp256k1 PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_SCAN_FOR_MODULES ON
        POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME Secp256k1Recovery
    )
    target_sources(onchain_secp256k1
        PUBLIC FILE_SET CXX_MODULES FILES src/crypto/secp256k1.cppm
        PRIVATE src/crypto/secp256k1.cpp
    )
    target_link_libraries(onchain_secp256k1
        PUBLIC OnchainBaseSdk::Crypto OnchainBaseSdk::Core
        PRIVATE libsecp256k1::secp256k1
    )
    target_compile_options(onchain_secp256k1 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

option(ONCHAIN_ENABLE_EXPERIMENTAL_KECCAK "Build unreviewed ethash Keccak candidate" OFF)
set(ONCHAIN_KECCAK_PREFIX "" CACHE PATH "Explicit ethash 1.1.0 install prefix")
if(ONCHAIN_ENABLE_EXPERIMENTAL_KECCAK)
    if(NOT ONCHAIN_KECCAK_PREFIX OR NOT IS_DIRECTORY "${ONCHAIN_KECCAK_PREFIX}")
        message(FATAL_ERROR "Experimental Keccak requires an explicit installed provider prefix.")
    endif()
    find_package(ethash 1.1.0 EXACT CONFIG REQUIRED
        PATHS "${ONCHAIN_KECCAK_PREFIX}" NO_DEFAULT_PATH)
    file(REAL_PATH "${ONCHAIN_KECCAK_PREFIX}" keccakPrefix)
    file(REAL_PATH "${ethash_DIR}" keccakConfigDir)
    cmake_path(IS_PREFIX keccakPrefix "${keccakConfigDir}" NORMALIZE keccakWithinPrefix)
    if(NOT keccakWithinPrefix OR NOT TARGET ethash::keccak)
        message(FATAL_ERROR "Selected ethash Keccak config is not valid within the explicit prefix.")
    endif()

    add_library(onchain_keccak STATIC)
    add_library(OnchainBaseSdk::Keccak ALIAS onchain_keccak)
    target_compile_features(onchain_keccak PUBLIC cxx_std_26)
    set_target_properties(onchain_keccak PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_SCAN_FOR_MODULES ON
        POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME Keccak
    )
    target_sources(onchain_keccak
        PUBLIC FILE_SET CXX_MODULES FILES src/crypto/keccak.cppm
        PRIVATE src/crypto/keccak.cpp
    )
    target_link_libraries(onchain_keccak
        PUBLIC OnchainBaseSdk::Crypto OnchainBaseSdk::Core
        PRIVATE ethash::keccak
    )
    target_compile_options(onchain_keccak PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

option(ONCHAIN_ENABLE_EXPERIMENTAL_RPC "Build candidate Boost.JSON RPC codec" OFF)
set(ONCHAIN_BOOST_JSON_PREFIX "" CACHE PATH "Explicit installed Boost 1.83.0 prefix")
if(ONCHAIN_ENABLE_EXPERIMENTAL_RPC)
    if(NOT ONCHAIN_BOOST_JSON_PREFIX OR NOT IS_DIRECTORY "${ONCHAIN_BOOST_JSON_PREFIX}")
        message(FATAL_ERROR "Experimental RPC requires an explicit installed Boost prefix.")
    endif()
    find_package(Boost 1.83.0 EXACT CONFIG REQUIRED COMPONENTS json
        PATHS "${ONCHAIN_BOOST_JSON_PREFIX}" NO_DEFAULT_PATH)
    file(REAL_PATH "${ONCHAIN_BOOST_JSON_PREFIX}" boostPrefix)
    foreach(configDirectory IN ITEMS Boost_DIR boost_json_DIR)
        file(REAL_PATH "${${configDirectory}}" boostConfigDir)
        cmake_path(IS_PREFIX boostPrefix "${boostConfigDir}" NORMALIZE boostWithinPrefix)
        if(NOT boostWithinPrefix)
            message(FATAL_ERROR "Selected Boost config is outside the explicit prefix.")
        endif()
    endforeach()
    add_library(onchain_json STATIC)
    add_library(OnchainBaseSdk::Json ALIAS onchain_json)
    target_compile_features(onchain_json PUBLIC cxx_std_26)
    set_target_properties(onchain_json PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME Json)
    target_sources(onchain_json
        PUBLIC FILE_SET CXX_MODULES FILES src/encoding/json.cppm
        PRIVATE src/encoding/json.cpp)
    target_link_libraries(onchain_json PRIVATE Boost::json)
    target_compile_options(onchain_json PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    add_library(onchain_stocks STATIC)
    add_library(OnchainBaseSdk::Stocks ALIAS onchain_stocks)
    target_compile_features(onchain_stocks PUBLIC cxx_std_26)
    set_target_properties(onchain_stocks PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME Stocks)
    target_sources(onchain_stocks
        PUBLIC FILE_SET CXX_MODULES FILES src/base/stocks.cppm
        PRIVATE src/base/stocks.cpp)
    target_link_libraries(onchain_stocks PUBLIC OnchainBaseSdk::Core OnchainBaseSdk::Json OnchainBaseSdk::Abi OnchainBaseSdk::Contract OnchainBaseSdk::Erc20 OnchainBaseSdk::BaseFinality)
    target_compile_options(onchain_stocks PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_earn STATIC)
    add_library(OnchainBaseSdk::Earn ALIAS onchain_earn)
    target_compile_features(onchain_earn PUBLIC cxx_std_26)
    set_target_properties(onchain_earn PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME Earn)
    target_sources(onchain_earn
        PUBLIC FILE_SET CXX_MODULES FILES src/base/earn.cppm
        PRIVATE src/base/earn.cpp)
    target_link_libraries(onchain_earn PUBLIC OnchainBaseSdk::Core OnchainBaseSdk::Json OnchainBaseSdk::Abi OnchainBaseSdk::Contract OnchainBaseSdk::Erc20 OnchainBaseSdk::BaseFinality)
    target_compile_options(onchain_earn PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_read_http STATIC)
    add_library(OnchainBaseSdk::ReadHttp ALIAS onchain_read_http)
    target_compile_features(onchain_read_http PUBLIC cxx_std_26)
    set_target_properties(onchain_read_http PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME ReadHttp)
    target_sources(onchain_read_http
        PUBLIC FILE_SET CXX_MODULES FILES src/base/read_http.cppm
        PRIVATE src/base/read_http.cpp)
    target_link_libraries(onchain_read_http PUBLIC OnchainBaseSdk::Earn OnchainBaseSdk::Stocks OnchainBaseSdk::Http)
    target_compile_options(onchain_read_http PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_verify STATIC)
    add_library(OnchainBaseSdk::Verify ALIAS onchain_verify)
    target_compile_features(onchain_verify PUBLIC cxx_std_26)
    set_target_properties(onchain_verify PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME Verify)
    target_sources(onchain_verify
        PUBLIC FILE_SET CXX_MODULES FILES src/identity/verify.cppm
        PRIVATE src/identity/verify.cpp)
    target_link_libraries(onchain_verify PUBLIC OnchainBaseSdk::Core OnchainBaseSdk::Json OnchainBaseSdk::Siwe OnchainBaseSdk::Crypto OnchainBaseSdk::SiweChallenge OnchainBaseSdk::SiweAccount OnchainBaseSdk::BaseFinality OnchainBaseSdk::Abi OnchainBaseSdk::Contract)
    target_compile_options(onchain_verify PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_x402_json STATIC)
    add_library(OnchainBaseSdk::X402Json ALIAS onchain_x402_json)
    target_compile_features(onchain_x402_json PUBLIC cxx_std_26)
    set_target_properties(onchain_x402_json PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME X402Json)
    target_sources(onchain_x402_json
        PUBLIC FILE_SET CXX_MODULES FILES src/payment/x402_json.cppm
        PRIVATE src/payment/x402_json.cpp)
    target_link_libraries(onchain_x402_json PUBLIC OnchainBaseSdk::X402 OnchainBaseSdk::Json)
    target_compile_options(onchain_x402_json PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    add_library(onchain_x402_payload STATIC)
    add_library(OnchainBaseSdk::X402Payload ALIAS onchain_x402_payload)
    target_compile_features(onchain_x402_payload PUBLIC cxx_std_26)
    set_target_properties(onchain_x402_payload PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME X402Payload)
    target_sources(onchain_x402_payload
        PUBLIC FILE_SET CXX_MODULES FILES src/payment/payload.cppm
        PRIVATE src/payment/payload.cpp)
    target_link_libraries(onchain_x402_payload PUBLIC OnchainBaseSdk::X402Json OnchainBaseSdk::X402Verification)
    target_compile_options(onchain_x402_payload PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    add_library(onchain_x402_settlement STATIC)
    add_library(OnchainBaseSdk::X402Settlement ALIAS onchain_x402_settlement)
    target_compile_features(onchain_x402_settlement PUBLIC cxx_std_26)
    set_target_properties(onchain_x402_settlement PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME X402Settlement)
    target_sources(onchain_x402_settlement
        PUBLIC FILE_SET CXX_MODULES FILES src/payment/settlement.cppm
        PRIVATE src/payment/settlement.cpp)
    target_link_libraries(onchain_x402_settlement PUBLIC OnchainBaseSdk::X402Json OnchainBaseSdk::X402Verification OnchainBaseSdk::BaseFinality)
    target_compile_options(onchain_x402_settlement PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    add_library(onchain_x402_http STATIC)
    add_library(OnchainBaseSdk::X402Http ALIAS onchain_x402_http)
    target_compile_features(onchain_x402_http PUBLIC cxx_std_26)
    set_target_properties(onchain_x402_http PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME X402Http)
    target_sources(onchain_x402_http
        PUBLIC FILE_SET CXX_MODULES FILES src/payment/x402_http.cppm
        PRIVATE src/payment/x402_http.cpp)
    target_link_libraries(onchain_x402_http PUBLIC OnchainBaseSdk::Base64 OnchainBaseSdk::X402 OnchainBaseSdk::X402Json OnchainBaseSdk::Http)
    target_compile_options(onchain_x402_http PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    add_library(onchain_rpc_codec STATIC)
    add_library(OnchainBaseSdk::RpcCodec ALIAS onchain_rpc_codec)
    target_compile_features(onchain_rpc_codec PUBLIC cxx_std_26)
    set_target_properties(onchain_rpc_codec PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME RpcCodec)
    target_sources(onchain_rpc_codec
        PUBLIC FILE_SET CXX_MODULES FILES src/rpc/codec.cppm
        PRIVATE src/rpc/codec.cpp)
    target_link_libraries(onchain_rpc_codec PRIVATE OnchainBaseSdk::Json Boost::json)
    target_compile_options(onchain_rpc_codec PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_rpc_client STATIC)
    add_library(OnchainBaseSdk::RpcClient ALIAS onchain_rpc_client)
    target_compile_features(onchain_rpc_client PUBLIC cxx_std_26)
    set_target_properties(onchain_rpc_client PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME RpcClient)
    target_sources(onchain_rpc_client
        PUBLIC FILE_SET CXX_MODULES FILES src/rpc/client.cppm
        PRIVATE src/rpc/client.cpp)
    target_link_libraries(onchain_rpc_client PUBLIC OnchainBaseSdk::RpcCodec OnchainBaseSdk::Transport)
    target_compile_options(onchain_rpc_client PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_bundler STATIC)
    add_library(OnchainBaseSdk::Bundler ALIAS onchain_bundler)
    target_compile_features(onchain_bundler PUBLIC cxx_std_26)
    set_target_properties(onchain_bundler PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME Bundler)
    target_sources(onchain_bundler
        PUBLIC FILE_SET CXX_MODULES FILES src/evm/bundler.cppm
        PRIVATE src/evm/bundler.cpp)
    target_link_libraries(onchain_bundler PUBLIC OnchainBaseSdk::Core OnchainBaseSdk::RpcCodec OnchainBaseSdk::Json OnchainBaseSdk::UserOperation OnchainBaseSdk::Crypto)
    target_compile_options(onchain_bundler PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_base_receipt_rpc STATIC)
    add_library(OnchainBaseSdk::BaseReceiptRpc ALIAS onchain_base_receipt_rpc)
    target_compile_features(onchain_base_receipt_rpc PUBLIC cxx_std_26)
    set_target_properties(onchain_base_receipt_rpc PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME BaseReceiptRpc)
    target_sources(onchain_base_receipt_rpc
        PUBLIC FILE_SET CXX_MODULES FILES src/base/receipt_rpc.cppm
        PRIVATE src/base/receipt_rpc.cpp)
    target_link_libraries(onchain_base_receipt_rpc PUBLIC OnchainBaseSdk::Core OnchainBaseSdk::RpcCodec)
    target_compile_options(onchain_base_receipt_rpc PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_stocks_rpc STATIC)
    add_library(OnchainBaseSdk::StocksRpc ALIAS onchain_stocks_rpc)
    target_compile_features(onchain_stocks_rpc PUBLIC cxx_std_26)
    set_target_properties(onchain_stocks_rpc PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME StocksRpc)
    target_sources(onchain_stocks_rpc
        PUBLIC FILE_SET CXX_MODULES FILES src/base/stocks_rpc.cppm
        PRIVATE src/base/stocks_rpc.cpp)
    target_link_libraries(onchain_stocks_rpc PUBLIC OnchainBaseSdk::Stocks
        OnchainBaseSdk::Contract OnchainBaseSdk::Core OnchainBaseSdk::BaseFinality
        OnchainBaseSdk::Events OnchainBaseSdk::EventsRpc OnchainBaseSdk::RpcClient
        OnchainBaseSdk::RpcCodec OnchainBaseSdk::Transport)
    target_compile_options(onchain_stocks_rpc PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_earn_rpc STATIC)
    add_library(OnchainBaseSdk::EarnRpc ALIAS onchain_earn_rpc)
    target_compile_features(onchain_earn_rpc PUBLIC cxx_std_26)
    set_target_properties(onchain_earn_rpc PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME EarnRpc)
    target_sources(onchain_earn_rpc
        PUBLIC FILE_SET CXX_MODULES FILES src/base/earn_rpc.cppm
        PRIVATE src/base/earn_rpc.cpp)
    target_link_libraries(onchain_earn_rpc PUBLIC OnchainBaseSdk::Earn OnchainBaseSdk::Abi
        OnchainBaseSdk::Contract OnchainBaseSdk::Erc20
        OnchainBaseSdk::Core OnchainBaseSdk::BaseFinality OnchainBaseSdk::Events
        OnchainBaseSdk::EventsRpc OnchainBaseSdk::RpcClient OnchainBaseSdk::RpcCodec
        OnchainBaseSdk::Transport)
    target_compile_options(onchain_earn_rpc PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_verify_rpc STATIC)
    add_library(OnchainBaseSdk::VerifyRpc ALIAS onchain_verify_rpc)
    target_compile_features(onchain_verify_rpc PUBLIC cxx_std_26)
    set_target_properties(onchain_verify_rpc PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME VerifyRpc)
    target_sources(onchain_verify_rpc
        PUBLIC FILE_SET CXX_MODULES FILES src/identity/verify_rpc.cppm
        PRIVATE src/identity/verify_rpc.cpp)
    target_link_libraries(onchain_verify_rpc PUBLIC OnchainBaseSdk::Verify OnchainBaseSdk::Contract
        OnchainBaseSdk::Core OnchainBaseSdk::BaseFinality OnchainBaseSdk::Events
        OnchainBaseSdk::EventsRpc OnchainBaseSdk::RpcClient OnchainBaseSdk::RpcCodec
        OnchainBaseSdk::Transport)
    target_compile_options(onchain_verify_rpc PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_siwe_account_rpc STATIC)
    add_library(OnchainBaseSdk::SiweAccountRpc ALIAS onchain_siwe_account_rpc)
    target_compile_features(onchain_siwe_account_rpc PUBLIC cxx_std_26)
    set_target_properties(onchain_siwe_account_rpc PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME SiweAccountRpc)
    target_sources(onchain_siwe_account_rpc
        PUBLIC FILE_SET CXX_MODULES FILES src/identity/siwe_account_rpc.cppm
        PRIVATE src/identity/siwe_account_rpc.cpp)
    target_link_libraries(onchain_siwe_account_rpc PUBLIC OnchainBaseSdk::SiweAccount
        OnchainBaseSdk::Core OnchainBaseSdk::BaseFinality OnchainBaseSdk::Events
        OnchainBaseSdk::EventsRpc OnchainBaseSdk::RpcClient OnchainBaseSdk::RpcCodec
        OnchainBaseSdk::Transport)
    target_compile_options(onchain_siwe_account_rpc PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_base_denim STATIC)
    add_library(OnchainBaseSdk::BaseDenim ALIAS onchain_base_denim)
    target_compile_features(onchain_base_denim PUBLIC cxx_std_26)
    set_target_properties(onchain_base_denim PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME BaseDenim)
    target_sources(onchain_base_denim
        PUBLIC FILE_SET CXX_MODULES FILES src/base/denim.cppm
        PRIVATE src/base/denim.cpp)
    target_link_libraries(onchain_base_denim PUBLIC OnchainBaseSdk::Core
        OnchainBaseSdk::Events OnchainBaseSdk::EventsRpc OnchainBaseSdk::RpcCodec)
    target_compile_options(onchain_base_denim PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_base_finality_rpc STATIC)
    add_library(OnchainBaseSdk::BaseFinalityRpc ALIAS onchain_base_finality_rpc)
    target_compile_features(onchain_base_finality_rpc PUBLIC cxx_std_26)
    set_target_properties(onchain_base_finality_rpc PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME BaseFinalityRpc)
    target_sources(onchain_base_finality_rpc
        PUBLIC FILE_SET CXX_MODULES FILES src/base/finality_rpc.cppm
        PRIVATE src/base/finality_rpc.cpp)
    target_link_libraries(onchain_base_finality_rpc PUBLIC OnchainBaseSdk::BaseFinality
        OnchainBaseSdk::EventsRpc OnchainBaseSdk::Events OnchainBaseSdk::Core
        OnchainBaseSdk::RpcCodec OnchainBaseSdk::RpcClient OnchainBaseSdk::Transport)
    target_compile_options(onchain_base_finality_rpc PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_basenames_resolver_rpc STATIC)
    add_library(OnchainBaseSdk::BasenamesResolverRpc ALIAS onchain_basenames_resolver_rpc)
    target_compile_features(onchain_basenames_resolver_rpc PUBLIC cxx_std_26)
    set_target_properties(onchain_basenames_resolver_rpc PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME BasenamesResolverRpc)
    target_sources(onchain_basenames_resolver_rpc
        PUBLIC FILE_SET CXX_MODULES FILES src/identity/basenames_resolver_rpc.cppm
        PRIVATE src/identity/basenames_resolver_rpc.cpp)
    target_link_libraries(onchain_basenames_resolver_rpc PUBLIC OnchainBaseSdk::BasenamesResolver
        OnchainBaseSdk::Core OnchainBaseSdk::Crypto OnchainBaseSdk::Contract OnchainBaseSdk::RpcCodec
        OnchainBaseSdk::RpcClient OnchainBaseSdk::Transport OnchainBaseSdk::Basenames)
    target_compile_options(onchain_basenames_resolver_rpc PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_base_oracle_rpc STATIC)
    add_library(OnchainBaseSdk::BaseOracleRpc ALIAS onchain_base_oracle_rpc)
    target_compile_features(onchain_base_oracle_rpc PUBLIC cxx_std_26)
    set_target_properties(onchain_base_oracle_rpc PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME BaseOracleRpc)
    target_sources(onchain_base_oracle_rpc
        PUBLIC FILE_SET CXX_MODULES FILES src/base/oracle_rpc.cppm
        PRIVATE src/base/oracle_rpc.cpp)
    target_link_libraries(onchain_base_oracle_rpc PUBLIC OnchainBaseSdk::BaseOracle
        OnchainBaseSdk::Core OnchainBaseSdk::Contract OnchainBaseSdk::RpcCodec
        OnchainBaseSdk::RpcClient OnchainBaseSdk::Transport)
    target_compile_options(onchain_base_oracle_rpc PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_events_rpc STATIC)
    add_library(OnchainBaseSdk::EventsRpc ALIAS onchain_events_rpc)
    target_compile_features(onchain_events_rpc PUBLIC cxx_std_26)
    set_target_properties(onchain_events_rpc PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME EventsRpc)
    target_sources(onchain_events_rpc
        PUBLIC FILE_SET CXX_MODULES FILES src/evm/events_rpc.cppm
        PRIVATE src/evm/events_rpc.cpp)
    target_link_libraries(onchain_events_rpc PUBLIC OnchainBaseSdk::Events
        OnchainBaseSdk::Core OnchainBaseSdk::RpcCodec OnchainBaseSdk::RpcClient OnchainBaseSdk::Transport)
    target_compile_options(onchain_events_rpc PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_transaction_rpc STATIC)
    add_library(OnchainBaseSdk::TransactionRpc ALIAS onchain_transaction_rpc)
    target_compile_features(onchain_transaction_rpc PUBLIC cxx_std_26)
    set_target_properties(onchain_transaction_rpc PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME TransactionRpc)
    target_sources(onchain_transaction_rpc
        PUBLIC FILE_SET CXX_MODULES FILES src/evm/transaction_rpc.cppm
        PRIVATE src/evm/transaction_rpc.cpp)
    target_link_libraries(onchain_transaction_rpc PUBLIC OnchainBaseSdk::TransactionSigning
        OnchainBaseSdk::Core OnchainBaseSdk::RpcClient OnchainBaseSdk::RpcCodec
        OnchainBaseSdk::Transport PRIVATE OnchainBaseSdk::Transaction OnchainBaseSdk::Rlp)
    target_compile_options(onchain_transaction_rpc PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_library(onchain_base_execution_review_rpc STATIC)
    add_library(OnchainBaseSdk::BaseExecutionReviewRpc ALIAS onchain_base_execution_review_rpc)
    target_compile_features(onchain_base_execution_review_rpc PUBLIC cxx_std_26)
    set_target_properties(onchain_base_execution_review_rpc PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME BaseExecutionReviewRpc)
    target_sources(onchain_base_execution_review_rpc
        PUBLIC FILE_SET CXX_MODULES FILES src/base/execution_review_rpc.cppm
        PRIVATE src/base/execution_review_rpc.cpp)
    target_link_libraries(onchain_base_execution_review_rpc PUBLIC OnchainBaseSdk::BaseExecutionReview
        OnchainBaseSdk::BaseOracle OnchainBaseSdk::BaseOracleRpc OnchainBaseSdk::TransactionRpc
        OnchainBaseSdk::TransactionSigning OnchainBaseSdk::Core OnchainBaseSdk::RpcClient
        OnchainBaseSdk::RpcCodec OnchainBaseSdk::Transport)
    target_compile_options(onchain_base_execution_review_rpc PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

option(ONCHAIN_ENABLE_EXPERIMENTAL_HTTPS "Build experimental polled HTTPS adapter" OFF)
option(ONCHAIN_ENABLE_EXPERIMENTAL_WSS "Build experimental one-shot WSS adapter" OFF)
set(ONCHAIN_HTTPS_BOOST_PREFIX "" CACHE PATH "Explicit installed Boost 1.83.0 prefix")
set(ONCHAIN_HTTPS_OPENSSL_PREFIX "" CACHE PATH "Explicit installed OpenSSL >= 3.5 prefix")
if(ONCHAIN_ENABLE_EXPERIMENTAL_HTTPS OR ONCHAIN_ENABLE_EXPERIMENTAL_WSS)
    if(NOT IS_DIRECTORY "${ONCHAIN_HTTPS_BOOST_PREFIX}" OR
       NOT IS_DIRECTORY "${ONCHAIN_HTTPS_OPENSSL_PREFIX}")
        message(FATAL_ERROR "Experimental HTTPS/WSS requires explicit Boost and OpenSSL prefixes.")
    endif()
    find_package(Boost 1.83.0 EXACT CONFIG REQUIRED
        PATHS "${ONCHAIN_HTTPS_BOOST_PREFIX}" NO_DEFAULT_PATH)
    file(REAL_PATH "${ONCHAIN_HTTPS_BOOST_PREFIX}" httpsBoostPrefix)
    foreach(configDirectory IN ITEMS Boost_DIR boost_headers_DIR)
        file(REAL_PATH "${${configDirectory}}" httpsBoostConfig)
        cmake_path(IS_PREFIX httpsBoostPrefix "${httpsBoostConfig}" NORMALIZE httpsBoostWithin)
        if(NOT httpsBoostWithin)
            message(FATAL_ERROR "HTTPS Boost config is outside the explicit prefix.")
        endif()
    endforeach()
    set(OPENSSL_ROOT_DIR "${ONCHAIN_HTTPS_OPENSSL_PREFIX}")
    find_package(OpenSSL 3.5 REQUIRED MODULE COMPONENTS SSL Crypto)
    include(cmake/OnchainOpenSSLSelection.cmake)
    _onchain_validate_openssl_selection("${ONCHAIN_HTTPS_OPENSSL_PREFIX}" httpsSslValid)
    if(NOT httpsSslValid)
        message(FATAL_ERROR "HTTPS/WSS OpenSSL imported targets do not match the explicit provider selection.")
    endif()
    find_package(Threads REQUIRED)
endif()
if(ONCHAIN_ENABLE_EXPERIMENTAL_HTTPS)
    add_library(onchain_https STATIC)
    add_library(OnchainBaseSdk::Https ALIAS onchain_https)
    target_compile_features(onchain_https PUBLIC cxx_std_26)
    set_target_properties(onchain_https PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME Https)
    target_sources(onchain_https
        PUBLIC FILE_SET CXX_MODULES FILES src/transport/https.cppm
        PRIVATE src/transport/https.cpp)
    target_link_libraries(onchain_https PUBLIC OnchainBaseSdk::Transport OnchainBaseSdk::Http
        PRIVATE Boost::headers OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
    target_compile_options(onchain_https PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

if(ONCHAIN_ENABLE_EXPERIMENTAL_HTTPS AND ONCHAIN_ENABLE_EXPERIMENTAL_RPC)
    add_library(onchain_read_https STATIC)
    add_library(OnchainBaseSdk::ReadHttps ALIAS onchain_read_https)
    target_compile_features(onchain_read_https PUBLIC cxx_std_26)
    set_target_properties(onchain_read_https PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME ReadHttps)
    target_sources(onchain_read_https
        PUBLIC FILE_SET CXX_MODULES FILES src/base/read_https.cppm
        PRIVATE src/base/read_https.cpp)
    target_link_libraries(onchain_read_https PUBLIC OnchainBaseSdk::ReadHttp OnchainBaseSdk::Https)
    target_compile_options(onchain_read_https PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

if(ONCHAIN_ENABLE_EXPERIMENTAL_WSS)
    add_library(onchain_wss STATIC)
    add_library(OnchainBaseSdk::Wss ALIAS onchain_wss)
    target_compile_features(onchain_wss PUBLIC cxx_std_26)
    set_target_properties(onchain_wss PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON
        EXPORT_NAME Wss)
    target_sources(onchain_wss
        PUBLIC FILE_SET CXX_MODULES FILES src/transport/websocket.cppm
        PRIVATE src/transport/websocket.cpp)
    target_link_libraries(onchain_wss PUBLIC OnchainBaseSdk::Transport
        PRIVATE Boost::headers OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
    target_compile_options(onchain_wss PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set_target_properties(onchain_core PROPERTIES EXPORT_NAME Core)
set(packageDirectory "${CMAKE_INSTALL_LIBDIR}/cmake/OnchainBaseSdk")
install(TARGETS onchain_core onchain_base64 onchain_rlp onchain_abi onchain_abi_aggregate onchain_crypto onchain_transport onchain_http onchain_transaction onchain_transaction_signing onchain_events onchain_contract onchain_user_operation onchain_simple_account onchain_defi onchain_erc20 onchain_erc721 onchain_erc1155 onchain_base_fees onchain_base_execution_review onchain_base_bridge onchain_base_oracle onchain_base_finality onchain_base_attribution onchain_base_attribution_transaction onchain_basenames onchain_basenames_ensip15 onchain_basenames_resolver onchain_siwe onchain_siwe_verification onchain_siwe_challenge onchain_siwe_account onchain_x402 onchain_x402_authorization onchain_x402_digest onchain_x402_approval onchain_x402_verification EXPORT OnchainBaseSdkTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    FILE_SET CXX_MODULES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/onchain-base-sdk"
)
install(FILES src/identity/ensip15-reference-license.txt
    DESTINATION "${CMAKE_INSTALL_DATADIR}/OnchainBaseSdk/licenses")
install(EXPORT OnchainBaseSdkTargets
    NAMESPACE OnchainBaseSdk::
    DESTINATION "${packageDirectory}"
    CXX_MODULES_DIRECTORY modules
)
if(ONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1)
    install(TARGETS onchain_secp256k1 EXPORT OnchainBaseSdkSecpTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        FILE_SET CXX_MODULES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/onchain-base-sdk"
    )
    install(EXPORT OnchainBaseSdkSecpTargets
        NAMESPACE OnchainBaseSdk::
        DESTINATION "${packageDirectory}"
        CXX_MODULES_DIRECTORY secp-modules
    )
endif()
if(ONCHAIN_ENABLE_EXPERIMENTAL_KECCAK)
    install(TARGETS onchain_keccak EXPORT OnchainBaseSdkKeccakTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        FILE_SET CXX_MODULES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/onchain-base-sdk"
    )
    install(EXPORT OnchainBaseSdkKeccakTargets
        NAMESPACE OnchainBaseSdk::
        DESTINATION "${packageDirectory}"
        CXX_MODULES_DIRECTORY keccak-modules
    )
endif()
if(ONCHAIN_ENABLE_EXPERIMENTAL_RPC)
    install(TARGETS onchain_json onchain_stocks onchain_earn onchain_read_http onchain_verify onchain_x402_json onchain_x402_payload onchain_x402_settlement onchain_x402_http onchain_rpc_codec onchain_rpc_client onchain_transaction_rpc onchain_events_rpc onchain_basenames_resolver_rpc onchain_base_oracle_rpc onchain_base_execution_review_rpc onchain_base_denim onchain_base_finality_rpc onchain_base_receipt_rpc onchain_bundler onchain_siwe_account_rpc onchain_verify_rpc onchain_earn_rpc onchain_stocks_rpc EXPORT OnchainBaseSdkRpcTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        FILE_SET CXX_MODULES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/onchain-base-sdk")
    install(EXPORT OnchainBaseSdkRpcTargets
        NAMESPACE OnchainBaseSdk::
        DESTINATION "${packageDirectory}"
        CXX_MODULES_DIRECTORY rpc-modules)
endif()
if(ONCHAIN_ENABLE_EXPERIMENTAL_HTTPS)
    install(TARGETS onchain_https EXPORT OnchainBaseSdkHttpsTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        FILE_SET CXX_MODULES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/onchain-base-sdk")
    install(EXPORT OnchainBaseSdkHttpsTargets
        NAMESPACE OnchainBaseSdk::
        DESTINATION "${packageDirectory}"
        CXX_MODULES_DIRECTORY https-modules)
endif()
if(ONCHAIN_ENABLE_EXPERIMENTAL_HTTPS AND ONCHAIN_ENABLE_EXPERIMENTAL_RPC)
    install(TARGETS onchain_read_https EXPORT OnchainBaseSdkReadHttpsTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        FILE_SET CXX_MODULES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/onchain-base-sdk")
    install(EXPORT OnchainBaseSdkReadHttpsTargets
        NAMESPACE OnchainBaseSdk::
        DESTINATION "${packageDirectory}"
        CXX_MODULES_DIRECTORY read-https-modules)
endif()
if(ONCHAIN_ENABLE_EXPERIMENTAL_WSS)
    install(TARGETS onchain_wss EXPORT OnchainBaseSdkWssTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        FILE_SET CXX_MODULES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/onchain-base-sdk")
    install(EXPORT OnchainBaseSdkWssTargets
        NAMESPACE OnchainBaseSdk::
        DESTINATION "${packageDirectory}"
        CXX_MODULES_DIRECTORY wss-modules)
endif()
if(ONCHAIN_ENABLE_JOURNAL)
    install(TARGETS onchain_journal EXPORT OnchainBaseSdkJournalTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        FILE_SET CXX_MODULES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/onchain-base-sdk")
    install(EXPORT OnchainBaseSdkJournalTargets NAMESPACE OnchainBaseSdk::
        DESTINATION "${packageDirectory}" CXX_MODULES_DIRECTORY journal-modules)
endif()
configure_package_config_file(
    cmake/OnchainBaseSdkConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/OnchainBaseSdkConfig.cmake"
    INSTALL_DESTINATION "${packageDirectory}"
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/OnchainBaseSdkConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY ExactVersion
)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/OnchainBaseSdkConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/OnchainBaseSdkConfigVersion.cmake"
    cmake/OnchainOpenSSLSelection.cmake
    DESTINATION "${packageDirectory}"
)
install(PROGRAMS tools/abi_codegen.py
    DESTINATION "${CMAKE_INSTALL_DATADIR}/OnchainBaseSdk/tools"
)

option(ONCHAIN_ENABLE_SANITIZERS "Enable address and undefined behavior diagnostics" OFF)
if(ONCHAIN_ENABLE_SANITIZERS)
    target_compile_options(onchain_core PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_core INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_base64 PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_base64 INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_rlp PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_rlp INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_abi PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_abi INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_abi_aggregate PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_abi_aggregate INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_crypto PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_crypto INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_transaction PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_transaction INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_base_bridge PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_base_bridge INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_base_oracle PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_base_oracle INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_x402_verification PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_x402_verification INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_x402_approval PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_x402_approval INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_x402_digest PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_x402_digest INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_x402_authorization PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_x402_authorization INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_siwe_account PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_siwe_account INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_siwe_challenge PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_siwe_challenge INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_siwe_verification PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_siwe_verification INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_basenames_resolver PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_basenames_resolver INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_basenames PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_basenames INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_basenames_ensip15 PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_basenames_ensip15 INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_siwe PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_siwe INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_x402 PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_x402 INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_base_attribution_transaction PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_base_attribution_transaction INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_base_attribution PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_base_attribution INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_base_finality PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_base_finality INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_base_fees PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_base_fees INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_base_execution_review PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_base_execution_review INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_contract PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_contract INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_user_operation PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_user_operation INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_defi PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_defi INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_simple_account PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_simple_account INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_erc20 PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_erc20 INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_erc721 PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_erc721 INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_erc1155 PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_erc1155 INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_events PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_events INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_transaction_signing PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_transaction_signing INTERFACE -fsanitize=address,undefined)
    if(ONCHAIN_ENABLE_JOURNAL)
        target_compile_options(onchain_journal PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_journal INTERFACE -fsanitize=address,undefined)
    endif()
    target_compile_options(onchain_http PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_http INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_transport PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_transport INTERFACE -fsanitize=address,undefined)
    if(ONCHAIN_ENABLE_EXPERIMENTAL_WSS)
        target_compile_options(onchain_wss PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_wss INTERFACE -fsanitize=address,undefined)
    endif()
    if(ONCHAIN_ENABLE_EXPERIMENTAL_HTTPS)
        target_compile_options(onchain_https PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_https INTERFACE -fsanitize=address,undefined)
    endif()
    if(ONCHAIN_ENABLE_EXPERIMENTAL_RPC)
        target_compile_options(onchain_x402_http PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_x402_http INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_x402_settlement PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_x402_settlement INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_x402_payload PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_x402_payload INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_stocks PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_stocks INTERFACE -fsanitize=address,undefined)
        if(ONCHAIN_ENABLE_EXPERIMENTAL_HTTPS)
            target_compile_options(onchain_read_https PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(onchain_read_https INTERFACE -fsanitize=address,undefined)
        endif()
        target_compile_options(onchain_read_http PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_read_http INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_earn PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_earn INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_verify PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_verify INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_x402_json PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_x402_json INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_json PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_json INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_rpc_codec PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_rpc_codec INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_rpc_client PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_rpc_client INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_transaction_rpc PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_transaction_rpc INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_bundler PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_bundler INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_base_receipt_rpc PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_base_receipt_rpc INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_stocks_rpc PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_stocks_rpc INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_earn_rpc PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_earn_rpc INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_verify_rpc PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_verify_rpc INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_siwe_account_rpc PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_siwe_account_rpc INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_base_denim PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_base_denim INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_base_finality_rpc PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_base_finality_rpc INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_basenames_resolver_rpc PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_basenames_resolver_rpc INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_base_oracle_rpc PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_base_oracle_rpc INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_base_execution_review_rpc PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_base_execution_review_rpc INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_events_rpc PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_events_rpc INTERFACE -fsanitize=address,undefined)
    endif()
    if(ONCHAIN_ENABLE_EXPERIMENTAL_KECCAK)
        target_compile_options(onchain_keccak PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_keccak INTERFACE -fsanitize=address,undefined)
    endif()
    if(ONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1)
        target_compile_options(onchain_secp256k1 PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(onchain_secp256k1 INTERFACE -fsanitize=address,undefined)
    endif()
endif()

if(BUILD_TESTING)
    find_package(Python3 3.10 COMPONENTS Interpreter REQUIRED)
    set(ONCHAIN_ABI_CODEGEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated/abi-codegen")
    set(ONCHAIN_ABI_CODEGEN_INTERFACE "${ONCHAIN_ABI_CODEGEN_DIR}/sample.cppm")
    set(ONCHAIN_ABI_CODEGEN_IMPLEMENTATION "${ONCHAIN_ABI_CODEGEN_DIR}/sample.cpp")
    add_custom_command(
        OUTPUT "${ONCHAIN_ABI_CODEGEN_INTERFACE}" "${ONCHAIN_ABI_CODEGEN_IMPLEMENTATION}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${ONCHAIN_ABI_CODEGEN_DIR}"
        COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/abi_codegen.py"
            --input "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/generated_sample_abi.json"
            --module-name onchain.generated.sample
            --output-dir "${ONCHAIN_ABI_CODEGEN_DIR}"
            --stem sample
        DEPENDS
            tools/abi_codegen.py
            tests/fixtures/generated_sample_abi.json
        VERBATIM)

    add_library(onchain_codegen_sample STATIC)
    target_compile_features(onchain_codegen_sample PUBLIC cxx_std_26)
    set_target_properties(onchain_codegen_sample PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON)
    target_sources(onchain_codegen_sample
        PUBLIC FILE_SET CXX_MODULES BASE_DIRS "${ONCHAIN_ABI_CODEGEN_DIR}"
        FILES "${ONCHAIN_ABI_CODEGEN_INTERFACE}"
        PRIVATE "${ONCHAIN_ABI_CODEGEN_IMPLEMENTATION}")
    target_link_libraries(onchain_codegen_sample PUBLIC
        OnchainBaseSdk::Contract OnchainBaseSdk::Core OnchainBaseSdk::Abi
        OnchainBaseSdk::AbiAggregate)
    target_compile_options(onchain_codegen_sample PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

    add_executable(onchain_codegen_tests tests/abi_codegen_tests.cpp)
    target_link_libraries(onchain_codegen_tests PRIVATE onchain_codegen_sample)
    set_target_properties(onchain_codegen_tests PROPERTIES
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_codegen_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_codegen_sample PRIVATE -fsanitize=address,undefined
            -fno-omit-frame-pointer)
        target_link_options(onchain_codegen_sample INTERFACE -fsanitize=address,undefined)
        target_compile_options(onchain_codegen_tests PRIVATE -fsanitize=address,undefined
            -fno-omit-frame-pointer)
    endif()
    add_test(NAME abi.codegen.generated COMMAND onchain_codegen_tests)
    add_test(NAME abi.codegen.parser
        COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_abi_codegen.py")

    add_executable(onchain_base_bridge_tests tests/base_bridge_tests.cpp)
    target_link_libraries(onchain_base_bridge_tests PRIVATE OnchainBaseSdk::BaseBridge)
    set_target_properties(onchain_base_bridge_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_base_bridge_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_base_bridge_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS transfers rejection withdrawal portal)
        add_test(NAME base.bridge.${case} COMMAND onchain_base_bridge_tests ${case})
    endforeach()

    add_executable(onchain_base_oracle_tests tests/base_oracle_tests.cpp)
    target_link_libraries(onchain_base_oracle_tests PRIVATE OnchainBaseSdk::BaseOracle)
    set_target_properties(onchain_base_oracle_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_base_oracle_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_base_oracle_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS calls limits results)
        add_test(NAME base.oracle.${case} COMMAND onchain_base_oracle_tests ${case})
    endforeach()

    add_executable(onchain_x402_approval_tests tests/approval_tests.cpp)
    target_link_libraries(onchain_x402_approval_tests PRIVATE OnchainBaseSdk::X402Verification)
    set_target_properties(onchain_x402_approval_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_x402_approval_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_x402_approval_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS lifecycle observations current verification)
        add_test(NAME payment.x402.approval.${case} COMMAND onchain_x402_approval_tests ${case})
    endforeach()
    add_executable(onchain_x402_digest_tests tests/authorization_digest_tests.cpp)
    target_link_libraries(onchain_x402_digest_tests PRIVATE OnchainBaseSdk::X402Digest)
    set_target_properties(onchain_x402_digest_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_x402_digest_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_x402_digest_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS encoding failures)
        add_test(NAME payment.x402.digest.${case} COMMAND onchain_x402_digest_tests ${case})
    endforeach()
    add_executable(onchain_x402_authorization_tests tests/authorization_tests.cpp)
    target_link_libraries(onchain_x402_authorization_tests PRIVATE OnchainBaseSdk::X402Authorization)
    set_target_properties(onchain_x402_authorization_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_x402_authorization_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_x402_authorization_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS ownership invalid window)
        add_test(NAME payment.x402.authorization.${case} COMMAND onchain_x402_authorization_tests ${case})
    endforeach()

    find_package(Threads REQUIRED)
    add_executable(onchain_siwe_challenge_tests tests/siwe_challenge_tests.cpp)
    target_link_libraries(onchain_siwe_challenge_tests PRIVATE OnchainBaseSdk::SiweChallenge Threads::Threads)
    set_target_properties(onchain_siwe_challenge_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_siwe_challenge_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_siwe_challenge_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS policy binding concurrent failures)
        add_test(NAME identity.siwe.challenge.${case} COMMAND onchain_siwe_challenge_tests ${case})
        set_tests_properties(identity.siwe.challenge.${case} PROPERTIES TIMEOUT 15)
    endforeach()

    add_executable(onchain_siwe_account_tests tests/siwe_account_tests.cpp)
    target_link_libraries(onchain_siwe_account_tests PRIVATE OnchainBaseSdk::SiweAccount OnchainBaseSdk::SiweChallenge)
    set_target_properties(onchain_siwe_account_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_siwe_account_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_siwe_account_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS current identity time code checked-consumption extended-consumption session-establishment session-lifecycle)
        add_test(NAME identity.siwe.account.${case} COMMAND onchain_siwe_account_tests ${case})
    endforeach()

    add_executable(onchain_siwe_verification_tests tests/siwe_verification_tests.cpp)
    target_link_libraries(onchain_siwe_verification_tests PRIVATE OnchainBaseSdk::SiweVerification)
    set_target_properties(onchain_siwe_verification_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_siwe_verification_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_siwe_verification_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS bytes policy checksum providers extended-bytes)
        add_test(NAME identity.siwe.verification.${case} COMMAND onchain_siwe_verification_tests ${case})
    endforeach()

    add_executable(onchain_basenames_resolver_tests tests/basenames_resolver_tests.cpp)
    target_link_libraries(onchain_basenames_resolver_tests PRIVATE OnchainBaseSdk::BasenamesResolver)
    set_target_properties(onchain_basenames_resolver_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_basenames_resolver_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_basenames_resolver_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS calls invalid addresses names registrar)
        add_test(NAME identity.basenames.resolver.${case} COMMAND onchain_basenames_resolver_tests ${case})
    endforeach()

    add_executable(onchain_basenames_tests tests/basenames_tests.cpp)
    target_link_libraries(onchain_basenames_tests PRIVATE OnchainBaseSdk::Basenames)
    set_target_properties(onchain_basenames_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_basenames_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_basenames_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS order invalid limits provider normalization extended-ascii utf8-provider)
        add_test(NAME identity.basenames.${case} COMMAND onchain_basenames_tests ${case})
    endforeach()

    add_executable(onchain_basenames_ensip15_tests tests/consumer/basenames-ensip15/boundary.cpp)
    target_link_libraries(onchain_basenames_ensip15_tests PRIVATE OnchainBaseSdk::BasenamesEnsip15)
    set_target_properties(onchain_basenames_ensip15_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_basenames_ensip15_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_basenames_ensip15_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    add_test(NAME identity.basenames.ensip15.boundary COMMAND onchain_basenames_ensip15_tests)

    option(ONCHAIN_ENABLE_ENSIP15_CORPUS_TESTS "Run offline pinned native ENS and Unicode corpora" OFF)
    if(ONCHAIN_ENABLE_ENSIP15_CORPUS_TESTS)
        set(ONCHAIN_ENS_CORPUS "" CACHE FILEPATH "Pinned ENSIP-15 corpus")
        set(ONCHAIN_ENS_NF_CORPUS "" CACHE FILEPATH "Pinned NFC/NFD corpus")
        foreach(input IN ITEMS ONCHAIN_ENS_CORPUS ONCHAIN_ENS_NF_CORPUS)
            if(NOT IS_ABSOLUTE "${${input}}" OR NOT EXISTS "${${input}}" OR IS_DIRECTORY "${${input}}")
                message(FATAL_ERROR "Absolute pinned corpus path required: ${input}")
            endif()
        endforeach()
        set(ensip15FixtureDir "${CMAKE_CURRENT_SOURCE_DIR}/tests/consumer/basenames-ensip15")
        add_executable(onchain_basenames_ensip15_corpus_cli "${ensip15FixtureDir}/corpus_cli.cpp")
        target_link_libraries(onchain_basenames_ensip15_corpus_cli PRIVATE OnchainBaseSdk::BasenamesEnsip15)
        set_target_properties(onchain_basenames_ensip15_corpus_cli PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_basenames_ensip15_corpus_cli PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_basenames_ensip15_corpus_cli PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(profile IN ITEMS raw bounded canonical)
            set(corpus "${ONCHAIN_ENS_CORPUS}")
            set(mode)
            if(profile STREQUAL "raw")
                set(mode --raw)
            elseif(profile STREQUAL "canonical")
                set(corpus "${ONCHAIN_ENS_NF_CORPUS}")
                set(mode --canonical)
            endif()
            add_test(NAME identity.basenames.ensip15.${profile}-corpus
                COMMAND ${Python3_EXECUTABLE} "${ensip15FixtureDir}/corpus.py"
                        "${corpus}" $<TARGET_FILE:onchain_basenames_ensip15_corpus_cli> ${mode})
            set_tests_properties(identity.basenames.ensip15.${profile}-corpus PROPERTIES TIMEOUT 180)
        endforeach()
    endif()

    add_executable(onchain_siwe_tests tests/siwe_tests.cpp)
    target_link_libraries(onchain_siwe_tests PRIVATE OnchainBaseSdk::Siwe)
    set_target_properties(onchain_siwe_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_siwe_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_siwe_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS profile identity time malformed extended)
        add_test(NAME identity.siwe.${case} COMMAND onchain_siwe_tests ${case})
    endforeach()

    add_executable(onchain_x402_tests tests/x402_tests.cpp)
    target_link_libraries(onchain_x402_tests PRIVATE OnchainBaseSdk::X402)
    set_target_properties(onchain_x402_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_x402_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_x402_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS profile invalid limits ownership)
        add_test(NAME payment.x402.${case} COMMAND onchain_x402_tests ${case})
    endforeach()

    add_executable(onchain_base_attribution_transaction_tests tests/base_attribution_transaction_tests.cpp)
    target_link_libraries(onchain_base_attribution_transaction_tests PRIVATE OnchainBaseSdk::BaseAttributionTransaction)
    set_target_properties(onchain_base_attribution_transaction_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_base_attribution_transaction_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_base_attribution_transaction_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS vectors invalid ownership)
        add_test(NAME base.attribution.transaction.${case} COMMAND onchain_base_attribution_transaction_tests ${case})
    endforeach()

    add_executable(onchain_base_attribution_tests tests/base_attribution_tests.cpp)
    target_link_libraries(onchain_base_attribution_tests PRIVATE OnchainBaseSdk::BaseAttribution)
    set_target_properties(onchain_base_attribution_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_base_attribution_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_base_attribution_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS vectors boundaries invalid structured structured_invalid structured_limits reference_vectors)
        add_test(NAME base.attribution.${case} COMMAND onchain_base_attribution_tests ${case})
    endforeach()

    add_executable(onchain_base_finality_tests tests/base_finality_tests.cpp)
    target_link_libraries(onchain_base_finality_tests PRIVATE OnchainBaseSdk::BaseFinality)
    set_target_properties(onchain_base_finality_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_base_finality_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_base_finality_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS classification invalid)
        add_test(NAME base.finality.${case} COMMAND onchain_base_finality_tests ${case})
    endforeach()

    add_executable(onchain_base_fees_tests tests/base_fees_tests.cpp)
    target_link_libraries(onchain_base_fees_tests PRIVATE OnchainBaseSdk::BaseFees)
    set_target_properties(onchain_base_fees_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_base_fees_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_base_fees_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS composition boundaries operator)
        add_test(NAME base.fees.${case} COMMAND onchain_base_fees_tests ${case})
    endforeach()

    add_executable(onchain_user_operation_tests tests/user_operation_tests.cpp)
    target_link_libraries(onchain_user_operation_tests PRIVATE OnchainBaseSdk::UserOperation)
    set_target_properties(onchain_user_operation_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_user_operation_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_user_operation_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS packing hash rejection)
        add_test(NAME account.operation.${case} COMMAND onchain_user_operation_tests ${case})
    endforeach()

    add_executable(onchain_base_execution_review_tests tests/base_execution_review_tests.cpp)
    target_link_libraries(onchain_base_execution_review_tests PRIVATE OnchainBaseSdk::BaseExecutionReview OnchainBaseSdk::Defi)
    set_target_properties(onchain_base_execution_review_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_base_execution_review_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_base_execution_review_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    add_test(NAME base.execution_review COMMAND onchain_base_execution_review_tests)

    add_executable(onchain_defi_tests tests/defi_tests.cpp)
    target_link_libraries(onchain_defi_tests PRIVATE OnchainBaseSdk::Defi)
    set_target_properties(onchain_defi_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_defi_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_defi_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS exchange liquidity lending rejection v3 v4 v4-paths router02 v4-native permit2 v4-hooks permit2-batch signature-transfer signature-transfer-batch signature-transfer-witness signature-transfer-batch-witness v4-hook-paths v4-hook-liquidity)
        add_test(NAME defi.${case} COMMAND onchain_defi_tests ${case})
    endforeach()

    add_executable(onchain_simple_account_tests tests/simple_account_tests.cpp)
    target_link_libraries(onchain_simple_account_tests PRIVATE OnchainBaseSdk::SimpleAccount)
    set_target_properties(onchain_simple_account_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_simple_account_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_simple_account_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS vectors limits)
        add_test(NAME account.simple.${case} COMMAND onchain_simple_account_tests ${case})
    endforeach()

    add_executable(onchain_erc20_tests tests/erc20_tests.cpp)
    target_link_libraries(onchain_erc20_tests PRIVATE OnchainBaseSdk::Erc20)
    set_target_properties(onchain_erc20_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_erc20_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_erc20_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS calls results limits)
        add_test(NAME erc20.${case} COMMAND onchain_erc20_tests ${case})
    endforeach()
    add_executable(onchain_erc721_tests tests/erc721_tests.cpp)
    target_link_libraries(onchain_erc721_tests PRIVATE OnchainBaseSdk::Erc721)
    set_target_properties(onchain_erc721_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_erc721_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_erc721_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS calls results limits)
        add_test(NAME erc721.${case} COMMAND onchain_erc721_tests ${case})
    endforeach()
    add_executable(onchain_erc1155_tests tests/erc1155_tests.cpp)
    target_link_libraries(onchain_erc1155_tests PRIVATE OnchainBaseSdk::Erc1155)
    set_target_properties(onchain_erc1155_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_erc1155_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_erc1155_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS calls results limits)
        add_test(NAME erc1155.${case} COMMAND onchain_erc1155_tests ${case})
    endforeach()
    add_executable(onchain_events_tests tests/events_tests.cpp)
    target_link_libraries(onchain_events_tests PRIVATE OnchainBaseSdk::Events)
    set_target_properties(onchain_events_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_events_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_events_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS continuity history replay replay_limits recovery checkpoint atomic_replay checkpoint_encoding)
        add_test(NAME events.${case} COMMAND onchain_events_tests ${case})
    endforeach()
    add_executable(onchain_transaction_signing_tests tests/signing_tests.cpp)
    target_link_libraries(onchain_transaction_signing_tests PRIVATE OnchainBaseSdk::TransactionSigning
        OnchainBaseSdk::Transaction OnchainBaseSdk::Crypto OnchainBaseSdk::Core)
    set_target_properties(onchain_transaction_signing_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_transaction_signing_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_transaction_signing_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    add_test(NAME transaction.signing_digest COMMAND onchain_transaction_signing_tests)
    if(ONCHAIN_ENABLE_JOURNAL)
        add_executable(onchain_journal_tests tests/journal_tests.cpp)
        target_link_libraries(onchain_journal_tests PRIVATE OnchainBaseSdk::Journal)
        set_target_properties(onchain_journal_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_journal_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_journal_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        add_test(NAME transaction.journal.native COMMAND onchain_journal_tests)
        set_tests_properties(transaction.journal.native PROPERTIES TIMEOUT 60)
    endif()
    add_executable(onchain_transaction_tests tests/transaction_tests.cpp)
    target_link_libraries(onchain_transaction_tests PRIVATE OnchainBaseSdk::Transaction OnchainBaseSdk::Core)
    set_target_properties(onchain_transaction_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_transaction_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_transaction_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS golden invalid ownership)
        add_test(NAME transaction.${case} COMMAND onchain_transaction_tests ${case})
    endforeach()
    add_executable(onchain_core_tests tests/core_tests.cpp)
    target_link_libraries(onchain_core_tests PRIVATE OnchainBaseSdk::Core)
    set_target_properties(onchain_core_tests PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_SCAN_FOR_MODULES ON
    )
    target_compile_options(onchain_core_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_core_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    add_executable(onchain_base64_tests tests/base64_tests.cpp)
    target_link_libraries(onchain_base64_tests PRIVATE OnchainBaseSdk::Base64)
    set_target_properties(onchain_base64_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_base64_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_base64_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS vectors malformed limits)
        add_test(NAME base64.${case} COMMAND onchain_base64_tests ${case})
    endforeach()
    add_executable(onchain_rlp_tests tests/rlp_tests.cpp)
    target_link_libraries(onchain_rlp_tests PRIVATE OnchainBaseSdk::Rlp)
    set_target_properties(onchain_rlp_tests PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_SCAN_FOR_MODULES ON
    )
    target_compile_options(onchain_rlp_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_rlp_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    add_executable(onchain_abi_tests tests/abi_tests.cpp)
    target_link_libraries(onchain_abi_tests PRIVATE OnchainBaseSdk::Abi OnchainBaseSdk::Core)
    set_target_properties(onchain_abi_tests PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_SCAN_FOR_MODULES ON
    )
    target_compile_options(onchain_abi_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_abi_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    add_executable(onchain_abi_aggregate_tests tests/abi_aggregate_tests.cpp)
    target_link_libraries(onchain_abi_aggregate_tests PRIVATE OnchainBaseSdk::AbiAggregate OnchainBaseSdk::Abi OnchainBaseSdk::Core)
    set_target_properties(onchain_abi_aggregate_tests PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_SCAN_FOR_MODULES ON
    )
    target_compile_options(onchain_abi_aggregate_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_abi_aggregate_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    add_executable(onchain_crypto_tests tests/crypto_tests.cpp)
    target_link_libraries(onchain_crypto_tests PRIVATE OnchainBaseSdk::Crypto OnchainBaseSdk::Core)
    set_target_properties(onchain_crypto_tests PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_SCAN_FOR_MODULES ON
    )
    target_compile_options(onchain_crypto_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_crypto_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    if(ONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1)
        add_executable(onchain_secp256k1_tests tests/secp256k1_tests.cpp)
        target_link_libraries(onchain_secp256k1_tests
            PRIVATE OnchainBaseSdk::Secp256k1Recovery OnchainBaseSdk::Crypto OnchainBaseSdk::Core
        )
        set_target_properties(onchain_secp256k1_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_secp256k1_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_secp256k1_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        add_test(NAME crypto.secp256k1 COMMAND onchain_secp256k1_tests)
    endif()
    if(ONCHAIN_ENABLE_EXPERIMENTAL_KECCAK)
        add_executable(onchain_basenames_keccak_tests tests/basenames_keccak_tests.cpp)
        target_link_libraries(onchain_basenames_keccak_tests PRIVATE OnchainBaseSdk::Basenames OnchainBaseSdk::BasenamesEnsip15 OnchainBaseSdk::Keccak)
        set_target_properties(onchain_basenames_keccak_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_basenames_keccak_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_basenames_keccak_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        add_test(NAME identity.basenames.keccak
            COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tests/basenames_keccak.py"
                $<TARGET_FILE:onchain_basenames_keccak_tests>)
        set_tests_properties(identity.basenames.keccak PROPERTIES TIMEOUT 30)

        add_executable(onchain_base_bridge_keccak_tests tests/base_bridge_keccak_tests.cpp)
        target_link_libraries(onchain_base_bridge_keccak_tests PRIVATE OnchainBaseSdk::BaseBridge OnchainBaseSdk::Keccak)
        set_target_properties(onchain_base_bridge_keccak_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_base_bridge_keccak_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_base_bridge_keccak_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        add_test(NAME base.bridge.keccak COMMAND onchain_base_bridge_keccak_tests)

        add_executable(onchain_user_operation_keccak_tests tests/user_operation_keccak_tests.cpp)
        target_link_libraries(onchain_user_operation_keccak_tests PRIVATE OnchainBaseSdk::UserOperation OnchainBaseSdk::Keccak)
        set_target_properties(onchain_user_operation_keccak_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_user_operation_keccak_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_user_operation_keccak_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        add_test(NAME account.operation.keccak COMMAND onchain_user_operation_keccak_tests)

        add_executable(onchain_keccak_tests tests/keccak_tests.cpp)
        target_link_libraries(onchain_keccak_tests
            PRIVATE OnchainBaseSdk::Keccak OnchainBaseSdk::Crypto OnchainBaseSdk::Core
            OnchainBaseSdk::TransactionSigning OnchainBaseSdk::Transaction
        )
        set_target_properties(onchain_keccak_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_keccak_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_keccak_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        add_test(NAME crypto.keccak COMMAND onchain_keccak_tests)
        add_executable(onchain_x402_digest_keccak_tests tests/authorization_digest_keccak_tests.cpp)
        target_link_libraries(onchain_x402_digest_keccak_tests PRIVATE OnchainBaseSdk::X402Approval OnchainBaseSdk::Keccak)
        set_target_properties(onchain_x402_digest_keccak_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_x402_digest_keccak_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_x402_digest_keccak_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        add_test(NAME payment.x402.digest.keccak COMMAND onchain_x402_digest_keccak_tests)
        add_test(NAME payment.x402.approval.keccak COMMAND onchain_x402_digest_keccak_tests approval)
    endif()
    if(ONCHAIN_ENABLE_EXPERIMENTAL_KECCAK AND ONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1)
        add_executable(onchain_defi_crypto_tests tests/defi_crypto_tests.cpp)
        target_link_libraries(onchain_defi_crypto_tests PRIVATE
            OnchainBaseSdk::Defi OnchainBaseSdk::Keccak OnchainBaseSdk::Secp256k1Recovery)
        set_target_properties(onchain_defi_crypto_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_defi_crypto_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_defi_crypto_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        add_test(NAME defi.crypto.permit2 COMMAND onchain_defi_crypto_tests)
        add_executable(onchain_siwe_verification_crypto_tests tests/siwe_verification_crypto_tests.cpp)
        target_link_libraries(onchain_siwe_verification_crypto_tests PRIVATE
            OnchainBaseSdk::SiweVerification OnchainBaseSdk::Keccak OnchainBaseSdk::Secp256k1Recovery)
        set_target_properties(onchain_siwe_verification_crypto_tests PROPERTIES
            CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_siwe_verification_crypto_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_siwe_verification_crypto_tests PRIVATE
                -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS valid mutation)
            add_test(NAME identity.siwe.verification.crypto.${case}
                COMMAND onchain_siwe_verification_crypto_tests ${case})
        endforeach()
        add_executable(onchain_x402_verification_crypto_tests tests/authorization_verification_crypto_tests.cpp)
        target_link_libraries(onchain_x402_verification_crypto_tests PRIVATE
            OnchainBaseSdk::X402Verification OnchainBaseSdk::Keccak OnchainBaseSdk::Secp256k1Recovery)
        set_target_properties(onchain_x402_verification_crypto_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_x402_verification_crypto_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_x402_verification_crypto_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS valid signature policy)
            add_test(NAME payment.x402.verification.crypto.${case} COMMAND onchain_x402_verification_crypto_tests ${case})
        endforeach()
    endif()
    if(ONCHAIN_ENABLE_EXPERIMENTAL_RPC)
        add_executable(onchain_x402_http_tests tests/x402_http_tests.cpp)
        target_link_libraries(onchain_x402_http_tests PRIVATE OnchainBaseSdk::X402Http)
        set_target_properties(onchain_x402_http_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_x402_http_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_x402_http_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS profile invalid limits bridge settlement settlement-invalid settlement-bridge)
            add_test(NAME payment.x402.http.${case} COMMAND onchain_x402_http_tests ${case})
        endforeach()
        if(ONCHAIN_ENABLE_EXPERIMENTAL_KECCAK AND ONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1)
            add_executable(onchain_x402_payload_crypto_tests tests/payload_crypto_tests.cpp)
            target_link_libraries(onchain_x402_payload_crypto_tests PRIVATE
                OnchainBaseSdk::X402Payload OnchainBaseSdk::Keccak OnchainBaseSdk::Secp256k1Recovery)
            set_target_properties(onchain_x402_payload_crypto_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
            target_compile_options(onchain_x402_payload_crypto_tests PRIVATE -Wall -Wextra -Wpedantic)
            if(ONCHAIN_ENABLE_SANITIZERS)
                target_compile_options(onchain_x402_payload_crypto_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            endif()
            foreach(case IN ITEMS matching current)
                add_test(NAME payment.x402.payload.crypto.${case} COMMAND onchain_x402_payload_crypto_tests ${case})
            endforeach()
        endif()
        add_executable(onchain_x402_settlement_tests tests/settlement_tests.cpp)
        target_link_libraries(onchain_x402_settlement_tests PRIVATE OnchainBaseSdk::X402Settlement OnchainBaseSdk::RpcCodec)
        set_target_properties(onchain_x402_settlement_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_x402_settlement_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_x402_settlement_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS states identity finality bounds decoder decoder-invalid decoder-bounds rpc-correlation)
            add_test(NAME payment.x402.settlement.${case} COMMAND onchain_x402_settlement_tests ${case})
        endforeach()
        add_executable(onchain_x402_payload_tests tests/payload_tests.cpp)
        target_link_libraries(onchain_x402_payload_tests PRIVATE OnchainBaseSdk::X402Payload)
        set_target_properties(onchain_x402_payload_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_x402_payload_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_x402_payload_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS matching current)
            add_test(NAME payment.x402.payload.${case} COMMAND onchain_x402_payload_tests ${case})
        endforeach()
        add_executable(onchain_stocks_tests tests/stocks_tests.cpp)
        target_link_libraries(onchain_stocks_tests PRIVATE OnchainBaseSdk::Stocks)
        set_target_properties(onchain_stocks_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_stocks_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_stocks_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS catalog numeric malformed limits protocol nav-feed supply metadata prospectuses actions action-details request-plan asset-references catalog-sequence action-sequence atomic-supply supply-read)
            add_test(NAME base.stocks.${case} COMMAND onchain_stocks_tests ${case})
        endforeach()

        add_executable(onchain_earn_tests tests/earn_tests.cpp)
        target_link_libraries(onchain_earn_tests PRIVATE OnchainBaseSdk::Earn)
        set_target_properties(onchain_earn_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_earn_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_earn_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS catalog malformed consistency limits details metrics positions earnings redemption incentives request-plan catalog-observation unsigned-batch service-errors position-observation vault-read claim-date-projection queue-read metrics-age)
            add_test(NAME base.earn.${case} COMMAND onchain_earn_tests ${case})
        endforeach()

        add_executable(onchain_read_http_tests tests/read_http_tests.cpp)
        target_link_libraries(onchain_read_http_tests PRIVATE OnchainBaseSdk::ReadHttp)
        set_target_properties(onchain_read_http_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_read_http_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_read_http_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS ownership failures media assets catalog detailed-errors positions sequences)
            add_test(NAME base.read-http.${case} COMMAND onchain_read_http_tests ${case})
        endforeach()

        add_executable(onchain_verify_tests tests/verify_tests.cpp)
        target_link_libraries(onchain_verify_tests PRIVATE OnchainBaseSdk::Verify)
        set_target_properties(onchain_verify_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_verify_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_verify_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS reports correlation malformed limits resources resource-policy documented-traits signature consumption backend token-consumption onchain-inspection checked-backend onchain-preparation onchain-registry)
            add_test(NAME identity.verify.${case} COMMAND onchain_verify_tests ${case})
        endforeach()

        add_executable(onchain_x402_json_tests tests/x402_json_tests.cpp)
        target_link_libraries(onchain_x402_json_tests PRIVATE OnchainBaseSdk::X402Json)
        set_target_properties(onchain_x402_json_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_x402_json_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_x402_json_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS profile malformed limits settlement settlement-invalid payload payload-invalid)
            add_test(NAME payment.x402.json.${case} COMMAND onchain_x402_json_tests ${case})
        endforeach()
        add_executable(onchain_rpc_codec_tests tests/rpc_codec_tests.cpp)
        target_link_libraries(onchain_rpc_codec_tests PRIVATE OnchainBaseSdk::RpcCodec)
        set_target_properties(onchain_rpc_codec_tests PROPERTIES
            CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_rpc_codec_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_rpc_codec_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS request response malformed limits inbound router projection rows queue subscription)
            add_test(NAME rpc.codec.${case} COMMAND onchain_rpc_codec_tests ${case})
        endforeach()
        add_executable(onchain_rpc_client_tests tests/rpc_client_tests.cpp)
        target_link_libraries(onchain_rpc_client_tests PRIVATE OnchainBaseSdk::RpcClient
            OnchainBaseSdk::RpcCodec OnchainBaseSdk::Transport)
        set_target_properties(onchain_rpc_client_tests PROPERTIES
            CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_rpc_client_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_rpc_client_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS deferred failures controls lifecycle)
            add_test(NAME rpc.client.${case} COMMAND onchain_rpc_client_tests ${case})
        endforeach()
        add_executable(onchain_bundler_tests tests/bundler_tests.cpp)
        target_link_libraries(onchain_bundler_tests PRIVATE OnchainBaseSdk::Bundler)
        set_target_properties(onchain_bundler_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_bundler_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_bundler_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS discovery receipt rejection estimation sponsorship lookup simulation execution-simulation aggregator aggregator-reputation authorization)
            add_test(NAME account.bundler.${case} COMMAND onchain_bundler_tests ${case})
        endforeach()
        add_executable(onchain_base_receipt_rpc_tests tests/base_receipt_rpc_tests.cpp)
        target_link_libraries(onchain_base_receipt_rpc_tests PRIVATE OnchainBaseSdk::BaseReceiptRpc)
        set_target_properties(onchain_base_receipt_rpc_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_base_receipt_rpc_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_base_receipt_rpc_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS values invalid operator)
            add_test(NAME base.receipt.rpc.${case} COMMAND onchain_base_receipt_rpc_tests ${case})
        endforeach()

        add_executable(onchain_stocks_rpc_tests tests/stocks_rpc_tests.cpp)
        target_link_libraries(onchain_stocks_rpc_tests PRIVATE OnchainBaseSdk::StocksRpc)
        set_target_properties(onchain_stocks_rpc_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_stocks_rpc_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_stocks_rpc_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS reads comparison failures lifecycle)
            add_test(NAME base.stocks.rpc.${case} COMMAND onchain_stocks_rpc_tests ${case})
        endforeach()

        add_executable(onchain_earn_rpc_tests tests/earn_rpc_tests.cpp)
        target_link_libraries(onchain_earn_rpc_tests PRIVATE OnchainBaseSdk::EarnRpc)
        set_target_properties(onchain_earn_rpc_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_earn_rpc_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_earn_rpc_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS reads comparison failures lifecycle position queue)
            add_test(NAME base.earn.rpc.${case} COMMAND onchain_earn_rpc_tests ${case})
        endforeach()

        add_executable(onchain_verify_rpc_tests tests/verify_rpc_tests.cpp)
        target_link_libraries(onchain_verify_rpc_tests PRIVATE OnchainBaseSdk::VerifyRpc)
        set_target_properties(onchain_verify_rpc_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_verify_rpc_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_verify_rpc_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS reads failures lifecycle current)
            add_test(NAME identity.verify.rpc.${case} COMMAND onchain_verify_rpc_tests ${case})
        endforeach()

        add_executable(onchain_siwe_account_rpc_tests tests/siwe_account_rpc_tests.cpp)
        target_link_libraries(onchain_siwe_account_rpc_tests PRIVATE OnchainBaseSdk::SiweAccountRpc)
        set_target_properties(onchain_siwe_account_rpc_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_siwe_account_rpc_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_siwe_account_rpc_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS reads failures lifecycle)
            add_test(NAME identity.siwe.account.rpc.${case} COMMAND onchain_siwe_account_rpc_tests ${case})
        endforeach()

        add_executable(onchain_base_denim_tests tests/base_denim_tests.cpp)
        target_link_libraries(onchain_base_denim_tests PRIVATE OnchainBaseSdk::BaseDenim)
        set_target_properties(onchain_base_denim_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_base_denim_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_base_denim_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS timestamps continuity requests stream projection)
            add_test(NAME base.denim.${case} COMMAND onchain_base_denim_tests ${case})
        endforeach()

        add_executable(onchain_base_finality_rpc_tests tests/base_finality_rpc_tests.cpp)
        target_link_libraries(onchain_base_finality_rpc_tests PRIVATE OnchainBaseSdk::BaseFinalityRpc)
        set_target_properties(onchain_base_finality_rpc_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_base_finality_rpc_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_base_finality_rpc_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS reads failures lifecycle)
            add_test(NAME base.finality.rpc.${case} COMMAND onchain_base_finality_rpc_tests ${case})
        endforeach()

        add_executable(onchain_basenames_resolver_rpc_tests tests/basenames_resolver_rpc_tests.cpp)
        target_link_libraries(onchain_basenames_resolver_rpc_tests PRIVATE OnchainBaseSdk::BasenamesResolverRpc OnchainBaseSdk::Basenames OnchainBaseSdk::BasenamesEnsip15)
        set_target_properties(onchain_basenames_resolver_rpc_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_basenames_resolver_rpc_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_basenames_resolver_rpc_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS reads failures cancellation confirmation extended-confirmation utf8-confirmation primary-session registrar-read registrar-confirmation registrar-primary-session native-primary-session native-registrar-primary-session)
            add_test(NAME identity.basenames.resolver.rpc.${case} COMMAND onchain_basenames_resolver_rpc_tests ${case})
        endforeach()

        add_executable(onchain_base_execution_review_rpc_tests tests/base_execution_review_rpc_tests.cpp)
        target_link_libraries(onchain_base_execution_review_rpc_tests PRIVATE OnchainBaseSdk::BaseExecutionReviewRpc)
        set_target_properties(onchain_base_execution_review_rpc_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_base_execution_review_rpc_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_base_execution_review_rpc_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        add_test(NAME base.execution_review.rpc COMMAND onchain_base_execution_review_rpc_tests)

        add_executable(onchain_base_oracle_rpc_tests tests/base_oracle_rpc_tests.cpp)
        target_link_libraries(onchain_base_oracle_rpc_tests PRIVATE OnchainBaseSdk::BaseOracleRpc)
        set_target_properties(onchain_base_oracle_rpc_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_base_oracle_rpc_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_base_oracle_rpc_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS reads failures cancellation)
            add_test(NAME base.oracle.rpc.${case} COMMAND onchain_base_oracle_rpc_tests ${case})
        endforeach()

        add_executable(onchain_events_rpc_tests tests/events_rpc_tests.cpp)
        target_link_libraries(onchain_events_rpc_tests PRIVATE OnchainBaseSdk::EventsRpc)
        set_target_properties(onchain_events_rpc_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_events_rpc_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_events_rpc_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS decode invalid replay read read_failures reconnect)
            add_test(NAME events.rpc.${case} COMMAND onchain_events_rpc_tests ${case})
        endforeach()
        add_executable(onchain_transaction_rpc_tests tests/transaction_rpc_tests.cpp)
        target_link_libraries(onchain_transaction_rpc_tests PRIVATE OnchainBaseSdk::TransactionRpc)
        set_target_properties(onchain_transaction_rpc_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_transaction_rpc_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_transaction_rpc_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        add_test(NAME transaction.rpc.simulation COMMAND onchain_transaction_rpc_tests)
        add_test(NAME transaction.rpc.submission COMMAND onchain_transaction_rpc_tests --submission)
        add_test(NAME transaction.rpc.observations COMMAND onchain_transaction_rpc_tests --observations)
        add_test(NAME transaction.rpc.restart COMMAND onchain_transaction_rpc_tests --restart)
        if(ONCHAIN_ENABLE_JOURNAL AND NOT WIN32)
            add_executable(onchain_journal_rpc_tests tests/journal_rpc_tests.cpp)
            target_link_libraries(onchain_journal_rpc_tests PRIVATE OnchainBaseSdk::Journal OnchainBaseSdk::TransactionRpc OnchainBaseSdk::Bundler)
            set_target_properties(onchain_journal_rpc_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
            target_compile_options(onchain_journal_rpc_tests PRIVATE -Wall -Wextra -Wpedantic)
            if(ONCHAIN_ENABLE_SANITIZERS)
                target_compile_options(onchain_journal_rpc_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            endif()
            add_test(NAME transaction.journal.restart COMMAND onchain_journal_rpc_tests)
            set_tests_properties(transaction.journal.restart PROPERTIES TIMEOUT 15)
        endif()
    endif()
    if(ONCHAIN_ENABLE_EXPERIMENTAL_HTTPS)
        add_executable(onchain_https_tests tests/https_tests.cpp)
        target_link_libraries(onchain_https_tests PRIVATE OnchainBaseSdk::Https OnchainBaseSdk::Transport
            Boost::headers OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
        set_target_properties(onchain_https_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_https_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_https_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS success limits trust controls lifecycle dns http-status http-rejections http-controls http-chunked)
            add_test(NAME https.${case} COMMAND onchain_https_tests ${case}
                "${CMAKE_CURRENT_BINARY_DIR}/https-${case}-ca.pem")
            set_tests_properties(https.${case} PROPERTIES TIMEOUT 15)
        endforeach()
    endif()
    if(ONCHAIN_ENABLE_EXPERIMENTAL_HTTPS AND ONCHAIN_ENABLE_EXPERIMENTAL_RPC)
        add_executable(onchain_read_https_tests tests/read_https_tests.cpp)
        target_link_libraries(onchain_read_https_tests PRIVATE OnchainBaseSdk::ReadHttps
            Boost::headers OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
        set_target_properties(onchain_read_https_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_read_https_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_read_https_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS valid failures trust binding assets catalog detailed-errors positions sequences)
            add_test(NAME base.read-https.${case} COMMAND onchain_read_https_tests ${case}
                "${CMAKE_CURRENT_BINARY_DIR}/read-https-${case}-ca.pem")
            set_tests_properties(base.read-https.${case} PROPERTIES TIMEOUT 25)
        endforeach()
        add_executable(onchain_x402_https_tests tests/x402_https_tests.cpp)
        target_link_libraries(onchain_x402_https_tests PRIVATE
            OnchainBaseSdk::X402Http OnchainBaseSdk::Https
            Boost::headers OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
        set_target_properties(onchain_x402_https_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_x402_https_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_x402_https_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS valid rejected trust)
            add_test(NAME payment.x402.https.${case} COMMAND onchain_x402_https_tests ${case}
                "${CMAKE_CURRENT_BINARY_DIR}/x402-https-${case}-ca.pem")
            set_tests_properties(payment.x402.https.${case} PROPERTIES TIMEOUT 20)
        endforeach()
        if(ONCHAIN_ENABLE_EXPERIMENTAL_KECCAK AND ONCHAIN_ENABLE_EXPERIMENTAL_SECP256K1)
            add_executable(onchain_x402_settlement_https_crypto_tests tests/settlement_https_crypto_tests.cpp)
            target_link_libraries(onchain_x402_settlement_https_crypto_tests PRIVATE
                OnchainBaseSdk::X402Settlement OnchainBaseSdk::X402Http OnchainBaseSdk::RpcCodec
                OnchainBaseSdk::Https OnchainBaseSdk::Keccak OnchainBaseSdk::Secp256k1Recovery
                Boost::headers OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
            set_target_properties(onchain_x402_settlement_https_crypto_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
            target_compile_options(onchain_x402_settlement_https_crypto_tests PRIVATE -Wall -Wextra -Wpedantic)
            if(ONCHAIN_ENABLE_SANITIZERS)
                target_compile_options(onchain_x402_settlement_https_crypto_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            endif()
            foreach(case IN ITEMS matched correlation fork)
                add_test(NAME payment.x402.settlement.https-crypto.${case}
                    COMMAND onchain_x402_settlement_https_crypto_tests ${case}
                    "${CMAKE_CURRENT_BINARY_DIR}/x402-settlement-${case}-ca.pem")
                set_tests_properties(payment.x402.settlement.https-crypto.${case} PROPERTIES TIMEOUT 30)
            endforeach()
        endif()
        add_executable(onchain_rpc_https_tests tests/rpc_https_tests.cpp)
        target_link_libraries(onchain_rpc_https_tests PRIVATE
            OnchainBaseSdk::Https OnchainBaseSdk::Transport
            OnchainBaseSdk::RpcClient OnchainBaseSdk::RpcCodec OnchainBaseSdk::Bundler
            Boost::headers OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
        set_target_properties(onchain_rpc_https_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_rpc_https_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_rpc_https_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS success remote-error correlation cancel rate-limit)
            add_test(NAME rpc.https.${case} COMMAND onchain_rpc_https_tests ${case}
                "${CMAKE_CURRENT_BINARY_DIR}/rpc-https-${case}-ca.pem")
            set_tests_properties(rpc.https.${case} PROPERTIES TIMEOUT 15)
        endforeach()
        add_test(NAME rpc.https.sponsorship COMMAND onchain_rpc_https_tests sponsorship
            "${CMAKE_CURRENT_BINARY_DIR}/rpc-https-sponsorship-ca.pem")
        set_tests_properties(rpc.https.sponsorship PROPERTIES TIMEOUT 60)
    endif()
    if(ONCHAIN_ENABLE_EXPERIMENTAL_WSS)
        add_executable(onchain_wss_tests tests/wss_tests.cpp)
        target_link_libraries(onchain_wss_tests PRIVATE OnchainBaseSdk::Wss OnchainBaseSdk::Transport
            Boost::headers OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
        set_target_properties(onchain_wss_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_wss_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_wss_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS success limits trust controls session session-failure session-peer session-trust session-controls session-frames)
            add_test(NAME wss.${case} COMMAND onchain_wss_tests ${case}
                "${CMAKE_CURRENT_BINARY_DIR}/wss-${case}-ca.pem")
            set_tests_properties(wss.${case} PROPERTIES TIMEOUT 20)
        endforeach()
    endif()
    if(ONCHAIN_ENABLE_EXPERIMENTAL_WSS AND ONCHAIN_ENABLE_EXPERIMENTAL_RPC)
        add_executable(onchain_rpc_wss_tests tests/rpc_wss_tests.cpp)
        target_link_libraries(onchain_rpc_wss_tests PRIVATE
            OnchainBaseSdk::Wss OnchainBaseSdk::Transport
            OnchainBaseSdk::RpcClient OnchainBaseSdk::RpcCodec
            Boost::headers OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
        set_target_properties(onchain_rpc_wss_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        target_compile_options(onchain_rpc_wss_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(ONCHAIN_ENABLE_SANITIZERS)
            target_compile_options(onchain_rpc_wss_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        foreach(case IN ITEMS success remote-error correlation cancel notification binary session-route session-unknown subscription-session subscription-cancel)
            add_test(NAME rpc.wss.${case} COMMAND onchain_rpc_wss_tests ${case}
                "${CMAKE_CURRENT_BINARY_DIR}/rpc-wss-${case}-ca.pem")
            set_tests_properties(rpc.wss.${case} PROPERTIES TIMEOUT 20)
        endforeach()
    endif()
    add_executable(onchain_http_tests tests/http_transport_tests.cpp)
    target_link_libraries(onchain_http_tests PRIVATE OnchainBaseSdk::Http)
    set_target_properties(onchain_http_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(onchain_http_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_http_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS ownership invalid limits lifecycle)
        add_test(NAME transport.http.${case} COMMAND onchain_http_tests ${case})
    endforeach()
    add_executable(onchain_transport_tests tests/transport_tests.cpp)
    target_link_libraries(onchain_transport_tests PRIVATE OnchainBaseSdk::Transport)
    set_target_properties(onchain_transport_tests PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_SCAN_FOR_MODULES ON
    )
    target_compile_options(onchain_transport_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_transport_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS request reply completion)
        add_test(NAME transport.${case} COMMAND onchain_transport_tests ${case})
    endforeach()
    foreach(case IN ITEMS signature publickey providers)
        add_test(NAME crypto.${case} COMMAND onchain_crypto_tests ${case})
    endforeach()
    foreach(case IN ITEMS mixed arrays limits)
        add_test(NAME abi.aggregate.${case} COMMAND onchain_abi_aggregate_tests ${case})
    endforeach()
    foreach(case IN ITEMS static dynamic limits widths strings fixedpoint)
        add_test(NAME abi.${case} COMMAND onchain_abi_tests ${case})
    endforeach()
    foreach(case IN ITEMS bytes lists unsigned)
        add_test(NAME rlp.${case} COMMAND onchain_rlp_tests ${case})
    endforeach()
    foreach(case IN ITEMS address hash quantity arithmetic decimal)
        add_test(NAME core.${case} COMMAND onchain_core_tests ${case})
    endforeach()
endif()
