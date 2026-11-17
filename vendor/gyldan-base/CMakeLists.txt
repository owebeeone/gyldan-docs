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

# The library: header-only, standard library only (BASE-1, BASE-2).
add_library(gyldan_base INTERFACE)
add_library(gyldan::base ALIAS gyldan_base)
set_target_properties(gyldan_base PROPERTIES EXPORT_NAME base)
target_include_directories(gyldan_base INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(gyldan_base INTERFACE cxx_std_23)

if(GYLDAN_BASE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(GYLDAN_BASE_INSTALL)
    install(TARGETS gyldan_base EXPORT gyldan-base-targets)
    install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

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
