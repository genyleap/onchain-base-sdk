# Apply an explicitly selected CA bundle only to opt-in public live tests.
# SSL_CERT_FILE is an OpenSSL default trust-file override, not a pinning
# or exclusive-trust policy. Preserve peer and hostname verification.
set(ONCHAIN_LIVE_CA_FILE "" CACHE FILEPATH
    "Optional explicit CA bundle for public live TLS tests")

if(ONCHAIN_LIVE_CA_FILE)
    file(REAL_PATH "${ONCHAIN_LIVE_CA_FILE}" _onchain_live_ca
        BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
    if(NOT EXISTS "${_onchain_live_ca}" OR IS_DIRECTORY "${_onchain_live_ca}" OR
       "${_onchain_live_ca}" MATCHES "[;\n\r]")
        message(FATAL_ERROR "ONCHAIN_LIVE_CA_FILE must identify an existing CA bundle file.")
    endif()
    get_property(_onchain_live_tests DIRECTORY PROPERTY TESTS)
    foreach(_onchain_live_test IN LISTS _onchain_live_tests)
        get_property(_onchain_live_labels TEST "${_onchain_live_test}" PROPERTY LABELS)
        if("live" IN_LIST _onchain_live_labels)
            set_property(TEST "${_onchain_live_test}" APPEND PROPERTY ENVIRONMENT
                "SSL_CERT_FILE=${_onchain_live_ca}")
        endif()
    endforeach()
    unset(_onchain_live_ca)
    unset(_onchain_live_tests)
    unset(_onchain_live_test)
    unset(_onchain_live_labels)
endif()
