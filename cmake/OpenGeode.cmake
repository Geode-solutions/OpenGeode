# Copyright (c) 2019 - 2026 Geode-solutions
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

set(OPENGEODE_CXX_STANDARD ${CMAKE_CXX_STANDARD})

include(cmake/GlobalOptions.cmake)
include(cmake/CompilerWarnings.cmake)
include(cmake/Sanitizers.cmake)
include(cmake/ProjectOptions.cmake)
include(cmake/CppTargets.cmake)
include(cmake/PythonTargets.cmake)

# Get OpenGeode dependencies
find_package(absl REQUIRED CONFIG NO_DEFAULT_PATH PATHS ${ABSEIL_INSTALL_PREFIX})
find_package(Async++ REQUIRED CONFIG NO_DEFAULT_PATH PATHS ${ASYNCPLUSPLUS_INSTALL_PREFIX})
find_package(Bitsery REQUIRED CONFIG NO_DEFAULT_PATH PATHS ${BITSERY_INSTALL_PREFIX})
find_package(earcut_hpp REQUIRED CONFIG NO_DEFAULT_PATH PATHS ${EARCUT_INSTALL_PREFIX})
find_package(ZLIB REQUIRED CONFIG NO_DEFAULT_PATH PATHS ${ZLIB_INSTALL_PREFIX})
# minizip-ng calls find_dependency(ZLIB): reuse the zlib-ng config found above
set(GEODE_PREFER_CONFIG ${CMAKE_FIND_PACKAGE_PREFER_CONFIG})
set(CMAKE_FIND_PACKAGE_PREFER_CONFIG ON)
find_package(minizip-ng REQUIRED CONFIG NO_DEFAULT_PATH PATHS ${MINIZIP_INSTALL_PREFIX})
set(CMAKE_FIND_PACKAGE_PREFER_CONFIG ${GEODE_PREFER_CONFIG})
find_package(nanoflann REQUIRED CONFIG NO_DEFAULT_PATH PATHS ${NANOFLANN_INSTALL_PREFIX})
find_package(spdlog REQUIRED CONFIG NO_DEFAULT_PATH PATHS ${SPDLOG_INSTALL_PREFIX})
find_package(nlohmann_json REQUIRED CONFIG NO_DEFAULT_PATH PATHS ${JSON_INSTALL_PREFIX})
find_package(Threads REQUIRED)

# Install OpenGeode third-parties
install(
    DIRECTORY
        ${ABSEIL_INSTALL_PREFIX}/
        ${ASYNCPLUSPLUS_INSTALL_PREFIX}/
        ${BITSERY_INSTALL_PREFIX}/
        ${GDAL_INSTALL_PREFIX}/
        ${PROJ_INSTALL_PREFIX}/
        ${JSON_INSTALL_PREFIX}/
        ${ZLIB_INSTALL_PREFIX}/
    DESTINATION
        .
    COMPONENT
        public
)
if(NOT BUILD_SHARED_LIBS)
    install(
        DIRECTORY
            ${EARCUT_INSTALL_PREFIX}/
            ${MINIZIP_INSTALL_PREFIX}/
            ${NANOFLANN_INSTALL_PREFIX}/
            ${SPDLOG_INSTALL_PREFIX}/
            ${SQLITE_INSTALL_PREFIX}/
        DESTINATION
            .
        COMPONENT
            public
    )
endif()

if(OPENGEODE_WITH_PYTHON OR INCLUDE_PYBIND11)
    if(OPENGEODE_WITH_PYTHON)
        find_package(pybind11 REQUIRED CONFIG NO_DEFAULT_PATH PATHS ${PYBIND11_INSTALL_PREFIX})
    endif()
    install(
        DIRECTORY
            ${PYBIND11_INSTALL_PREFIX}/
        DESTINATION
            .
        COMPONENT
            public
    )
endif()

install(
    FILES 
        "cmake/setup.py.in"
        "cmake/pyproject.toml.in"
        "cmake/GlobalOptions.cmake"
        "cmake/CompilerWarnings.cmake"
        "cmake/Sanitizers.cmake"
        "cmake/ProjectOptions.cmake"
        "cmake/CppTargets.cmake"
        "cmake/PythonTargets.cmake"
        "cmake/geode_test_env.py"
        "cmake/check_python_stubs.py"
        "cmake/generate_docstrings.py"
        "cmake/geode_python_package.py"
        "cmake/stubtest_mypy.ini"
    DESTINATION 
        ${CMAKE_CONFIG_DESTINATION}
    COMPONENT
        public
)

# Configure the OpenGeode sources
add_subdirectory(src/geode)

# Optional modules configuration
if(OPENGEODE_WITH_TESTS)
    message(STATUS "Configuring OpenGeode with tests")
    enable_testing()
    add_subdirectory(tests)
endif()

# The binding helpers (header-only) are installed whatever the Python option
add_subdirectory(bindings/python/helpers)

if(OPENGEODE_WITH_PYTHON)
    message(STATUS "Configuring OpenGeode with Python bindings")
    add_subdirectory(bindings/python)
endif()

# Configure CPacks
if(WIN32)
    set(CPACK_GENERATOR "ZIP")
else()
    set(CPACK_GENERATOR "TGZ")
endif()

# This must always be last!
include(CPack)
