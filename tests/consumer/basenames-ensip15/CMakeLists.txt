cmake_minimum_required(VERSION 4.5)
project(OnchainBasenamesEnsip15Consumer LANGUAGES CXX)

find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS BasenamesEnsip15)
if(TARGET Qt6::Core OR TARGET OpenSSL::SSL OR TARGET Boost::json OR TARGET OnchainBaseSdk::Keccak OR TARGET OnchainBaseSdk::Secp256k1Recovery)
    message(FATAL_ERROR "Native ENSIP-15 unexpectedly loaded an external provider.")
endif()
set(ONCHAIN_ENS_CORPUS "" CACHE FILEPATH "Pinned ENSIP-15 corpus")
set(ONCHAIN_ENS_NF_CORPUS "" CACHE FILEPATH "Pinned NFC/NFD corpus")

foreach(input IN ITEMS ONCHAIN_ENS_CORPUS ONCHAIN_ENS_NF_CORPUS)
    if(NOT EXISTS "${${input}}" OR IS_DIRECTORY "${${input}}")
        message(FATAL_ERROR "Pinned corpus required: ${input}")
    endif()
endforeach()
file(SHA256 "${ONCHAIN_ENS_CORPUS}" ensHash)
file(SHA256 "${ONCHAIN_ENS_NF_CORPUS}" nfHash)
if(NOT ensHash STREQUAL "7b20fb69f190c07f8b59ff30aea4efcdc0fa592667ff1f7a2a1f7122743d089d" OR
   NOT nfHash STREQUAL "bd3bd94a831c2461c045424223b7057975336bfd83394bd455eefa0f0f472479")
    message(FATAL_ERROR "Qualification corpus digest mismatch.")
endif()

add_executable(ensip15_corpus_cli corpus_cli.cpp)
add_executable(ensip15_boundary boundary.cpp)
foreach(target IN ITEMS ensip15_corpus_cli ensip15_boundary)
    target_link_libraries(${target} PRIVATE OnchainBaseSdk::BasenamesEnsip15)
    set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endforeach()

enable_testing()
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
add_test(NAME installed.identity.basenames.ensip15.boundary COMMAND ensip15_boundary)
add_test(NAME installed.identity.basenames.ensip15.raw-corpus
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/corpus.py
            "${ONCHAIN_ENS_CORPUS}" $<TARGET_FILE:ensip15_corpus_cli> --raw)
add_test(NAME installed.identity.basenames.ensip15.bounded-corpus
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/corpus.py
            "${ONCHAIN_ENS_CORPUS}" $<TARGET_FILE:ensip15_corpus_cli>)
add_test(NAME installed.identity.basenames.ensip15.canonical-corpus
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/corpus.py
            "${ONCHAIN_ENS_NF_CORPUS}" $<TARGET_FILE:ensip15_corpus_cli> --canonical)
set_tests_properties(installed.identity.basenames.ensip15.raw-corpus installed.identity.basenames.ensip15.bounded-corpus
    installed.identity.basenames.ensip15.canonical-corpus PROPERTIES TIMEOUT 180)
