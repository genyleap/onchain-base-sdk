cmake_minimum_required(VERSION 4.5)
project(OnchainPublicCatalogConsumer LANGUAGES CXX)

option(ONCHAIN_RUN_LIVE_CATALOGS "Opt in to bounded public read-only service GETs" OFF)
find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS ReadHttps)
if(TARGET OnchainBaseSdk::Wss OR TARGET ethash::keccak OR TARGET libsecp256k1::secp256k1)
    message(FATAL_ERROR "Public catalog consumer unexpectedly loaded unrelated providers.")
endif()
add_executable(public_catalog_smoke smoke.cpp)
target_link_libraries(public_catalog_smoke PRIVATE OnchainBaseSdk::ReadHttps)
set_target_properties(public_catalog_smoke PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
enable_testing()
if(ONCHAIN_RUN_LIVE_CATALOGS)
    foreach(service IN ITEMS earn stocks earn-detail stocks-protocol stocks-prospectuses stocks-actions
            stocks-nav stocks-supply stocks-metadata stocks-icon stocks-prospectus
            stocks-page stocks-action-detail stocks-sequence stocks-action-sequence
            stocks-session stocks-action-session)
        add_test(NAME public-catalog.${service} COMMAND public_catalog_smoke ${service})
        set_tests_properties(public-catalog.${service} PROPERTIES TIMEOUT 45 LABELS "live;read-only")
    endforeach()
endif()
