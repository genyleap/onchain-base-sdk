cmake_minimum_required(VERSION 4.5)
project(Onchain_Base_SDK VERSION 0.1.0 LANGUAGES CXX)

if(NOT CMAKE_GENERATOR MATCHES "^Ninja")
    message(FATAL_ERROR "C++ module baseline requires Ninja; observed: ${CMAKE_GENERATOR}")
endif()

if(NOT ((CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND
         CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 22) OR
        (CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND
         CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 15)))
    message(FATAL_ERROR
        "Unqualified compiler candidate: ${CMAKE_CXX_COMPILER_ID} "
        "${CMAKE_CXX_COMPILER_VERSION}; use Clang 22+ or GCC 15+ with Ninja.")
endif()

include(CTest)
include(CheckCXXSourceCompiles)
set(CMAKE_REQUIRED_FLAGS "-std=c++26")
check_cxx_source_compiles([=[
#include <expected>
#ifndef __cpp_lib_expected
#error std::expected is required
#endif
int main() {
    std::expected<int, int> result{42};
    return result.value() == 42 ? 0 : 1;
}
]=] GENYLEAP_ONCHAIN_HAS_EXPECTED)
unset(CMAKE_REQUIRED_FLAGS)
if(NOT GENYLEAP_ONCHAIN_HAS_EXPECTED)
    message(FATAL_ERROR "The selected C++26 compiler/STL must provide std::expected.")
endif()

add_library(genyleap_onchain_core STATIC)
add_library(OnchainBaseSdk::Core ALIAS genyleap_onchain_core)
target_compile_features(genyleap_onchain_core PUBLIC cxx_std_26)
set_target_properties(genyleap_onchain_core PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
    POSITION_INDEPENDENT_CODE ON
)
target_sources(genyleap_onchain_core
    PUBLIC FILE_SET CXX_MODULES FILES src/core/core.cppm
    PRIVATE src/core/core.cpp
)
target_compile_options(genyleap_onchain_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

if(BUILD_TESTING)
    add_executable(genyleap_onchain_core_tests tests/core_tests.cpp)
    target_link_libraries(genyleap_onchain_core_tests PRIVATE OnchainBaseSdk::Core)
    set_target_properties(genyleap_onchain_core_tests PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_SCAN_FOR_MODULES ON
    )
    target_compile_options(genyleap_onchain_core_tests PRIVATE -Wall -Wextra -Wpedantic)
    foreach(case IN ITEMS address hash quantity arithmetic)
        add_test(NAME core.${case} COMMAND genyleap_onchain_core_tests ${case})
    endforeach()
endif()
