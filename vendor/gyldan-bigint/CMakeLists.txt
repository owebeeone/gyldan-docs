cmake_minimum_required(VERSION 3.25)

project(gyldan-bigint
    VERSION 0.1.0
    DESCRIPTION "A signed integer of any size, held exactly"
    LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(GYLDAN_BIGINT_BUILD_TESTS "Build the gyldan-bigint tests" ${PROJECT_IS_TOP_LEVEL})
option(GYLDAN_BIGINT_INSTALL "Generate the gyldan-bigint install rules" ${PROJECT_IS_TOP_LEVEL})
option(GYLDAN_BIGINT_FETCH_GOOGLETEST
    "Download the pinned GoogleTest release when no installed package is found (tests only)" OFF)

# C++23 with compiler extensions disabled, for everything this project
# compiles when it is the top-level project. A consumer's own settings are
# left alone.
if(PROJECT_IS_TOP_LEVEL)
    set(CMAKE_CXX_EXTENSIONS OFF)
endif()

# The library: header-only, standard library only (BIGINT-1).
add_library(gyldan_bigint INTERFACE)
add_library(gyldan::bigint ALIAS gyldan_bigint)
set_target_properties(gyldan_bigint PROPERTIES EXPORT_NAME bigint)
target_include_directories(gyldan_bigint INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(gyldan_bigint INTERFACE cxx_std_23)

if(GYLDAN_BIGINT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(GYLDAN_BIGINT_INSTALL)
    install(TARGETS gyldan_bigint EXPORT gyldan-bigint-targets)
    install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

    set(config_dir ${CMAKE_INSTALL_DATADIR}/cmake/gyldan-bigint)
    install(EXPORT gyldan-bigint-targets
        NAMESPACE gyldan::
        DESTINATION ${config_dir})
    configure_package_config_file(cmake/gyldan-bigint-config.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/gyldan-bigint-config.cmake
        INSTALL_DESTINATION ${config_dir})
    write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/gyldan-bigint-config-version.cmake
        COMPATIBILITY SameMinorVersion
        ARCH_INDEPENDENT)
    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/gyldan-bigint-config.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/gyldan-bigint-config-version.cmake
        DESTINATION ${config_dir})
endif()
