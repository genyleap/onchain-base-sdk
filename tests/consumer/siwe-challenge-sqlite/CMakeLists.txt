cmake_minimum_required(VERSION 4.5)
project(OnchainSiweChallengeSqliteConsumer LANGUAGES CXX)

# Standalone qualification only; SQLite is not a production SDK dependency.
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS SiweAccount)
find_package(SQLite3 REQUIRED)
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
if(TARGET Qt6::Core OR TARGET OnchainBaseSdk::RpcCodec OR TARGET OnchainBaseSdk::Keccak)
    message(FATAL_ERROR "Unexpected optional SDK dependency.")
endif()
add_executable(siwe_challenge_sqlite_consumer main.cpp)
target_link_libraries(siwe_challenge_sqlite_consumer PRIVATE OnchainBaseSdk::SiweAccount SQLite3::SQLite3)
set_target_properties(siwe_challenge_sqlite_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_compile_options(siwe_challenge_sqlite_consumer PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
option(ONCHAIN_FIXTURE_SANITIZERS "Instrument the standalone fixture" OFF)
if(ONCHAIN_FIXTURE_SANITIZERS)
    target_compile_options(siwe_challenge_sqlite_consumer PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(siwe_challenge_sqlite_consumer PRIVATE -fsanitize=address,undefined)
endif()
enable_testing()
foreach(case IN ITEMS restart concurrent before-commit after-commit lost-ack binding clock unavailable)
    add_test(NAME installed.identity.siwe.challenge.sqlite.${case}
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/restart.py"
            "$<TARGET_FILE:siwe_challenge_sqlite_consumer>" "${case}")
    set_tests_properties(installed.identity.siwe.challenge.sqlite.${case} PROPERTIES TIMEOUT 40)
endforeach()
foreach(case IN ITEMS restart concurrent before-commit after-commit lost-ack binding clock unavailable account-rejection)
    add_test(NAME installed.identity.siwe.challenge.sqlite.checked.${case}
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/restart.py"
            "$<TARGET_FILE:siwe_challenge_sqlite_consumer>" "${case}" checked)
    set_tests_properties(installed.identity.siwe.challenge.sqlite.checked.${case} PROPERTIES TIMEOUT 40)
endforeach()

foreach(case IN ITEMS restart concurrent before-commit after-commit lost-ack binding clock unavailable account-rejection collision)
    add_test(NAME installed.identity.siwe.session.sqlite.${case}
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/session.py"
            "$<TARGET_FILE:siwe_challenge_sqlite_consumer>" "${case}")
    set_tests_properties(installed.identity.siwe.session.sqlite.${case} PROPERTIES TIMEOUT 40)
endforeach()

foreach(case IN ITEMS binding expiry before-commit after-commit lost-ack concurrent unavailable malformed)
    add_test(NAME installed.identity.siwe.session.lifecycle.${case}
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/lifecycle.py"
            "$<TARGET_FILE:siwe_challenge_sqlite_consumer>" "${case}")
    set_tests_properties(installed.identity.siwe.session.lifecycle.${case} PROPERTIES TIMEOUT 40)
endforeach()
