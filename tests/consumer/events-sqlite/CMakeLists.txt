cmake_minimum_required(VERSION 4.5)
project(OnchainBaseSdkEventsSqliteConsumer LANGUAGES CXX)

# Explicitly separate qualification fixture. SQLite is not an SDK dependency.
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED)
find_package(SQLite3 REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
if(TARGET OnchainBaseSdk::RpcCodec OR TARGET OnchainBaseSdk::Journal OR
   TARGET OnchainBaseSdk::Keccak OR TARGET OnchainBaseSdk::Secp256k1Recovery)
    message(FATAL_ERROR "Events SQLite fixture unexpectedly loaded optional SDK components.")
endif()

add_executable(events_sqlite_consumer main.cpp)
target_link_libraries(events_sqlite_consumer PRIVATE OnchainBaseSdk::Events SQLite3::SQLite3)
set_target_properties(events_sqlite_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_compile_options(events_sqlite_consumer PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
option(ONCHAIN_FIXTURE_SANITIZERS "Instrument the standalone fixture" OFF)
if(ONCHAIN_FIXTURE_SANITIZERS)
    target_compile_options(events_sqlite_consumer PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(events_sqlite_consumer PRIVATE -fsanitize=address,undefined)
endif()
enable_testing()
foreach(case IN ITEMS normal advance-before advance-after rollback-before rollback-after lost-ack rollback-unknown stale-checkpoint)
    add_test(NAME installed.events.sqlite.${case}
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/restart.py"
                "$<TARGET_FILE:events_sqlite_consumer>" "${case}")
    set_tests_properties(installed.events.sqlite.${case} PROPERTIES TIMEOUT 30)
endforeach()
