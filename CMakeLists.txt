
cmake_minimum_required(VERSION 3.16)

project(GX VERSION 0.5 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(SQLite3 REQUIRED)

if(WIN32)
    set(GX_WEBVIEW src/WebViewManager.cpp)
    set(GX_CRYPTO src/EncryptionManager.cpp)
    set(GX_CRYPTO_LIB bcrypt)
    set(GX_PLATFORM_LIBS rpcrt4 ole32 uuid)
    set(WEBVIEW2_SDK_INCLUDE "" CACHE PATH "WebView2 SDK include directory")
else()
    find_package(Qt6 REQUIRED COMPONENTS WebEngineWidgets WebChannel)
    find_package(OpenSSL REQUIRED)
    set(GX_WEBVIEW src/LinuxWebView.cpp)
    set(GX_CRYPTO src/EncryptionManagerLinux.cpp)
    set(GX_CRYPTO_LIB OpenSSL::Crypto)
    set(GX_PLATFORM_LIBS Qt6::WebEngineWidgets Qt6::WebChannel)
endif()

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC_SEARCH_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/UI_Forms")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ========================================
# Main GX Application
# ========================================

add_executable(GX
    src/main.cpp
    ${GX_WEBVIEW}
    src/PasswordManager.cpp
    src/GXRecordManager.cpp
    src/UUIDGenerator.cpp
    ${GX_CRYPTO}
)

target_include_directories(GX PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(GX PRIVATE
    Qt6::Widgets
    SQLite::SQLite3
    ${GX_PLATFORM_LIBS}
    ${GX_CRYPTO_LIB}
)

if(WIN32)
    target_compile_definitions(GX PRIVATE NOMINMAX)
endif()

if(WIN32 AND WEBVIEW2_SDK_INCLUDE)
    target_include_directories(GX PRIVATE "${WEBVIEW2_SDK_INCLUDE}")
endif()

# ========================================
# SQLite Test
# ========================================

add_executable(SQLiteTest
    src/SQLiteTest.cpp
)

target_link_libraries(SQLiteTest PRIVATE
    SQLite::SQLite3
)

# ========================================
# UUID Test
# ========================================

add_executable(UUIDTest
    src/UUIDTest.cpp
    src/UUIDGenerator.cpp
)

target_include_directories(UUIDTest PRIVATE include)

target_link_libraries(UUIDTest PRIVATE
    Qt6::Core
    $<$<PLATFORM_ID:Windows>:rpcrt4>
)

# ========================================
# Encryption Test - Days 16 to 18
# ========================================

add_executable(gx_encryption_test
    tests/encryption_test.cpp
    ${GX_CRYPTO}
)

target_include_directories(gx_encryption_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(gx_encryption_test PRIVATE
    ${GX_CRYPTO_LIB}
)

# ========================================
# CTest
# ========================================

if(WIN32)
    target_compile_definitions(gx_encryption_test PRIVATE NOMINMAX)
endif()

enable_testing()

add_test(
    NAME GXEncryptionTest
    COMMAND gx_encryption_test
)
