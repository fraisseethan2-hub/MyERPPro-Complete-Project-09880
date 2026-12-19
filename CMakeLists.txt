cmake_minimum_required(VERSION 3.24)
project(MyERPPro VERSION 1.0.0 LANGUAGES C CXX)

if(NOT WIN32)
    message(FATAL_ERROR "My ERP Pro cible exclusivement Windows (Win32 API / Direct2D / DirectWrite / MSVC). Utilisez GitHub Actions (windows-latest).")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Force UTF-8 source & execution charset on MSVC and clean runtime /MD
if(MSVC)
    add_compile_options(/utf-8 /W3 /EHsc /permissive- /Zc:__cplusplus)
    add_compile_definitions(
        UNICODE
        _UNICODE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        _CRT_SECURE_NO_WARNINGS
    )
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
endif()

# Place all binaries and DLLs in the same output folder for direct execution & MSI packaging
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

foreach(CFG DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
    string(TOUPPER ${CFG} CFG_U)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${CFG_U} ${CMAKE_BINARY_DIR}/bin)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${CFG_U} ${CMAKE_BINARY_DIR}/bin)
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${CFG_U} ${CMAKE_BINARY_DIR}/lib)
endforeach()

include(FetchContent)

# 1. SQLite3 amalgamation (compiled as static library with FTS5 + foreign keys enabled)
FetchContent_Declare(
    sqlite3_amalgamation
    URL https://www.sqlite.org/2024/sqlite-amalgamation-3470200.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(sqlite3_amalgamation)

add_library(sqlite3 STATIC
    ${sqlite3_amalgamation_SOURCE_DIR}/sqlite3.c
)
target_include_directories(sqlite3 PUBLIC ${sqlite3_amalgamation_SOURCE_DIR})
target_compile_definitions(sqlite3 PUBLIC
    SQLITE_THREADSAFE=1
    SQLITE_ENABLE_FTS5
    SQLITE_ENABLE_JSON1
    SQLITE_DEFAULT_FOREIGN_KEYS=1
    SQLITE_ENABLE_BACKUP
)
set_target_properties(sqlite3 PROPERTIES POSITION_INDEPENDENT_CODE ON)

# 2. nlohmann/json (header-only)
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

# Helper module
include(${CMAKE_SOURCE_DIR}/cmake/ModuleHelpers.cmake)

# Sub-projects (strict dependency DAG)
add_subdirectory(MyERPPro.Core)
add_subdirectory(MyERPPro.Security)
add_subdirectory(MyERPPro.Data)
add_subdirectory(MyERPPro.Inventory)
add_subdirectory(MyERPPro.Sales)
add_subdirectory(MyERPPro.Accounting)
add_subdirectory(MyERPPro.HR)
add_subdirectory(MyERPPro.Business)
add_subdirectory(MyERPPro.Reporting)
add_subdirectory(MyERPPro.UI)
add_subdirectory(MyERPPro.App)

# Tests
enable_testing()
add_subdirectory(MyERPPro.Tests)

# Copy runtime resources beside binaries
add_custom_target(CopyRuntimeAssets ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/bin/Resources
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/bin/Languages
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_SOURCE_DIR}/Configuration.json ${CMAKE_BINARY_DIR}/bin/Configuration.json
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/Resources ${CMAKE_BINARY_DIR}/bin/Resources
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/Languages ${CMAKE_BINARY_DIR}/bin/Languages
    COMMENT "Copie des ressources et de la configuration d'exécution"
)
add_dependencies(MyERPPro.App CopyRuntimeAssets)

# Install rules (used by MSI staging script)
install(TARGETS
    MyERPPro.App
    MyERPPro.Core
    MyERPPro.Security
    MyERPPro.Data
    MyERPPro.Inventory
    MyERPPro.Sales
    MyERPPro.Accounting
    MyERPPro.HR
    MyERPPro.Business
    MyERPPro.Reporting
    MyERPPro.UI
    RUNTIME DESTINATION .
    LIBRARY DESTINATION .
)
install(FILES Configuration.json DESTINATION .)
install(DIRECTORY Resources/ DESTINATION Resources)
install(DIRECTORY Languages/ DESTINATION Languages)
