cmake_minimum_required(VERSION 4.0)
project(OnchainBaseSdkLocalEvmTokenSemantics LANGUAGES CXX)

option(ONCHAIN_RUN_ISOLATED_EVM "Run real ERC-20/721/1155 semantics against pinned local Anvil" OFF)
option(ONCHAIN_FIXTURE_SANITIZERS "Instrument the local EVM consumer with ASan and UBSan" OFF)

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS Erc20 Erc721 Erc1155)

set(GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
option(ONCHAIN_TEST_OPENZEPPELIN "Use pinned OpenZeppelin token implementations" OFF)
if(ONCHAIN_TEST_OPENZEPPELIN)
    set(TOKEN_PROFILE openzeppelin)
    set(ERC721_NAME OpenZeppelinERC721Fixture)
    set(ERC1155_NAME OpenZeppelinERC1155Fixture)
else()
    set(TOKEN_PROFILE minimal)
    set(ERC721_NAME TestERC721)
    set(ERC1155_NAME TestERC1155)
endif()
set(ERC20_ABI "${CMAKE_CURRENT_SOURCE_DIR}/../../fixtures/contracts/OpenZeppelinERC20Fixture.json")
set(ERC20_INTERFACE "${GENERATED_DIR}/test_erc20.cppm")
set(ERC20_IMPLEMENTATION "${GENERATED_DIR}/test_erc20.cpp")
set(ERC721_ABI "${CMAKE_CURRENT_SOURCE_DIR}/../../fixtures/contracts/${ERC721_NAME}.json")
set(ERC1155_ABI "${CMAKE_CURRENT_SOURCE_DIR}/../../fixtures/contracts/${ERC1155_NAME}.json")
set(ERC721_INTERFACE "${GENERATED_DIR}/test_erc721.cppm")
set(ERC721_IMPLEMENTATION "${GENERATED_DIR}/test_erc721.cpp")
set(ERC1155_INTERFACE "${GENERATED_DIR}/test_erc1155.cppm")
set(ERC1155_IMPLEMENTATION "${GENERATED_DIR}/test_erc1155.cpp")

add_custom_command(
    OUTPUT "${ERC20_INTERFACE}" "${ERC20_IMPLEMENTATION}"
    COMMAND "${OnchainBaseSdk_ABI_CODEGEN_EXECUTABLE}"
        --input "${ERC20_ABI}"
        --module-name onchain.generated.test_erc20
        --namespace onchain::generated::test_erc20
        --output-dir "${GENERATED_DIR}"
        --stem test_erc20
    DEPENDS "${ERC20_ABI}" "${OnchainBaseSdk_ABI_CODEGEN_EXECUTABLE}"
    VERBATIM)
add_custom_command(
    OUTPUT "${ERC721_INTERFACE}" "${ERC721_IMPLEMENTATION}"
    COMMAND "${OnchainBaseSdk_ABI_CODEGEN_EXECUTABLE}"
        --input "${ERC721_ABI}"
        --module-name onchain.generated.test_erc721
        --namespace onchain::generated::test_erc721
        --output-dir "${GENERATED_DIR}"
        --stem test_erc721
    DEPENDS "${ERC721_ABI}" "${OnchainBaseSdk_ABI_CODEGEN_EXECUTABLE}"
    VERBATIM)
add_custom_command(
    OUTPUT "${ERC1155_INTERFACE}" "${ERC1155_IMPLEMENTATION}"
    COMMAND "${OnchainBaseSdk_ABI_CODEGEN_EXECUTABLE}"
        --input "${ERC1155_ABI}"
        --module-name onchain.generated.test_erc1155
        --namespace onchain::generated::test_erc1155
        --output-dir "${GENERATED_DIR}"
        --stem test_erc1155
    DEPENDS "${ERC1155_ABI}" "${OnchainBaseSdk_ABI_CODEGEN_EXECUTABLE}"
    VERBATIM)

file(MAKE_DIRECTORY "${GENERATED_DIR}")
add_library(onchain_test_token_bindings STATIC)
target_sources(onchain_test_token_bindings
    PUBLIC FILE_SET CXX_MODULES BASE_DIRS "${GENERATED_DIR}" FILES
        "${ERC20_INTERFACE}"
        "${ERC721_INTERFACE}"
        "${ERC1155_INTERFACE}"
    PRIVATE
        "${ERC20_IMPLEMENTATION}"
        "${ERC721_IMPLEMENTATION}"
        "${ERC1155_IMPLEMENTATION}")
target_compile_features(onchain_test_token_bindings PUBLIC cxx_std_26)
target_link_libraries(onchain_test_token_bindings PUBLIC
    OnchainBaseSdk::Erc20
    OnchainBaseSdk::Erc721
    OnchainBaseSdk::Erc1155)
set_target_properties(onchain_test_token_bindings PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
    POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(onchain_test_token_bindings PRIVATE /W4 /permissive-)
else()
    target_compile_options(onchain_test_token_bindings PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

add_executable(onchain_local_evm_token_semantics main.cpp)
target_link_libraries(onchain_local_evm_token_semantics PRIVATE
    onchain_test_token_bindings
    OnchainBaseSdk::Erc20
    OnchainBaseSdk::Erc721
    OnchainBaseSdk::Erc1155)
target_compile_features(onchain_local_evm_token_semantics PRIVATE cxx_std_26)
set_target_properties(onchain_local_evm_token_semantics PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON)
if(MSVC)
    target_compile_options(onchain_local_evm_token_semantics PRIVATE /W4 /permissive-)
else()
    target_compile_options(onchain_local_evm_token_semantics PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

if(ONCHAIN_FIXTURE_SANITIZERS AND NOT MSVC)
    target_compile_options(onchain_test_token_bindings PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_test_token_bindings INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_local_evm_token_semantics PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_local_evm_token_semantics PRIVATE -fsanitize=address,undefined)
endif()

if(ONCHAIN_RUN_ISOLATED_EVM)
    find_package(Python3 3.10 COMPONENTS Interpreter REQUIRED)
    enable_testing()
    add_test(
        NAME local-evm.token-semantics
        COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/run.py
            $<TARGET_FILE:onchain_local_evm_token_semantics> "${TOKEN_PROFILE}")
    set_tests_properties(local-evm.token-semantics PROPERTIES TIMEOUT 240)
endif()
