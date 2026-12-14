cmake_minimum_required(VERSION 3.30)
project(OnchainNumericCapabilityProbe LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(CheckCXXSourceCompiles)
function(check_numeric name source)
  check_cxx_source_compiles("${source}" ${name})
  if(${name})
    message(STATUS "NUMERIC_PROBE:${name}=NATIVE")
  else()
    message(STATUS "NUMERIC_PROBE:${name}=NOT_AVAILABLE")
  endif()
endfunction()
check_numeric(CPP20_INT_COMPARE "#include <utility>\n#include <cstdint>\nstatic_assert(std::in_range<std::uint8_t>(255));\nstatic_assert(!std::in_range<std::uint8_t>(256));\nstatic_assert(std::cmp_less(-1,1u));\nint main(){}")
check_numeric(FLOAT16_NATIVE "#include <stdfloat>\n#ifndef __STDCPP_FLOAT16_T__\n#error unavailable\n#endif\n#include <limits>\nstatic_assert(std::numeric_limits<std::float16_t>::digits >= 11);\nint main(){auto v=std::float16_t{1.0f}; (void)v;}")
check_numeric(BFLOAT16_NATIVE "#include <stdfloat>\n#ifndef __STDCPP_BFLOAT16_T__\n#error unavailable\n#endif\n#include <limits>\nstatic_assert(std::numeric_limits<std::bfloat16_t>::digits >= 8);\nint main(){auto v=std::bfloat16_t{1.0f}; (void)v;}")
check_numeric(FLOAT32_NATIVE "#include <stdfloat>\n#ifndef __STDCPP_FLOAT32_T__\n#error unavailable\n#endif\n#include <limits>\nstatic_assert(std::numeric_limits<std::float32_t>::digits == 24);\nint main(){auto v=std::float32_t{1.0f}; (void)v;}")
check_numeric(FLOAT64_NATIVE "#include <stdfloat>\n#ifndef __STDCPP_FLOAT64_T__\n#error unavailable\n#endif\n#include <limits>\nstatic_assert(std::numeric_limits<std::float64_t>::digits == 53);\nint main(){auto v=std::float64_t{1.0}; (void)v;}")
check_numeric(FLOAT128_NATIVE "#include <stdfloat>\n#ifndef __STDCPP_FLOAT128_T__\n#error unavailable\n#endif\n#include <limits>\nstatic_assert(std::numeric_limits<std::float128_t>::digits == 113);\nint main(){auto v=std::float128_t{1.0}; (void)v;}")
check_numeric(CKD_ADD_STD "#include <stdckdint.h>\n#ifndef __cpp_lib_stdckdint_h\n#error unavailable\n#endif\nint main(){int result{}; return std::ckd_add(&result, 1, 2);}")
check_numeric(CKD_ADD_GLOBAL "#include <stdckdint.h>\n#ifndef __cpp_lib_stdckdint_h\n#error unavailable\n#endif\nint main(){int result{}; return ckd_add(&result, 1, 2);}")
check_numeric(SAT_ADD_LEGACY "#include <numeric>\n#ifndef __cpp_lib_saturation_arithmetic\n#error unavailable\n#endif\nstatic_assert(std::add_sat(2,3) == 5);\nint main(){}")
check_numeric(SAT_ADD_NEW "#include <numeric>\n#ifndef __cpp_lib_saturation_arithmetic\n#error unavailable\n#endif\nstatic_assert(std::saturating_add(2,3) == 5);\nint main(){}")
check_numeric(SIMD_VEC_NATIVE "#include <simd>\n#if !defined(__cpp_lib_simd) || __cpp_lib_simd < 202411L\n#error unavailable\n#endif\nint main(){std::simd::vec<int> value{2}; auto result = value + value; return result[0] != 4;}")

# Standalone, opt-in runtime checks: never alter the SDK feature selection.
include(CheckCXXSourceRuns)
function(check_numeric_runtime name source)
  check_cxx_source_runs("${source}" ${name})
  if(${name})
    message(STATUS "NUMERIC_RUNTIME:${name}=PASS")
  else()
    message(STATUS "NUMERIC_RUNTIME:${name}=NOT_VERIFIED")
  endif()
endfunction()
if(CMAKE_CROSSCOMPILING)
  message(STATUS "NUMERIC_RUNTIME=NOT_VERIFIED_CROSS_COMPILING")
  return()
endif()
if(CKD_ADD_GLOBAL)
  check_numeric_runtime(CKD_GLOBAL_BOUNDARIES [[
#include <stdckdint.h>
#include <limits>
int main() {
    constexpr auto high = std::numeric_limits<int>::max();
    constexpr auto low = std::numeric_limits<int>::lowest();
    int result{};
    if (ckd_add(&result, 1, 2) || result != 3) return 1;
    if (!ckd_add(&result, high, 1)) return 2;
    if (ckd_sub(&result, 3, 2) || result != 1) return 3;
    if (!ckd_sub(&result, low, 1)) return 4;
    if (ckd_mul(&result, -2, 3) || result != -6) return 5;
    if (!ckd_mul(&result, high, 2)) return 6;
    return 0;
}
]])
endif()
if(SAT_ADD_LEGACY)
  check_numeric_runtime(SAT_LEGACY_BOUNDARIES [[
#include <numeric>
#include <limits>
int main() {
    constexpr auto high = std::numeric_limits<int>::max();
    constexpr auto low = std::numeric_limits<int>::lowest();
    return std::add_sat(high, 1) != high ||
           std::sub_sat(low, 1) != low ||
           std::mul_sat(high, 2) != high ||
           std::div_sat(low, -1) != high ||
           std::saturate_cast<unsigned>(-1) != 0u;
}
]])
endif()
if(SAT_ADD_NEW)
  check_numeric_runtime(SAT_NEW_BOUNDARIES [[
#include <numeric>
#include <limits>
int main() {
    constexpr auto high = std::numeric_limits<int>::max();
    constexpr auto low = std::numeric_limits<int>::lowest();
    return std::saturating_add(high, 1) != high ||
           std::saturating_sub(low, 1) != low ||
           std::saturating_mul(high, 2) != high ||
           std::saturating_div(low, -1) != high ||
           std::saturating_cast<unsigned>(-1) != 0u;
}
]])
endif()
