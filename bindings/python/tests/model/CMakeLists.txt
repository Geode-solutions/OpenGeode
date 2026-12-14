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

add_geode_python_test(
    SOURCE "test-py-brep.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-component-mensurations.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_geometry
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-component-mesh-polygons.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-convert-brep.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-convert-model-meshes.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-convert-to-mesh.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-geometrical-operations-on-model.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_geometry
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-model-component-filter.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-model-concatener.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-model-lifetime.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_geometry
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-model-has-components.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_geometry
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-model-crs.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-section.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-convert-to-section.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_geometry
        ${PROJECT_NAME}::py_mesh
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-wire.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_geometry
        ${PROJECT_NAME}::py_mesh
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-external-time-series.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_geometry
        ${PROJECT_NAME}::py_mesh
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-hash.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_geometry
        ${PROJECT_NAME}::py_image
        ${PROJECT_NAME}::py_mesh
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-enums.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_geometry
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-statics.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_geometry
        ${PROJECT_NAME}::py_image
        ${PROJECT_NAME}::py_mesh
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-import-error.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_mesh
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-unique-vertex-checks.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_geometry
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-mesh-element-types.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_mesh
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-mappings.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_mesh
        ${PROJECT_NAME}::py_model
)
add_geode_python_test(
    SOURCE "test-py-polymorphic-meshes.py"
    DEPENDENCIES
        ${PROJECT_NAME}::py_basic
        ${PROJECT_NAME}::py_mesh
        ${PROJECT_NAME}::py_model
)
