cmake_minimum_required(VERSION 4.5)
project(OnchainBasenamesEvmConsumer LANGUAGES CXX)
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS BasenamesResolverRpc Basenames Keccak)
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
add_executable(basenames_evm main.cpp)
target_link_libraries(basenames_evm PRIVATE OnchainBaseSdk::BasenamesResolverRpc OnchainBaseSdk::Basenames OnchainBaseSdk::Keccak)
set_target_properties(basenames_evm PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_compile_options(basenames_evm PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
enable_testing()
add_test(NAME installed.identity.basenames.evm
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/run.py $<TARGET_FILE:basenames_evm>)
add_test(NAME installed.identity.basenames.evm.composed
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/run.py $<TARGET_FILE:basenames_evm> composed)
foreach(mode IN ITEMS registrar registrar-mismatch registrar-absent)
    add_test(NAME installed.identity.basenames.evm.${mode}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/run.py $<TARGET_FILE:basenames_evm> ${mode})
    set_tests_properties(installed.identity.basenames.evm.${mode} PROPERTIES TIMEOUT 180)
endforeach()
set_tests_properties(installed.identity.basenames.evm installed.identity.basenames.evm.composed
    PROPERTIES TIMEOUT 180)

option(ONCHAIN_RUN_LIVE_BASENAMES "Run fixed public native Basenames reads" OFF)
if(ONCHAIN_RUN_LIVE_BASENAMES)
    find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS BasenamesResolverRpc Keccak Https)
    add_executable(basenames_live live.cpp)
    target_link_libraries(basenames_live PRIVATE OnchainBaseSdk::BasenamesResolverRpc
        OnchainBaseSdk::Basenames OnchainBaseSdk::Keccak OnchainBaseSdk::Https
        OnchainBaseSdk::EventsRpc)
    set_target_properties(basenames_live PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(basenames_live PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    add_test(NAME installed.identity.basenames.live COMMAND basenames_live --live)
    set_tests_properties(installed.identity.basenames.live PROPERTIES TIMEOUT 75 LABELS "live;read-only")
endif()

include("${CMAKE_CURRENT_LIST_DIR}/../live-trust.cmake")
