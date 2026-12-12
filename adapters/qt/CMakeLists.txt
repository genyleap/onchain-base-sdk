cmake_minimum_required(VERSION 4.5)
project(OnchainBaseSdkQtAdapter LANGUAGES CXX)

option(ONCHAIN_QT_SIGNER_TESTS "Build the installed-SDK Qt signer integration tests" OFF)
option(ONCHAIN_QT_SIGNER_SANITIZERS "Instrument the Qt adapter and tests with ASan/UBSan" OFF)

set(_onchain_components TransactionSigning)
if(ONCHAIN_QT_SIGNER_TESTS)
    list(APPEND _onchain_components Keccak Secp256k1)
endif()
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS ${_onchain_components})
find_package(Qt6 6.12 CONFIG REQUIRED COMPONENTS Core)
if(TARGET OnchainBaseSdk::RpcClient OR TARGET OnchainBaseSdk::Https OR
   TARGET OnchainBaseSdk::Wss OR TARGET OnchainBaseSdk::Journal)
    message(FATAL_ERROR "Qt signer must not discover unrelated SDK components")
endif()

add_library(onchain_qt_signer STATIC)
add_library(OnchainBaseSdk::QtSigner ALIAS onchain_qt_signer)
target_sources(onchain_qt_signer PUBLIC FILE_SET CXX_MODULES FILES signer.cppm
    PRIVATE signer.cpp)
target_compile_features(onchain_qt_signer PUBLIC cxx_std_26)
target_link_libraries(onchain_qt_signer PUBLIC OnchainBaseSdk::TransactionSigning Qt6::Core)
set_target_properties(onchain_qt_signer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON
    POSITION_INDEPENDENT_CODE ON)

function(onchain_qt_diagnostics target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    endif()
    if(ONCHAIN_QT_SIGNER_SANITIZERS)
        if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU" OR MSVC)
            message(FATAL_ERROR "Qt signer sanitizer profile requires a supported Clang/GNU toolchain")
        endif()
        target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${target} INTERFACE -fsanitize=address,undefined)
    endif()
endfunction()
onchain_qt_diagnostics(onchain_qt_signer)

if(ONCHAIN_QT_SIGNER_TESTS)
    enable_testing()
    add_executable(onchain_qt_signer_tests signer_tests.cpp)
    target_link_libraries(onchain_qt_signer_tests PRIVATE OnchainBaseSdk::QtSigner
        OnchainBaseSdk::Keccak OnchainBaseSdk::Secp256k1Recovery)
    set_target_properties(onchain_qt_signer_tests PROPERTIES CXX_EXTENSIONS OFF
        CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON)
    onchain_qt_diagnostics(onchain_qt_signer_tests)
    if(ONCHAIN_QT_SIGNER_SANITIZERS)
        target_link_options(onchain_qt_signer_tests PRIVATE -fsanitize=address,undefined)
    endif()
    foreach(case IN ITEMS success malformed oversized parity scalar high-s rejected unknown unavailable
            stale wrong-signer exception)
        add_test(NAME installed.qt.signer.${case} COMMAND onchain_qt_signer_tests ${case})
        set_tests_properties(installed.qt.signer.${case} PROPERTIES TIMEOUT 15)
    endforeach()
    add_executable(onchain_qt_async_signer_tests async_signer_tests.cpp)
    target_link_libraries(onchain_qt_async_signer_tests PRIVATE OnchainBaseSdk::QtSigner
        OnchainBaseSdk::Keccak OnchainBaseSdk::Secp256k1Recovery)
    set_target_properties(onchain_qt_async_signer_tests PROPERTIES CXX_EXTENSIONS OFF
        CXX_SCAN_FOR_MODULES ON POSITION_INDEPENDENT_CODE ON)
    onchain_qt_diagnostics(onchain_qt_async_signer_tests)
    if(ONCHAIN_QT_SIGNER_SANITIZERS)
        target_link_options(onchain_qt_async_signer_tests PRIVATE -fsanitize=address,undefined)
    endif()
    foreach(case IN ITEMS success cancel-before cancel-after stale-before stale-after wrong-id
            null-id rejected unavailable unknown malformed wrong-signer digest-before
            digest-after exception-before exception-after early-reply)
        add_test(NAME installed.qt.async-signer.${case} COMMAND onchain_qt_async_signer_tests ${case})
        set_tests_properties(installed.qt.async-signer.${case} PROPERTIES TIMEOUT 15)
    endforeach()
endif()
