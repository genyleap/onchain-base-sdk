cmake_minimum_required(VERSION 4.5)
project(OnchainEventsWssConsumer LANGUAGES CXX)

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS EventsRpc BaseDenim Wss)
if(TARGET OnchainBaseSdk::Https OR TARGET OnchainBaseSdk::Journal OR
   TARGET OnchainBaseSdk::Keccak OR TARGET OnchainBaseSdk::Secp256k1Recovery)
    message(FATAL_ERROR "Events/WSS consumer unexpectedly loaded unrelated components.")
endif()

add_executable(events_wss_consumer main.cpp)
target_link_libraries(events_wss_consumer PRIVATE OnchainBaseSdk::EventsRpc OnchainBaseSdk::BaseDenim OnchainBaseSdk::Wss
    Boost::headers OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
set_target_properties(events_wss_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_compile_options(events_wss_consumer PRIVATE -Wall -Wextra -Wpedantic)
option(ONCHAIN_FIXTURE_SANITIZERS "Instrument the standalone fixture" OFF)
if(ONCHAIN_FIXTURE_SANITIZERS)
    target_compile_options(events_wss_consumer PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(events_wss_consumer PRIVATE -fsanitize=address,undefined)
endif()
enable_testing()
foreach(case IN ITEMS gap reorg changed-header denim)
    add_test(NAME installed.events.wss.${case} COMMAND events_wss_consumer ${case}
        "${CMAKE_CURRENT_BINARY_DIR}/events-wss-${case}")
    set_tests_properties(installed.events.wss.${case} PROPERTIES TIMEOUT 60)
endforeach()

# Public provider, route and trust inputs must be explicitly selected.
set(ONCHAIN_LIVE_DENIM_ADDRESS "" CACHE STRING "Opt-in public Sepolia WSS numeric address")
set(ONCHAIN_LIVE_DENIM_HOST "" CACHE STRING "Opt-in public Sepolia WSS hostname")
set(ONCHAIN_LIVE_CA_FILE "" CACHE FILEPATH "Explicit CA bundle for the live WSS fixture")
if(ONCHAIN_LIVE_DENIM_ADDRESS AND ONCHAIN_LIVE_DENIM_HOST AND ONCHAIN_LIVE_CA_FILE)
    add_test(NAME installed.events.wss.denim.live COMMAND events_wss_consumer live-denim
        "${ONCHAIN_LIVE_DENIM_ADDRESS}" "${ONCHAIN_LIVE_DENIM_HOST}" "${ONCHAIN_LIVE_CA_FILE}")
    set_tests_properties(installed.events.wss.denim.live PROPERTIES TIMEOUT 60 LABELS "live;read-only")
endif()
