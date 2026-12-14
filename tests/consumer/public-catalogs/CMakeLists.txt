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

# Fixed documentation-example wallet only; no credentials, balances in logs or writes.
option(ONCHAIN_RUN_LIVE_EARN_POSITIONS "Enable public documented Earn position GETs" OFF)
if(ONCHAIN_RUN_LIVE_EARN_POSITIONS)
    foreach(service IN ITEMS earn-positions earn-position-morpho earn-position-upshift earn-earnings earn-redemption)
        add_test(NAME public-catalog.${service} COMMAND public_catalog_smoke ${service})
        set_tests_properties(public-catalog.${service} PROPERTIES TIMEOUT 45 LABELS "live;read-only")
    endforeach()
endif()

# Separately opt in to one fixed public onchain vault, not a wallet or trading path.
option(ONCHAIN_RUN_LIVE_EARN_VAULT "Enable public read-only Base vault qualification" OFF)
if(ONCHAIN_RUN_LIVE_EARN_VAULT)
    find_package(OnchainBaseSdk 0.1.0 EXACT CONFIG REQUIRED COMPONENTS EarnRpc Https)
    add_executable(public_earn_vault_smoke earn_vault.cpp)
    target_link_libraries(public_earn_vault_smoke PRIVATE OnchainBaseSdk::EarnRpc OnchainBaseSdk::Https)
    set_target_properties(public_earn_vault_smoke PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
    target_compile_options(public_earn_vault_smoke PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    add_test(NAME public-catalog.earn-vault-onchain COMMAND public_earn_vault_smoke --live)
    add_test(NAME public-catalog.earn-vault-comparison COMMAND public_earn_vault_smoke --comparison)
    add_test(NAME public-catalog.earn-queue-comparison COMMAND public_earn_vault_smoke --queue-comparison)
    set_tests_properties(public-catalog.earn-vault-onchain public-catalog.earn-vault-comparison
        public-catalog.earn-queue-comparison
        PROPERTIES TIMEOUT 60 LABELS "live;read-only")
endif()

include("${CMAKE_CURRENT_LIST_DIR}/../live-trust.cmake")
