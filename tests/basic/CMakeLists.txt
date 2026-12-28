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

add_geode_test(
    SOURCE "test-algorithm.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-assert.cpp"
    DEPENDENCIES
        Async++
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-attribute.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
    ESSENTIAL
)
add_geode_test(
    SOURCE "test-bitsery-contexts.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
    ESSENTIAL
)
add_geode_test(
    SOURCE "test-cached-value.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-cancellation.cpp"
    DEPENDENCIES
        Async++
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-console-output.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-console-logger.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-debug-logger.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-factory.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-filename.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-growable.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-input.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-input-files.cpp"
    DEPENDENCIES
        Async++
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-logger.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-mappings.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-permutation.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-progress-logger.cpp"
    DEPENDENCIES
        Async++
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-progress-tree.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-range.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-small-set.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
)
add_geode_test(
    SOURCE "test-uuid.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
    ESSENTIAL
)
add_geode_test(
    SOURCE "test-zip-file.cpp"
    DEPENDENCIES
        ${PROJECT_NAME}::basic
)
if(UNIX AND NOT APPLE AND BUILD_SHARED_LIBS AND CMAKE_NM)
    add_test(
        NAME test-hidden-zlib-symbols
        COMMAND ${CMAKE_COMMAND}
            -DNM=${CMAKE_NM}
            -DLIBRARY=$<TARGET_FILE:${PROJECT_NAME}::basic>
            -P ${CMAKE_CURRENT_SOURCE_DIR}/check-hidden-symbols.cmake
    )
endif()
