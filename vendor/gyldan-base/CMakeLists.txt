cmake_minimum_required(VERSION 3.25)

project(gyldan-base
    VERSION 0.1.0
    DESCRIPTION "The shared vocabulary of the gyldan repositories"
    LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(GYLDAN_BASE_BUILD_TESTS "Build the gyldan-base tests" ${PROJECT_IS_TOP_LEVEL})
option(GYLDAN_BASE_INSTALL "Generate the gyldan-base install rules" ${PROJECT_IS_TOP_LEVEL})
option(GYLDAN_BASE_FETCH_GOOGLETEST
    "Download the pinned GoogleTest release when no installed package is found (tests only)" OFF)

# C++23 with compiler extensions disabled, for everything this project
# compiles when it is the top-level project. A consumer's own settings are
# left alone.
if(PROJECT_IS_TOP_LEVEL)
    set(CMAKE_CXX_EXTENSIONS OFF)
endif()

# Platforms. Each directory under platforms/ supplies
# gyldan/base/detail/crc32c_hardware.h, the CRC-32C instructions for one
# compiler family and target (BASE-31). The build includes exactly one;
# whether the processor has the instructions is asked at run time. Any other
# compiler or target, and a build for several macOS architectures at once,
# uses platforms/software.
set(gyldan_base_crc32c_platform software)
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    if(CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "x64")
        set(gyldan_base_crc32c_platform x86_64-msvc)
    endif()
elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$"
       AND NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC"
       AND CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(target_processor ${CMAKE_SYSTEM_PROCESSOR})
    if(APPLE AND CMAKE_OSX_ARCHITECTURES)
        set(target_processor "${CMAKE_OSX_ARCHITECTURES}")
    endif()
    if(target_processor MATCHES "^(x86_64|AMD64|amd64)$")
        set(gyldan_base_crc32c_platform x86_64-gnu)
    elseif(target_processor MATCHES "^(aarch64|arm64)$" AND CMAKE_CXX_BYTE_ORDER STREQUAL "LITTLE_ENDIAN")
        if(CMAKE_SYSTEM_NAME MATCHES "^(Linux|Android)$")
            set(gyldan_base_crc32c_platform aarch64-linux)
        elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
            set(gyldan_base_crc32c_platform aarch64-darwin)
        endif()
    endif()
endif()
message(STATUS "gyldan-base CRC-32C instructions: ${gyldan_base_crc32c_platform}")

# The library: header-only (BASE-1, BASE-2). Beyond the standard library it
# uses only the compiler's CRC-32C intrinsics and, where the platform needs
# one, the query that says whether the processor has them.
add_library(gyldan_base INTERFACE)
add_library(gyldan::base ALIAS gyldan_base)
set_target_properties(gyldan_base PROPERTIES EXPORT_NAME base)
target_include_directories(gyldan_base INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/platforms/${gyldan_base_crc32c_platform}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(gyldan_base INTERFACE cxx_std_23)

if(GYLDAN_BASE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(GYLDAN_BASE_INSTALL)
    install(TARGETS gyldan_base EXPORT gyldan-base-targets)
    install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
    install(DIRECTORY platforms/${gyldan_base_crc32c_platform}/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

    set(config_dir ${CMAKE_INSTALL_DATADIR}/cmake/gyldan-base)
    install(EXPORT gyldan-base-targets
        NAMESPACE gyldan::
        DESTINATION ${config_dir})
    configure_package_config_file(cmake/gyldan-base-config.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/gyldan-base-config.cmake
        INSTALL_DESTINATION ${config_dir})
    write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/gyldan-base-config-version.cmake
        COMPATIBILITY SameMinorVersion
        ARCH_INDEPENDENT)
    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/gyldan-base-config.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/gyldan-base-config-version.cmake
        DESTINATION ${config_dir})
endif()
