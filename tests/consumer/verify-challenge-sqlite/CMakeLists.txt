cmake_minimum_required(VERSION 4.5)
project(OnchainVerifyChallengeSqliteConsumer LANGUAGES CXX)

# Test-only SQLite; no production persistence dependency.
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS Verify)
find_package(SQLite3 REQUIRED)
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
if(TARGET Qt6::Core OR TARGET OnchainBaseSdk::Keccak OR TARGET OnchainBaseSdk::Secp256k1Recovery)
    message(FATAL_ERROR "Unexpected concrete SDK provider.")
endif()
add_executable(verify_challenge_sqlite_consumer main.cpp)
target_link_libraries(verify_challenge_sqlite_consumer PRIVATE OnchainBaseSdk::Verify SQLite3::SQLite3)
set_target_properties(verify_challenge_sqlite_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_compile_options(verify_challenge_sqlite_consumer PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
enable_testing()
foreach(case IN ITEMS restart concurrent before-commit after-commit lost-ack binding clock unavailable)
    add_test(NAME installed.identity.verify.challenge.sqlite.${case}
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/../siwe-challenge-sqlite/restart.py"
            "$<TARGET_FILE:verify_challenge_sqlite_consumer>" "${case}" verify)
    set_tests_properties(installed.identity.verify.challenge.sqlite.${case} PROPERTIES TIMEOUT 40)
endforeach()

add_executable(verify_token_sqlite_consumer token.cpp)
target_link_libraries(verify_token_sqlite_consumer PRIVATE OnchainBaseSdk::Verify SQLite3::SQLite3)
set_target_properties(verify_token_sqlite_consumer PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_compile_options(verify_token_sqlite_consumer PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
foreach(case IN ITEMS restart cross-wallet namespace concurrent before-commit after-commit lost-ack rejected unavailable)
    add_test(NAME installed.identity.verify.token.sqlite.${case}
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/token.py"
            "$<TARGET_FILE:verify_token_sqlite_consumer>" "${case}")
    set_tests_properties(installed.identity.verify.token.sqlite.${case} PROPERTIES TIMEOUT 40)
endforeach()

foreach(case IN ITEMS restart concurrent before-commit after-commit lost-ack binding clock unavailable account-rejection)
    add_test(NAME installed.identity.verify.challenge.sqlite.checked.${case}
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/../siwe-challenge-sqlite/restart.py"
            "$<TARGET_FILE:verify_challenge_sqlite_consumer>" "${case}" verify-checked)
    set_tests_properties(installed.identity.verify.challenge.sqlite.checked.${case} PROPERTIES TIMEOUT 40)
endforeach()
