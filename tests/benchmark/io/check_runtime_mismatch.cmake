execute_process(
    COMMAND "${PROBE}" "${CA}" "${CRYPTO}" "${SSL}" "${KECCAK}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE errors
    TIMEOUT 20)
if(NOT result STREQUAL "3" OR NOT output MATCHES "OpenSSL runtime selection mismatch")
    message(FATAL_ERROR "Expected explicit runtime selection mismatch: ${result}: ${output} ${errors}")
endif()
message(STATUS "Explicit OpenSSL runtime selection mismatch rejected")
