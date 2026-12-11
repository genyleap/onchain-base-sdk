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
]=] ONCHAIN_HAS_EXPECTED)
unset(CMAKE_REQUIRED_FLAGS)
if(NOT ONCHAIN_HAS_EXPECTED)
    message(FATAL_ERROR "The selected C++26 compiler/STL must provide std::expected.")
endif()

add_library(onchain_core STATIC)
add_library(OnchainBaseSdk::Core ALIAS onchain_core)
target_compile_features(onchain_core PUBLIC cxx_std_26)
set_target_properties(onchain_core PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
    POSITION_INDEPENDENT_CODE ON
)
target_sources(onchain_core
    PUBLIC FILE_SET CXX_MODULES FILES src/core/core.cppm
    PRIVATE src/core/core.cpp
)
target_compile_options(onchain_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_rlp STATIC)
add_library(OnchainBaseSdk::Rlp ALIAS onchain_rlp)
target_compile_features(onchain_rlp PUBLIC cxx_std_26)
set_target_properties(onchain_rlp PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
    POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Rlp
)
target_sources(onchain_rlp
    PUBLIC FILE_SET CXX_MODULES FILES src/encoding/rlp.cppm
    PRIVATE src/encoding/rlp.cpp
)
target_compile_options(onchain_rlp PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_abi STATIC)
add_library(OnchainBaseSdk::Abi ALIAS onchain_abi)
target_compile_features(onchain_abi PUBLIC cxx_std_26)
set_target_properties(onchain_abi PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
    POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Abi
)
target_sources(onchain_abi
    PUBLIC FILE_SET CXX_MODULES FILES src/encoding/abi.cppm
    PRIVATE src/encoding/abi.cpp
)
target_link_libraries(onchain_abi PUBLIC OnchainBaseSdk::Core)
target_compile_options(onchain_abi PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_abi_aggregate STATIC)
add_library(OnchainBaseSdk::AbiAggregate ALIAS onchain_abi_aggregate)
target_compile_features(onchain_abi_aggregate PUBLIC cxx_std_26)
set_target_properties(onchain_abi_aggregate PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
    POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME AbiAggregate
)
target_sources(onchain_abi_aggregate
    PUBLIC FILE_SET CXX_MODULES FILES src/encoding/abi_aggregate.cppm
    PRIVATE src/encoding/abi_aggregate.cpp
)
target_link_libraries(onchain_abi_aggregate PUBLIC OnchainBaseSdk::Abi)
target_compile_options(onchain_abi_aggregate PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

add_library(onchain_crypto STATIC)
add_library(OnchainBaseSdk::Crypto ALIAS onchain_crypto)
target_compile_features(onchain_crypto PUBLIC cxx_std_26)
set_target_properties(onchain_crypto PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
    POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME Crypto
)
target_sources(onchain_crypto
    PUBLIC FILE_SET CXX_MODULES FILES src/crypto/crypto.cppm
    PRIVATE src/crypto/crypto.cpp
)
target_link_libraries(onchain_crypto PUBLIC OnchainBaseSdk::Core)
target_compile_options(onchain_crypto PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set_target_properties(onchain_core PROPERTIES EXPORT_NAME Core)
set(packageDirectory "${CMAKE_INSTALL_LIBDIR}/cmake/OnchainBaseSdk")
install(TARGETS onchain_core onchain_rlp onchain_abi onchain_abi_aggregate onchain_crypto EXPORT OnchainBaseSdkTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    FILE_SET CXX_MODULES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/onchain-base-sdk"
)
install(EXPORT OnchainBaseSdkTargets
    NAMESPACE OnchainBaseSdk::
    DESTINATION "${packageDirectory}"
    CXX_MODULES_DIRECTORY modules
)
configure_package_config_file(
    cmake/OnchainBaseSdkConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/OnchainBaseSdkConfig.cmake"
    INSTALL_DESTINATION "${packageDirectory}"
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/OnchainBaseSdkConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY ExactVersion
)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/OnchainBaseSdkConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/OnchainBaseSdkConfigVersion.cmake"
    DESTINATION "${packageDirectory}"
)

option(ONCHAIN_ENABLE_SANITIZERS "Enable address and undefined behavior diagnostics" OFF)
if(ONCHAIN_ENABLE_SANITIZERS)
    target_compile_options(onchain_core PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_core INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_rlp PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_rlp INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_abi PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_abi INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_abi_aggregate PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_abi_aggregate INTERFACE -fsanitize=address,undefined)
    target_compile_options(onchain_crypto PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(onchain_crypto INTERFACE -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(onchain_core_tests tests/core_tests.cpp)
    target_link_libraries(onchain_core_tests PRIVATE OnchainBaseSdk::Core)
    set_target_properties(onchain_core_tests PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_SCAN_FOR_MODULES ON
    )
    target_compile_options(onchain_core_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_core_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    add_executable(onchain_rlp_tests tests/rlp_tests.cpp)
    target_link_libraries(onchain_rlp_tests PRIVATE OnchainBaseSdk::Rlp)
    set_target_properties(onchain_rlp_tests PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_SCAN_FOR_MODULES ON
    )
    target_compile_options(onchain_rlp_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_rlp_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    add_executable(onchain_abi_tests tests/abi_tests.cpp)
    target_link_libraries(onchain_abi_tests PRIVATE OnchainBaseSdk::Abi OnchainBaseSdk::Core)
    set_target_properties(onchain_abi_tests PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_SCAN_FOR_MODULES ON
    )
    target_compile_options(onchain_abi_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_abi_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    add_executable(onchain_abi_aggregate_tests tests/abi_aggregate_tests.cpp)
    target_link_libraries(onchain_abi_aggregate_tests PRIVATE OnchainBaseSdk::AbiAggregate OnchainBaseSdk::Abi OnchainBaseSdk::Core)
    set_target_properties(onchain_abi_aggregate_tests PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_SCAN_FOR_MODULES ON
    )
    target_compile_options(onchain_abi_aggregate_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_abi_aggregate_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    add_executable(onchain_crypto_tests tests/crypto_tests.cpp)
    target_link_libraries(onchain_crypto_tests PRIVATE OnchainBaseSdk::Crypto OnchainBaseSdk::Core)
    set_target_properties(onchain_crypto_tests PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_SCAN_FOR_MODULES ON
    )
    target_compile_options(onchain_crypto_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(ONCHAIN_ENABLE_SANITIZERS)
        target_compile_options(onchain_crypto_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()
    foreach(case IN ITEMS signature publickey providers)
        add_test(NAME crypto.${case} COMMAND onchain_crypto_tests ${case})
    endforeach()
    foreach(case IN ITEMS mixed arrays limits)
        add_test(NAME abi.aggregate.${case} COMMAND onchain_abi_aggregate_tests ${case})
    endforeach()
    foreach(case IN ITEMS static dynamic limits widths strings fixedpoint)
        add_test(NAME abi.${case} COMMAND onchain_abi_tests ${case})
    endforeach()
    foreach(case IN ITEMS bytes lists unsigned)
        add_test(NAME rlp.${case} COMMAND onchain_rlp_tests ${case})
    endforeach()
    foreach(case IN ITEMS address hash quantity arithmetic)
        add_test(NAME core.${case} COMMAND onchain_core_tests ${case})
    endforeach()
endif()
