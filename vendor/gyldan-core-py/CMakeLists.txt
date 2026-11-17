cmake_minimum_required(VERSION 3.25)
# Optional GCI adapter; ordinary pip installs do not invoke CMake or a compiler.
project(gyldan_core_py_checks LANGUAGES CXX)
find_package(Python3 3.12 REQUIRED COMPONENTS Interpreter)
enable_testing()
add_test(NAME python-values COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/check.py" "${CMAKE_CURRENT_BINARY_DIR}/python-checks")
set_tests_properties(python-values PROPERTIES TIMEOUT 600)
install(FILES README.md DESTINATION share/gyldan-core-py)
