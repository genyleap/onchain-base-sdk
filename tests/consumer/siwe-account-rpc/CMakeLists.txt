cmake_minimum_required(VERSION 4.5)
project(OnchainSiweAccountRpcConsumer LANGUAGES CXX)
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED
    COMPONENTS SiweAccountRpc)
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
# Disposable integration fixture only; not an SDK dependency.
find_package(SQLite3 REQUIRED)
if(TARGET Qt6::Core OR TARGET OnchainBaseSdk::Https OR TARGET OnchainBaseSdk::Keccak)
    message(FATAL_ERROR "Unexpected concrete provider.")
endif()
add_executable(siwe_account_rpc_consumer main.cpp)
target_link_libraries(siwe_account_rpc_consumer PRIVATE
    OnchainBaseSdk::SiweAccountRpc SQLite3::SQLite3)
set_target_properties(siwe_account_rpc_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_compile_options(siwe_account_rpc_consumer PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
add_executable(siwe_account_rpc_session_tests ../../siwe_account_rpc_tests.cpp)
target_link_libraries(siwe_account_rpc_session_tests PRIVATE OnchainBaseSdk::SiweAccountRpc)
set_target_properties(siwe_account_rpc_session_tests PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_compile_options(siwe_account_rpc_session_tests PRIVATE -Wall -Wextra -Wpedantic)
enable_testing()
foreach(case IN ITEMS reads failures lifecycle)
    add_test(NAME installed.identity.siwe.account.rpc.${case}
        COMMAND siwe_account_rpc_session_tests ${case})
endforeach()
add_test(NAME installed.identity.siwe.account.rpc
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/observe.py"
        "$<TARGET_FILE:siwe_account_rpc_consumer>")
set_tests_properties(installed.identity.siwe.account.rpc PROPERTIES TIMEOUT 180)
