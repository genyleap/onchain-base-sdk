cmake_minimum_required(VERSION 4.5)
project(OnchainBaseAttributionInterop LANGUAGES CXX)

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS BaseAttribution)
if(TARGET OnchainBaseSdk::RpcClient OR TARGET OnchainBaseSdk::Https OR
   TARGET OnchainBaseSdk::Wss OR TARGET OnchainBaseSdk::Keccak OR
   TARGET OnchainBaseSdk::Secp256k1Recovery)
    message(FATAL_ERROR "Attribution fixture loaded unrelated components.")
endif()
add_executable(attribution_interop main.cpp)
target_link_libraries(attribution_interop PRIVATE OnchainBaseSdk::BaseAttribution)
set_target_properties(attribution_interop PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_compile_options(attribution_interop PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()
add_test(NAME installed.attribution.interop.bridge COMMAND attribution_interop self-test)
set_tests_properties(installed.attribution.interop.bridge PROPERTIES TIMEOUT 10)

# Never download or install an external implementation implicitly.
set(ONCHAIN_OX_MODULE "" CACHE FILEPATH "Approved independently built Ox ESM Attribution entry")
set(ONCHAIN_OX_CHECKOUT "" CACHE PATH "Clean pinned Ox source checkout")
if(ONCHAIN_OX_MODULE OR ONCHAIN_OX_CHECKOUT)
    if(NOT IS_ABSOLUTE "${ONCHAIN_OX_MODULE}" OR NOT EXISTS "${ONCHAIN_OX_MODULE}"
       OR NOT IS_DIRECTORY "${ONCHAIN_OX_CHECKOUT}")
        message(FATAL_ERROR "Supply both an existing absolute Ox entry and its source checkout.")
    endif()
    find_package(Git REQUIRED)
    find_program(ONCHAIN_NODE_EXECUTABLE node REQUIRED)
    add_test(NAME installed.attribution.interop.ox
        COMMAND "${ONCHAIN_NODE_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/interop.mjs"
            "$<TARGET_FILE:attribution_interop>" "${ONCHAIN_OX_CHECKOUT}"
            "${ONCHAIN_OX_MODULE}" "${GIT_EXECUTABLE}")
    set_tests_properties(installed.attribution.interop.ox PROPERTIES TIMEOUT 30 LABELS "external;offline")
else()
    message(STATUS "External Ox qualification NOT VERIFIED: explicit module and checkout required.")
endif()
