cmake_minimum_required(VERSION 4.0)
project(OnchainBaseSdkLocalEvmContracts LANGUAGES CXX)

option(ONCHAIN_RUN_ISOLATED_EVM "Run the pinned, network-disabled Anvil contract fixture" OFF)
option(ONCHAIN_FIXTURE_SANITIZERS "Instrument the local EVM consumer with ASan and UBSan" OFF)

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS Erc721 Erc1155)

add_executable(onchain_local_evm_contracts main.cpp)
target_compile_features(onchain_local_evm_contracts PRIVATE cxx_std_26)
target_link_libraries(onchain_local_evm_contracts PRIVATE
    OnchainBaseSdk::Erc721
    OnchainBaseSdk::Erc1155)
set_target_properties(onchain_local_evm_contracts PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON)
if(MSVC)
    target_compile_options(onchain_local_evm_contracts PRIVATE /W4 /permissive-)
else()
    target_compile_options(onchain_local_evm_contracts PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

if(ONCHAIN_FIXTURE_SANITIZERS AND NOT MSVC)
    target_compile_options(onchain_local_evm_contracts PRIVATE
        -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_local_evm_contracts PRIVATE -fsanitize=address,undefined)
endif()

if(ONCHAIN_RUN_ISOLATED_EVM)
    find_package(Python3 3.10 COMPONENTS Interpreter REQUIRED)
    enable_testing()
    add_test(
        NAME local-evm.contracts
        COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/run.py
            $<TARGET_FILE:onchain_local_evm_contracts>)
    set_tests_properties(local-evm.contracts PROPERTIES TIMEOUT 180)
endif()
