cmake_minimum_required(VERSION 3.20)
project(CompressX VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(COMPRESSX_ENABLE_ZIP "Enable extract-only ZIP support via minizip-ng" OFF)

# Core static library (NO Qt dependency)
add_library(compressx_core STATIC
    src/core/version.cpp
    src/core/file_analyzer.cpp
    src/core/adaptive_selector.cpp
    src/algorithms/store.cpp
    src/algorithms/rle.cpp
    src/algorithms/huffman.cpp
    src/algorithms/lz77.cpp
    src/integrity/crc32.cpp
    src/integrity/reed_solomon.cpp
    src/integrity/recovery_manager.cpp
    src/filesystem/path_utils.cpp
    src/filesystem/dir_walker.cpp
    src/archive/archive_writer.cpp
    src/archive/archive_reader.cpp
    src/performance/metrics.cpp
)

target_include_directories(compressx_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# CLI executable
add_executable(cx_cli
    cli/main.cpp
)

target_link_libraries(cx_cli
    PRIVATE
        compressx_core
)

# Testing with GoogleTest via FetchContent
enable_testing()
include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

set(COMPRESSX_TEST_SOURCES
    tests/test_smoke.cpp
    tests/test_dsa.cpp
    tests/test_algorithms.cpp
    tests/test_archive.cpp
    tests/test_adaptive.cpp
    tests/test_recovery.cpp
)

if(COMPRESSX_ENABLE_ZIP)
    # Separate ZIP (extract-only) compatibility module via minizip-ng (NOT linked into compressx_core)
    set(MZ_COMPAT OFF CACHE BOOL "" FORCE)
    set(MZ_BZIP2 OFF CACHE BOOL "" FORCE)
    set(MZ_LZMA OFF CACHE BOOL "" FORCE)
    set(MZ_ZSTD OFF CACHE BOOL "" FORCE)
    set(MZ_OPENSSL OFF CACHE BOOL "" FORCE)
    set(MZ_LIBCOMP OFF CACHE BOOL "" FORCE)
    set(MZ_FETCH_LIBS ON CACHE BOOL "" FORCE)

    FetchContent_Declare(
        minizip_ng
        URL https://github.com/zlib-ng/minizip-ng/archive/refs/tags/4.0.7.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(minizip_ng)

    add_library(compressx_zip_compat STATIC
        src/zip_compat/zip_extractor.cpp
    )

    target_include_directories(compressx_zip_compat
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/src
    )

    target_link_libraries(compressx_zip_compat
        PUBLIC
            compressx_core
        PRIVATE
            MINIZIP::minizip
    )

    list(APPEND COMPRESSX_TEST_SOURCES tests/test_zip_compat.cpp)
endif()

add_executable(compressx_tests ${COMPRESSX_TEST_SOURCES})

target_link_libraries(compressx_tests
    PRIVATE
        compressx_core
        GTest::gtest_main
)
if(COMPRESSX_ENABLE_ZIP)
    target_link_libraries(compressx_tests PRIVATE compressx_zip_compat)
endif()

include(GoogleTest)
gtest_discover_tests(compressx_tests)

# Optional Qt 6 GUI (compressx_core remains Qt-free)
find_package(Qt6 COMPONENTS Widgets QUIET)
if(Qt6_FOUND)
    set(CMAKE_AUTOMOC ON)
    add_executable(compressx_gui WIN32
        gui/main.cpp
        gui/main_window.cpp
        gui/main_window.hpp
        gui/compression_dialog.cpp
        gui/compression_dialog.hpp
        gui/archive_browser.cpp
        gui/archive_browser.hpp
        gui/analytics_dashboard.cpp
        gui/analytics_dashboard.hpp
        gui/worker.cpp
        gui/worker.hpp
    )
    target_include_directories(compressx_gui
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}
    )
    target_link_libraries(compressx_gui
        PRIVATE
            compressx_core
            Qt6::Widgets
    )
    if(COMPRESSX_ENABLE_ZIP)
        target_link_libraries(compressx_gui PRIVATE compressx_zip_compat)
        target_compile_definitions(compressx_gui PRIVATE COMPRESSX_ENABLE_ZIP)
    endif()
endif()
