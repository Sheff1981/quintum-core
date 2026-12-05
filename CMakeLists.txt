cmake_minimum_required(VERSION 3.25)

project(quintum_core
    VERSION 0.0.3
    DESCRIPTION "QUINTUM Core"
    LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
find_package(Threads REQUIRED)

option(
    QUINTUM_BUILD_GUI
    "Build the Qt 6 desktop wallet"
    OFF
)

option(
    QUINTUM_ENABLE_NAT_MAPPING
    "Build UPnP/NAT-PMP automatic inbound port mapping"
    ON
)

if(ANDROID)
    # Android applications are normally behind carrier/Wi-Fi NAT and the
    # desktop router-mapping dependencies are not part of the mobile core.
    # Outbound P2P remains fully enabled.
    set(QUINTUM_ENABLE_NAT_MAPPING OFF CACHE BOOL "" FORCE)
endif()

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SECP256K1_INSTALL OFF CACHE BOOL "" FORCE)
set(SECP256K1_BUILD_BENCHMARK OFF CACHE BOOL "" FORCE)
set(SECP256K1_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SECP256K1_BUILD_EXHAUSTIVE_TESTS OFF CACHE BOOL "" FORCE)
set(SECP256K1_BUILD_CTIME_TESTS OFF CACHE BOOL "" FORCE)
set(SECP256K1_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SECP256K1_ENABLE_MODULE_ECDH OFF CACHE BOOL "" FORCE)
set(SECP256K1_ENABLE_MODULE_RECOVERY OFF CACHE BOOL "" FORCE)
set(SECP256K1_ENABLE_MODULE_EXTRAKEYS OFF CACHE BOOL "" FORCE)
set(SECP256K1_ENABLE_MODULE_SCHNORRSIG OFF CACHE BOOL "" FORCE)
set(SECP256K1_ENABLE_MODULE_MUSIG OFF CACHE BOOL "" FORCE)
set(SECP256K1_ENABLE_MODULE_ELLSWIFT ON CACHE BOOL "" FORCE)
set(SECP256K1_ENABLE_MODULE_SILENTPAYMENTS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    secp256k1
    URL https://github.com/bitcoin-core/secp256k1/releases/download/v0.8.0/libsecp256k1-0.8.0.tar.gz
    URL_HASH SHA256=dd685546f9e717b9adde329acd5a4cd8083d40f710fdb0a603ee5a83f908132b
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(secp256k1)

FetchContent_Declare(
    nlohmann_json_source
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG 55f93686c01528224f448c19128836e7df245f72
    GIT_SHALLOW FALSE
)
FetchContent_GetProperties(nlohmann_json_source)
if(NOT nlohmann_json_source_POPULATED)
    FetchContent_Populate(nlohmann_json_source)
endif()

FetchContent_Declare(
    cpp_httplib_source
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG 4f3f9ef19be83ae97a5d9a059432dc00e445b7ab
    GIT_SHALLOW FALSE
)
FetchContent_GetProperties(cpp_httplib_source)
if(NOT cpp_httplib_source_POPULATED)
    FetchContent_Populate(cpp_httplib_source)
endif()

FetchContent_Declare(
    monocypher_source
    URL https://github.com/LoupVaillant/Monocypher/releases/download/4.0.3/monocypher-4.0.3.tar.gz
    URL_HASH SHA256=8cc9bc341a66249016db9bd70e9142d8d0aef9945973744b1ac05dbc55d8ee66
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(monocypher_source)

# Network reachability dependencies. Desktop/server builds pin exact
# upstream commits. Android uses a no-op mapper because mobile clients are
# outbound peers and Android does not expose the desktop router APIs.
if(QUINTUM_ENABLE_NAT_MAPPING)
    # discovery/mapping behavior cannot change between builds.
    FetchContent_Declare(
        miniupnpc_source
        GIT_REPOSITORY https://github.com/miniupnp/miniupnp.git
        GIT_TAG 8f13b7a5843f5270db684099c0a083f98869636a
        GIT_SHALLOW FALSE
    )
    FetchContent_GetProperties(miniupnpc_source)
    if(NOT miniupnpc_source_POPULATED)
        FetchContent_Populate(miniupnpc_source)
        set(UPNPC_BUILD_STATIC ON CACHE BOOL "" FORCE)
        set(UPNPC_BUILD_SHARED OFF CACHE BOOL "" FORCE)
        set(UPNPC_BUILD_TESTS OFF CACHE BOOL "" FORCE)
        set(UPNPC_BUILD_SAMPLE OFF CACHE BOOL "" FORCE)
        set(UPNPC_NO_INSTALL ON CACHE BOOL "" FORCE)
        add_subdirectory(
            ${miniupnpc_source_SOURCE_DIR}/miniupnpc
            ${miniupnpc_source_BINARY_DIR}
            EXCLUDE_FROM_ALL
        )
    endif()
    
    FetchContent_Declare(
        libnatpmp_source
        GIT_REPOSITORY https://github.com/miniupnp/libnatpmp.git
        GIT_TAG 134fc89e2781e154e40042641f4d8bcbe42579f1
        GIT_SHALLOW FALSE
    )
    FetchContent_GetProperties(libnatpmp_source)
    if(NOT libnatpmp_source_POPULATED)
        FetchContent_Populate(libnatpmp_source)
    endif()
    
    set(QUINTUM_NATPMP_SOURCES
        ${libnatpmp_source_SOURCE_DIR}/natpmp.c
        ${libnatpmp_source_SOURCE_DIR}/getgateway.c
    )
    if(WIN32)
        list(APPEND QUINTUM_NATPMP_SOURCES
            ${libnatpmp_source_SOURCE_DIR}/wingettimeofday.c
        )
    endif()
    set(
        QUINTUM_NATPMP_INCLUDE_DIR
        "${CMAKE_CURRENT_BINARY_DIR}/generated/libnatpmp"
    )
    file(MAKE_DIRECTORY "${QUINTUM_NATPMP_INCLUDE_DIR}")
    configure_file(
        "${libnatpmp_source_SOURCE_DIR}/natpmp.h"
        "${QUINTUM_NATPMP_INCLUDE_DIR}/natpmp.h"
        COPYONLY
    )
    configure_file(
        "${libnatpmp_source_SOURCE_DIR}/natpmp_declspec.h"
        "${QUINTUM_NATPMP_INCLUDE_DIR}/natpmp_declspec.h"
        COPYONLY
    )
    
    add_library(quintum_natpmp STATIC ${QUINTUM_NATPMP_SOURCES})
    target_include_directories(
        quintum_natpmp
        PUBLIC "${QUINTUM_NATPMP_INCLUDE_DIR}"
    )
    target_compile_definitions(
        quintum_natpmp
        PUBLIC NATPMP_STATICLIB
        PRIVATE ENABLE_STRNATPMPERR
    )
    if(WIN32)
        target_link_libraries(
            quintum_natpmp
            PUBLIC ws2_32 iphlpapi
        )
    endif()

    add_library(quintum_nat_mapping STATIC src/net/nat_mapping.cpp)
    target_include_directories(quintum_nat_mapping PUBLIC src)
    target_link_libraries(
        quintum_nat_mapping
        PUBLIC libminiupnpc-static quintum_natpmp
    )
else()
    add_library(quintum_nat_mapping STATIC
        src/net/nat_mapping_stub.cpp
    )
    target_include_directories(quintum_nat_mapping PUBLIC src)
endif()

# Consensus-critical RandomX dependency. Pin the exact upstream v2.0.1
# commit so a later tag move or upstream change cannot silently alter PoW.
FetchContent_Declare(
    randomx_source
    GIT_REPOSITORY https://github.com/tevador/RandomX.git
    GIT_TAG aaafe71322df6602c21a5c72937ac284724ae561
    GIT_SHALLOW FALSE
)
FetchContent_GetProperties(randomx_source)
if(NOT randomx_source_POPULATED)
    FetchContent_Populate(randomx_source)
    add_subdirectory(
        ${randomx_source_SOURCE_DIR}
        ${randomx_source_BINARY_DIR}
        EXCLUDE_FROM_ALL
    )
endif()
target_include_directories(
    randomx
    PUBLIC ${randomx_source_SOURCE_DIR}/src
)

add_library(monocypher STATIC
    ${monocypher_source_SOURCE_DIR}/src/monocypher.c
    ${monocypher_source_SOURCE_DIR}/src/optional/monocypher-ed25519.c
)
target_include_directories(monocypher PUBLIC
    ${monocypher_source_SOURCE_DIR}/src
    ${monocypher_source_SOURCE_DIR}/src/optional
)

function(quintum_strict_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endfunction()

function(quintum_test_assertions target)
    # Release builds normally define NDEBUG and disable assert().
    # Consensus tests must execute their assertions on every CI platform.
    if(MSVC)
        target_compile_options(${target} PRIVATE /UNDEBUG)
    else()
        target_compile_options(${target} PRIVATE -UNDEBUG)
    endif()
endfunction()


option(
    QUINTUM_ENABLE_SANITIZERS
    "Enable AddressSanitizer and UndefinedBehaviorSanitizer"
    OFF
)

if(QUINTUM_ENABLE_SANITIZERS)
    if(MSVC)
        message(FATAL_ERROR
            "QUINTUM_ENABLE_SANITIZERS is currently supported on Clang/GCC CI")
    endif()

    add_compile_options(
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
    )
    add_link_options(
        -fsanitize=address,undefined
    )
endif()

add_library(quintum_core STATIC
    src/crypto/sha256.cpp
    src/crypto/secp256k1.cpp
    src/crypto/random.cpp
    src/crypto/randomx.cpp
    src/consensus/tx_auth.cpp
    src/primitives/transaction.cpp
    src/chain/utxo.cpp
    src/primitives/block.cpp
    src/consensus/pow.cpp
    src/consensus/chainparams.cpp
    src/consensus/difficulty.cpp
    src/consensus/deployment.cpp
    src/consensus/randomx_seed.cpp
    src/consensus/genesis.cpp
    src/consensus/block_limits.cpp
    src/consensus/time.cpp
    src/consensus/monetary.cpp
    src/chain/chainstate.cpp
    src/chain/storage.cpp
    src/mining/block_template.cpp
    src/node/node.cpp
    src/node/mempool.cpp
    src/policy/fees.cpp
    src/net/protocol.cpp
    src/net/v2_transport.cpp
    src/net/socks5.cpp
    src/net/dandelion.cpp
    src/net/peer.cpp
    src/net/address.cpp
    src/net/discovery.cpp
    src/net/diagnostics.cpp
    src/net/sync.cpp
    src/net/compact_block.cpp
    src/net/relay.cpp
    src/net/runtime.cpp
    src/rpc/rpc.cpp
    src/rpc/server.cpp
    src/wallet/address.cpp
    src/wallet/mnemonic.cpp
    src/wallet/metadata.cpp
    src/wallet/file_security.cpp
    src/wallet/secure.cpp
    src/wallet/fee_policy.cpp
    src/wallet/index.cpp
    src/wallet/wallet.cpp
)
target_compile_features(quintum_core PUBLIC cxx_std_23)
target_include_directories(
    quintum_core
    PUBLIC
        src
        ${nlohmann_json_source_SOURCE_DIR}/single_include
        ${cpp_httplib_source_SOURCE_DIR}
)
target_link_libraries(
    quintum_core
    PUBLIC
        secp256k1
        monocypher
        randomx
        Threads::Threads
        quintum_nat_mapping
)
if(WIN32)
    target_link_libraries(quintum_core PUBLIC ws2_32 bcrypt advapi32)
endif()
option(QUINTUM_ENABLE_ML_DSA "Experimental ML-DSA-65 backend" OFF)
if(QUINTUM_ENABLE_ML_DSA)
    set(OQS_BUILD_ONLY_LIB ON CACHE BOOL "" FORCE)
    set(OQS_USE_OPENSSL OFF CACHE BOOL "" FORCE)
    set(OQS_MINIMAL_BUILD "SIG_ml_dsa_65" CACHE STRING "" FORCE)
    FetchContent_Declare(
        liboqs
        GIT_REPOSITORY https://github.com/open-quantum-safe/liboqs.git
        GIT_TAG 94b421ebb82405c843dba4e9aa521a56ee5a333d
        GIT_SHALLOW FALSE
    )
    FetchContent_MakeAvailable(liboqs)
    target_include_directories(quintum_core SYSTEM PUBLIC "${liboqs_BINARY_DIR}/include")
    target_link_libraries(quintum_core PUBLIC oqs)
    target_compile_definitions(quintum_core PUBLIC QUINTUM_ENABLE_ML_DSA=1)
endif()
quintum_strict_warnings(quintum_core)

add_executable(quintumd
    src/main.cpp
)
target_link_libraries(quintumd PRIVATE quintum_core)
quintum_strict_warnings(quintumd)

if(ANDROID)
    # Static dependencies linked into the JNI shared library must be PIC on ARM64.
    set_target_properties(quintum_core monocypher randomx PROPERTIES POSITION_INDEPENDENT_CODE ON)
    add_library(quintum_android SHARED
        src/android/native_bridge.cpp
    )
    target_link_libraries(
        quintum_android
        PRIVATE quintum_core log
    )
    target_include_directories(
        quintum_android
        PRIVATE src
    )
    quintum_strict_warnings(quintum_android)
endif()


if(QUINTUM_BUILD_GUI)
    find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets)
    qt_standard_project_setup()
    set(CMAKE_AUTORCC ON)

    qt_add_executable(
        quintum_qt
        MANUAL_FINALIZATION
        src/qt/main.cpp
        src/qt/mainwindow.cpp
        src/qt/mainwindow.hpp
        src/qt/resources.qrc
    )

    target_link_libraries(
        quintum_qt
        PRIVATE
            quintum_core
            Threads::Threads
            Qt6::Widgets
    )

    quintum_strict_warnings(quintum_qt)

    set_target_properties(
        quintum_qt
        PROPERTIES
            OUTPUT_NAME "QUINTUM"
            WIN32_EXECUTABLE ON
            MACOSX_BUNDLE ON
    )

    qt_finalize_executable(quintum_qt)
endif()

enable_testing()

add_executable(quintum_tests
    tests/foundation_tests.cpp
)
target_link_libraries(quintum_tests PRIVATE quintum_core)
quintum_strict_warnings(quintum_tests)
quintum_test_assertions(quintum_tests)

add_test(NAME foundation COMMAND quintum_tests)

add_executable(quintum_tx_tests
    tests/transaction_tests.cpp
)
target_link_libraries(quintum_tx_tests PRIVATE quintum_core)
quintum_strict_warnings(quintum_tx_tests)
quintum_test_assertions(quintum_tx_tests)

add_test(NAME transaction COMMAND quintum_tx_tests)

add_executable(quintum_utxo_tests
    tests/utxo_tests.cpp
)
target_link_libraries(quintum_utxo_tests PRIVATE quintum_core)
quintum_strict_warnings(quintum_utxo_tests)
quintum_test_assertions(quintum_utxo_tests)

add_test(NAME utxo COMMAND quintum_utxo_tests)

add_executable(quintum_block_tests
    tests/block_tests.cpp
)
target_link_libraries(quintum_block_tests PRIVATE quintum_core)
quintum_strict_warnings(quintum_block_tests)
quintum_test_assertions(quintum_block_tests)

add_test(NAME block COMMAND quintum_block_tests)

add_executable(quintum_pow_tests
    tests/pow_tests.cpp
)
target_link_libraries(quintum_pow_tests PRIVATE quintum_core)
quintum_strict_warnings(quintum_pow_tests)
quintum_test_assertions(quintum_pow_tests)

add_test(NAME pow COMMAND quintum_pow_tests)

add_executable(quintum_randomx_tests
    tests/randomx_tests.cpp
)
target_link_libraries(
    quintum_randomx_tests
    PRIVATE quintum_core
)
quintum_strict_warnings(quintum_randomx_tests)
quintum_test_assertions(quintum_randomx_tests)

add_test(NAME randomx COMMAND quintum_randomx_tests)

add_executable(quintum_randomx_seed_tests
    tests/randomx_seed_tests.cpp
)
target_link_libraries(
    quintum_randomx_seed_tests
    PRIVATE quintum_core
)
quintum_strict_warnings(quintum_randomx_seed_tests)
quintum_test_assertions(quintum_randomx_seed_tests)

add_test(NAME randomx_seed COMMAND quintum_randomx_seed_tests)

add_executable(quintum_randomx_chain_tests
    tests/randomx_chain_tests.cpp
)
target_link_libraries(
    quintum_randomx_chain_tests
    PRIVATE quintum_core
)
quintum_strict_warnings(quintum_randomx_chain_tests)
quintum_test_assertions(quintum_randomx_chain_tests)

add_test(NAME randomx_chain COMMAND quintum_randomx_chain_tests)

add_executable(quintum_randomx_network_tests
    tests/randomx_network_tests.cpp
)
target_link_libraries(
    quintum_randomx_network_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(
    quintum_randomx_network_tests
)
quintum_test_assertions(
    quintum_randomx_network_tests
)

add_test(
    NAME randomx_network
    COMMAND quintum_randomx_network_tests
)

add_executable(quintum_monetary_tests
    tests/monetary_tests.cpp
)
target_link_libraries(quintum_monetary_tests PRIVATE quintum_core)
quintum_strict_warnings(quintum_monetary_tests)
quintum_test_assertions(quintum_monetary_tests)

add_test(NAME monetary COMMAND quintum_monetary_tests)

add_executable(quintum_crypto_tests
    tests/crypto_tests.cpp
)
target_link_libraries(quintum_crypto_tests PRIVATE quintum_core)
quintum_strict_warnings(quintum_crypto_tests)
quintum_test_assertions(quintum_crypto_tests)

add_test(NAME crypto COMMAND quintum_crypto_tests)

add_executable(quintum_tx_auth_tests
    tests/tx_auth_tests.cpp
)
target_link_libraries(quintum_tx_auth_tests PRIVATE quintum_core)
quintum_strict_warnings(quintum_tx_auth_tests)
quintum_test_assertions(quintum_tx_auth_tests)

add_test(NAME tx_auth COMMAND quintum_tx_auth_tests)

add_executable(quintum_difficulty_tests
    tests/difficulty_tests.cpp
)
target_link_libraries(quintum_difficulty_tests PRIVATE quintum_core)
quintum_strict_warnings(quintum_difficulty_tests)
quintum_test_assertions(quintum_difficulty_tests)

add_test(NAME difficulty COMMAND quintum_difficulty_tests)

add_executable(quintum_deployment_tests
    tests/deployment_tests.cpp
)
target_link_libraries(
    quintum_deployment_tests
    PRIVATE quintum_core
)
quintum_strict_warnings(
    quintum_deployment_tests
)
quintum_test_assertions(
    quintum_deployment_tests
)

add_test(
    NAME deployment
    COMMAND quintum_deployment_tests
)

add_executable(quintum_timestamp_limits_tests
    tests/timestamp_limits_tests.cpp
)
target_link_libraries(quintum_timestamp_limits_tests PRIVATE quintum_core)
quintum_strict_warnings(quintum_timestamp_limits_tests)
quintum_test_assertions(quintum_timestamp_limits_tests)

add_test(NAME timestamp_limits COMMAND quintum_timestamp_limits_tests)

add_executable(quintum_genesis_tests
    tests/genesis_tests.cpp
)
target_link_libraries(quintum_genesis_tests PRIVATE quintum_core)
quintum_strict_warnings(quintum_genesis_tests)
quintum_test_assertions(quintum_genesis_tests)

add_test(NAME genesis COMMAND quintum_genesis_tests)

add_executable(quintum_chainstate_tests
    tests/chainstate_tests.cpp
)
target_link_libraries(quintum_chainstate_tests PRIVATE quintum_core)
quintum_strict_warnings(quintum_chainstate_tests)
quintum_test_assertions(quintum_chainstate_tests)

add_test(NAME chainstate COMMAND quintum_chainstate_tests)


add_executable(quintum_storage_tests
    tests/storage_tests.cpp
)
target_link_libraries(quintum_storage_tests PRIVATE quintum_core)
quintum_strict_warnings(quintum_storage_tests)
quintum_test_assertions(quintum_storage_tests)

add_test(NAME storage COMMAND quintum_storage_tests)

add_executable(quintum_node_runtime_tests
    tests/node_runtime_tests.cpp
)
target_link_libraries(quintum_node_runtime_tests PRIVATE quintum_core)
quintum_strict_warnings(quintum_node_runtime_tests)
quintum_test_assertions(quintum_node_runtime_tests)

add_test(NAME node_runtime COMMAND quintum_node_runtime_tests)

add_executable(quintum_v2_transport_tests
    tests/v2_transport_tests.cpp
)
target_link_libraries(
    quintum_v2_transport_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_v2_transport_tests)
quintum_test_assertions(quintum_v2_transport_tests)

add_test(NAME v2_transport COMMAND quintum_v2_transport_tests)

add_executable(quintum_p2p_tests
    tests/p2p_tests.cpp
)
target_link_libraries(
    quintum_p2p_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_p2p_tests)
quintum_test_assertions(quintum_p2p_tests)

add_test(NAME p2p COMMAND quintum_p2p_tests)

add_executable(quintum_socks5_tests
    tests/socks5_tests.cpp
)
target_link_libraries(
    quintum_socks5_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_socks5_tests)
quintum_test_assertions(quintum_socks5_tests)

add_test(NAME socks5 COMMAND quintum_socks5_tests)

add_executable(quintum_nat_mapping_tests
    tests/nat_mapping_tests.cpp
)
target_link_libraries(
    quintum_nat_mapping_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_nat_mapping_tests)
quintum_test_assertions(quintum_nat_mapping_tests)

add_test(NAME nat_mapping COMMAND quintum_nat_mapping_tests)

add_executable(quintum_dandelion_tests
    tests/dandelion_tests.cpp
)
target_link_libraries(
    quintum_dandelion_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_dandelion_tests)
quintum_test_assertions(quintum_dandelion_tests)

add_test(NAME dandelion COMMAND quintum_dandelion_tests)

add_executable(quintum_discovery_tests
    tests/discovery_tests.cpp
)
target_link_libraries(
    quintum_discovery_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_discovery_tests)
quintum_test_assertions(quintum_discovery_tests)

add_test(NAME discovery COMMAND quintum_discovery_tests)

add_executable(quintum_sync_tests
    tests/sync_tests.cpp
)
target_link_libraries(
    quintum_sync_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_sync_tests)
quintum_test_assertions(quintum_sync_tests)

add_test(NAME sync COMMAND quintum_sync_tests)

add_executable(quintum_relay_tests
    tests/relay_tests.cpp
)
target_link_libraries(
    quintum_relay_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_relay_tests)
quintum_test_assertions(quintum_relay_tests)

add_test(NAME relay COMMAND quintum_relay_tests)

add_executable(quintum_compact_block_tests
    tests/compact_block_tests.cpp
)
target_link_libraries(
    quintum_compact_block_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_compact_block_tests)
quintum_test_assertions(quintum_compact_block_tests)

add_test(NAME compact_block COMMAND quintum_compact_block_tests)

add_executable(quintum_network_runtime_tests
    tests/network_runtime_tests.cpp
)
target_link_libraries(
    quintum_network_runtime_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_network_runtime_tests)
quintum_test_assertions(quintum_network_runtime_tests)

add_test(NAME network_runtime COMMAND quintum_network_runtime_tests)

add_executable(quintum_rpc_tests
    tests/rpc_tests.cpp
)
target_link_libraries(
    quintum_rpc_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_rpc_tests)
quintum_test_assertions(quintum_rpc_tests)

add_test(NAME rpc COMMAND quintum_rpc_tests)


add_executable(quintum_wallet_tests
    tests/wallet_tests.cpp
)
target_link_libraries(
    quintum_wallet_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_wallet_tests)
quintum_test_assertions(quintum_wallet_tests)

add_test(NAME wallet COMMAND quintum_wallet_tests)

add_executable(quintum_stage22_wallet_tests
    tests/stage22_wallet_tests.cpp
)
target_link_libraries(
    quintum_stage22_wallet_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_stage22_wallet_tests)
quintum_test_assertions(quintum_stage22_wallet_tests)

add_test(NAME stage22_wallet COMMAND quintum_stage22_wallet_tests)

add_executable(quintum_stage23_recovery_tests
    tests/stage23_recovery_tests.cpp
)
target_link_libraries(
    quintum_stage23_recovery_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_stage23_recovery_tests)
quintum_test_assertions(quintum_stage23_recovery_tests)

add_test(NAME stage23_recovery COMMAND quintum_stage23_recovery_tests)

add_executable(quintum_stage24_fee_policy_tests
    tests/stage24_fee_policy_tests.cpp
)
target_link_libraries(
    quintum_stage24_fee_policy_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_stage24_fee_policy_tests)
quintum_test_assertions(quintum_stage24_fee_policy_tests)

add_test(NAME stage24_fee_policy COMMAND quintum_stage24_fee_policy_tests)

add_executable(quintum_stage25_desktop_wallet_tests
    tests/stage25_desktop_wallet_tests.cpp
)
target_link_libraries(
    quintum_stage25_desktop_wallet_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_stage25_desktop_wallet_tests)
quintum_test_assertions(quintum_stage25_desktop_wallet_tests)

add_test(NAME stage25_desktop_wallet COMMAND quintum_stage25_desktop_wallet_tests)

add_executable(quintum_stage27_desktop_operations_tests
    tests/stage27_desktop_operations_tests.cpp
)
target_link_libraries(
    quintum_stage27_desktop_operations_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_stage27_desktop_operations_tests)
quintum_test_assertions(quintum_stage27_desktop_operations_tests)

add_test(
    NAME stage27_desktop_operations
    COMMAND quintum_stage27_desktop_operations_tests
)

add_executable(quintum_stage28_release_hardening_tests
    tests/stage28_release_hardening_tests.cpp
)
target_link_libraries(
    quintum_stage28_release_hardening_tests
    PRIVATE quintum_core Threads::Threads
)
quintum_strict_warnings(quintum_stage28_release_hardening_tests)
quintum_test_assertions(quintum_stage28_release_hardening_tests)

add_test(
    NAME stage28_release_hardening
    COMMAND quintum_stage28_release_hardening_tests
)

# Read-only seed connectivity diagnostic; never creates node/wallet state.
if(NOT ANDROID)
    add_executable(quintum_android_p2p_probe tools/android_p2p_probe.cpp)
    target_link_libraries(quintum_android_p2p_probe PRIVATE quintum_core)
    quintum_strict_warnings(quintum_android_p2p_probe)
    add_executable(quintum_android_sync_probe tools/android_sync_probe.cpp)
    target_link_libraries(quintum_android_sync_probe PRIVATE quintum_core)
    quintum_strict_warnings(quintum_android_sync_probe)
endif()


# Local metadata persistence is independent of wallet/chain storage.
add_executable(quintum_diagnostics_tests tests/diagnostics_tests.cpp)
target_link_libraries(quintum_diagnostics_tests PRIVATE quintum_core)
quintum_strict_warnings(quintum_diagnostics_tests)
quintum_test_assertions(quintum_diagnostics_tests)
add_test(NAME diagnostics COMMAND quintum_diagnostics_tests)

add_executable(quintum_validation_worker_tests tests/validation_worker_tests.cpp)
target_link_libraries(quintum_validation_worker_tests PRIVATE quintum_core Threads::Threads)
quintum_strict_warnings(quintum_validation_worker_tests)
quintum_test_assertions(quintum_validation_worker_tests)
add_test(NAME validation_worker COMMAND quintum_validation_worker_tests)

add_executable(quintum_ml_dsa_tests tests/ml_dsa_tests.cpp)
target_link_libraries(quintum_ml_dsa_tests PRIVATE quintum_core)
quintum_strict_warnings(quintum_ml_dsa_tests)
quintum_test_assertions(quintum_ml_dsa_tests)
add_test(NAME ml_dsa COMMAND quintum_ml_dsa_tests)
