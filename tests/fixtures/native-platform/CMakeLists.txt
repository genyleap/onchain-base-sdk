cmake_minimum_required(VERSION 4.5)
project(OnchainNativePlatformProbe LANGUAGES CXX)

# Qualification fixture only: never infer native execution from a cross build.
if(NOT ONCHAIN_EXPECTED_SYSTEM MATCHES "^(Linux|Darwin|Windows)$" OR
   NOT ONCHAIN_EXPECTED_ARCH MATCHES "^(x86_64|arm64)$")
    message(FATAL_ERROR "Explicit desktop system and architecture required")
endif()
if(CMAKE_CROSSCOMPILING OR
   NOT CMAKE_SYSTEM_NAME STREQUAL ONCHAIN_EXPECTED_SYSTEM OR
   NOT CMAKE_HOST_SYSTEM_NAME STREQUAL ONCHAIN_EXPECTED_SYSTEM)
    message(FATAL_ERROR "Native system mismatch: host=${CMAKE_HOST_SYSTEM_NAME}, target=${CMAKE_SYSTEM_NAME}, expected=${ONCHAIN_EXPECTED_SYSTEM}")
endif()

string(TOLOWER "${CMAKE_HOST_SYSTEM_PROCESSOR}" hostArch)
if(hostArch MATCHES "^(amd64|x64|x86_64)$")
    set(hostArch x86_64)
elseif(hostArch MATCHES "^(aarch64|arm64)$")
    set(hostArch arm64)
endif()
if(NOT hostArch STREQUAL ONCHAIN_EXPECTED_ARCH)
    message(FATAL_ERROR "Native host architecture mismatch: ${hostArch}, expected=${ONCHAIN_EXPECTED_ARCH}")
endif()

if(ONCHAIN_EXPECTED_SYSTEM STREQUAL "Linux")
    set(systemCheck "defined(__linux__) && !defined(__ANDROID__)")
elseif(ONCHAIN_EXPECTED_SYSTEM STREQUAL "Darwin")
    set(systemCheck "defined(__APPLE__) && defined(__MACH__)")
else()
    set(systemCheck "defined(_WIN32)")
endif()
if(ONCHAIN_EXPECTED_ARCH STREQUAL "x86_64")
    set(archCheck "defined(__x86_64__) || defined(_M_X64)")
else()
    set(archCheck "defined(__aarch64__) || defined(_M_ARM64)")
endif()

include(CheckCXXSourceRuns)
# A cached result is not runtime evidence for a new invocation.
unset(ONCHAIN_NATIVE_PLATFORM_RUNS CACHE)
unset(ONCHAIN_NATIVE_PLATFORM_RUNS)
check_cxx_source_runs("
#if !(${systemCheck})
#error Unexpected compiler target system
#endif
#if !(${archCheck})
#error Unexpected compiler target architecture
#endif
static_assert(sizeof(void*) == 8);
int main() { return 0; }
" ONCHAIN_NATIVE_PLATFORM_RUNS)
if(NOT ONCHAIN_NATIVE_PLATFORM_RUNS)
    message(FATAL_ERROR "Expected native platform executable did not compile and run")
endif()
message(STATUS "Native platform process probe PASS: ${ONCHAIN_EXPECTED_SYSTEM}/${ONCHAIN_EXPECTED_ARCH}")
