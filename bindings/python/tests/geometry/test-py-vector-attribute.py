# -*- coding: utf-8 -*-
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

# Vector2D and Vector3D attributes, bound in the geometry module on the
# AttributeManager of the basic module (issue #1416)

import geode_test_env

import os
import tempfile

import numpy

import opengeode as og

NB_POINTS = 4
KINDS = ["constant", "variable", "sparse"]
DIMENSIONS = {
    2: (og.Vector2D, "vector2D", "Vector2D"),
    3: (og.Vector3D, "vector3D", "Vector3D"),
}


def check(condition, message):
    if not condition:
        raise ValueError("[Test] " + message)


def check_raises(error_type, expected_message, function, label):
    try:
        function()
    except error_type as error:
        check(
            type(error) is error_type,
            f"{label}: {type(error).__name__} is not exactly {error_type.__name__}",
        )
        check(
            expected_message in str(error),
            f"{label}: unexpected message '{error}', expected '{expected_message}'",
        )
        return
    raise ValueError(f"[Test] {label}: {error_type.__name__} not raised")


def vector(dimension, values):
    return DIMENSIONS[dimension][0]([float(value) for value in values])


def components(value, dimension):
    return [value.value(i) for i in range(dimension)]


def point_set():
    points = og.PointSet3D.create()
    builder = og.PointSetBuilder3D.create(points)
    for index in range(NB_POINTS):
        builder.create_point(og.Point3D([float(index), 0.0, 0.0]))
    return points


def vertex_manager():
    return point_set().vertex_attribute_manager()


def manager_function(manager, prefix, dimension):
    return getattr(manager, f"{prefix}_{DIMENSIONS[dimension][1]}")


def attribute_class(kind, dimension):
    return getattr(og, f"{kind.capitalize()}Attribute{DIMENSIONS[dimension][2]}")


def create(manager, kind, dimension, name, default):
    attribute_id = manager_function(
        manager, f"create_attribute_{kind}", dimension
    )(name, default)
    return attribute_id, manager_function(
        manager, f"find_attribute_{kind}", dimension
    )(attribute_id)


def test_issue_snippet():
    # The reproduction script of the issue
    manager = vertex_manager()
    creators = sorted(
        n for n in dir(manager) if n.startswith("create_attribute_variable_")
    )
    types = [n.replace("create_attribute_variable_", "") for n in creators]
    check(any("vector" in n.lower() for n in creators), f"Vector3D not available: {types}")
    for name in [
        "arraydouble2", "arraydouble3", "bool", "double", "float", "int", "uint",
        "vector2D", "vector3D",
    ]:
        check(name in types, f"{name} missing from the creators {types}")
    for suffix in ["vector2D", "vector3D"]:
        for prefix in [
            "create_attribute_constant", "create_attribute_variable",
            "create_attribute_sparse", "find_attribute_constant",
            "find_attribute_variable", "find_attribute_sparse",
            "find_read_only_attribute", "create_time_step_attribute_constant",
            "create_time_step_attribute_variable",
            "create_time_step_attribute_sparse",
        ]:
            check(
                hasattr(og.AttributeManager, f"{prefix}_{suffix}"),
                f"AttributeManager.{prefix}_{suffix} missing",
            )


def test_variable(dimension):
    label = f"variable {dimension}D"
    manager = vertex_manager()
    default = vector(dimension, range(1, dimension + 1))
    attribute_id, attribute = create(manager, "variable", dimension, "normal", default)
    check(type(attribute) is attribute_class("variable", dimension), label + " class")
    check(attribute.name() == "normal", label + " name")
    check(attribute.nb_items() == dimension, label + " nb_items")
    check(attribute.is_genericable(), label + " genericable")
    check(manager.attribute_exists(attribute_id), label + " exists")
    check(
        attribute.default_values().default_value == default, label + " default value"
    )
    for element in range(NB_POINTS):
        check(attribute.value(element) == default, label + " initial value")
    # set_value / value round trip
    value = vector(dimension, [0.5, -2.0, 4.0][:dimension])
    attribute.set_value(2, value)
    check(attribute.value(2) == value, label + " round trip")
    check(
        components(attribute.value(2), dimension) == [0.5, -2.0, 4.0][:dimension],
        label + " components",
    )
    # The attribute follows the elements of its manager
    manager.resize(NB_POINTS + 1)
    check(attribute.value(NB_POINTS) == default, label + " new element has the default")
    manager.resize(NB_POINTS)
    # numpy bulk access
    array = attribute.values_array()
    check(isinstance(array, numpy.ndarray), label + " values_array type")
    check(array.dtype == numpy.float64, label + f" dtype {array.dtype}")
    check(array.shape == (NB_POINTS, dimension), label + f" shape {array.shape}")
    check(array[2].tolist() == components(value, dimension), label + " array value")
    check(array[0].tolist() == components(default, dimension), label + " array default")
    values = numpy.arange(NB_POINTS * dimension, dtype=numpy.float64).reshape(
        NB_POINTS, dimension
    ) * 0.25
    attribute.set_values_array(values)
    check(numpy.array_equal(attribute.values_array(), values), label + " array round trip")
    for element in range(NB_POINTS):
        check(
            components(attribute.value(element), dimension) == values[element].tolist(),
            label + " value() agrees with the array",
        )
    # Copies in both directions
    result = attribute.values_array()
    result[:] = -1.0
    source = values.copy()
    attribute.set_values_array(source)
    source[:] = -1.0
    check(numpy.array_equal(attribute.values_array(), values), label + " copy semantics")
    attribute.set_values_array(values.astype(numpy.int32))
    check(
        numpy.array_equal(attribute.values_array(), values.astype(numpy.int32)),
        label + " integers accepted",
    )
    attribute.set_values_array(values=values)
    # Errors
    for bad_shape in [
        (NB_POINTS,), (NB_POINTS, dimension + 1), (NB_POINTS, dimension - 1),
        (NB_POINTS + 1, dimension), (NB_POINTS, dimension, 1),
    ]:
        check_raises(
            ValueError,
            f"[set_values_array] values must have shape ({NB_POINTS}, {dimension}), got",
            lambda bad_shape=bad_shape: attribute.set_values_array(numpy.zeros(bad_shape)),
            f"{label} shape {bad_shape}",
        )
    check_raises(
        ValueError,
        "values must be an array of floats or integers",
        lambda: attribute.set_values_array(numpy.zeros((NB_POINTS, dimension), dtype=bool)),
        label + " dtype",
    )
    check(numpy.array_equal(attribute.values_array(), values), label + " errors change nothing")
    check_raises(
        IndexError,
        f"[value] element {NB_POINTS} out of range [0, {NB_POINTS})",
        lambda: attribute.value(NB_POINTS),
        label + " value out of range",
    )
    check_raises(
        IndexError,
        f"[set_value] element {NB_POINTS} out of range [0, {NB_POINTS})",
        lambda: attribute.set_value(NB_POINTS, value),
        label + " set_value out of range",
    )
    check_raises(
        IndexError,
        f"[generic_value] element {NB_POINTS} out of range [0, {NB_POINTS})",
        lambda: attribute.generic_value(NB_POINTS),
        label + " generic_value out of range",
    )
    check_raises(
        IndexError,
        f"[generic_item_value] element {NB_POINTS} out of range [0, {NB_POINTS})",
        lambda: attribute.generic_item_value(NB_POINTS, 0),
        label + " generic_item_value element out of range",
    )
    check_raises(
        IndexError,
        f"[generic_item_value] item {dimension} out of range [0, {dimension})",
        lambda: attribute.generic_item_value(0, dimension),
        label + " generic_item_value item out of range",
    )
    check_raises(
        TypeError,
        "incompatible function arguments",
        lambda: attribute.set_value(0, [1.0] * dimension),
        label + " a list is not a Vector",
    )


def test_constant(dimension):
    label = f"constant {dimension}D"
    manager = vertex_manager()
    default = vector(dimension, [3.0, 4.0, 5.0][:dimension])
    _, attribute = create(manager, "constant", dimension, "direction", default)
    check(type(attribute) is attribute_class("constant", dimension), label + " class")
    check(attribute.constant_value() == default, label + " constant_value")
    check(attribute.default_value() == default, label + " default_value")
    # Any element has the constant value
    for element in [0, NB_POINTS - 1, NB_POINTS, 1000]:
        check(attribute.value(element) == default, label + f" value({element})")
    check(attribute.generic_value(1000) == 3.0, label + " generic_value is item 0")
    value = vector(dimension, [-1.0, 0.5, 2.0][:dimension])
    attribute.set_value(value)
    check(attribute.value(0) == value, label + " set_value")
    check(attribute.constant_value() == value, label + " set constant_value")
    check(attribute.default_value() == value, label + " default_value is the constant value")
    check(
        attribute.generic_item_value(1000, dimension - 1) == [-1.0, 0.5, 2.0][dimension - 1],
        label + " generic_item_value",
    )
    check_raises(
        IndexError,
        f"[generic_item_value] item {dimension} out of range [0, {dimension})",
        lambda: attribute.generic_item_value(0, dimension),
        label + " generic_item_value item out of range",
    )


def test_sparse(dimension):
    label = f"sparse {dimension}D"
    manager = vertex_manager()
    default = vector(dimension, [1.0, 2.0, 3.0][:dimension])
    _, attribute = create(manager, "sparse", dimension, "dip", default)
    check(type(attribute) is attribute_class("sparse", dimension), label + " class")
    check(attribute.default_values().default_value == default, label + " default value")
    value = vector(dimension, [7.0, 8.0, 9.0][:dimension])
    attribute.set_value(2, value)
    check(attribute.value(2) == value, label + " set value")
    check(attribute.value(1) == default, label + " unset value")
    # Elements without value, even past the size, have the default value
    check(attribute.value(1000) == default, label + " value past the size")
    check(attribute.generic_value(2) == 7.0, label + " generic_value")
    check(attribute.generic_value(1000) == 1.0, label + " generic_value past the size")
    check_raises(
        IndexError,
        f"[generic_item_value] item {dimension} out of range [0, {dimension})",
        lambda: attribute.generic_item_value(2, dimension),
        label + " generic_item_value item out of range",
    )


def test_creation_overloads(dimension):
    label = f"creation overloads {dimension}D"
    vector_class, suffix, class_suffix = DIMENSIONS[dimension]
    values_class = getattr(og, f"AttributeValues{class_suffix}")
    for kind in KINDS:
        manager = vertex_manager()
        values = values_class()
        check(values.default_value == vector_class(), label + " AttributeValues default")
        check(values.no_value is None, label + " AttributeValues no_value")
        values.default_value = vector(dimension, [6.0, 5.0, 4.0][:dimension])
        properties = og.AttributeProperties()
        create = getattr(manager, f"create_attribute_{kind}_{suffix}")
        find = getattr(manager, f"find_attribute_{kind}_{suffix}")
        attribute_id = create(
            attribute_name="from_values", default_values=values, properties=properties
        )
        check(
            find(attribute_id).value(0) == values.default_value,
            f"{label} {kind} from AttributeValues",
        )
        given_id = og.uuid()
        check(
            create(
                attribute_name="given_id",
                attribute_id=given_id,
                default_values=values,
                properties=properties,
            )
            is None,
            f"{label} {kind} with id returns None",
        )
        check(manager.attribute_exists(given_id), f"{label} {kind} created with its id")
        check(
            manager.find_generic_attribute(given_id).name() == "given_id", f"{label} {kind} name of id"
        )
        default_id = create(
            attribute_name="keywords",
            default_value=vector(dimension, [1.0, 1.0, 1.0][:dimension]),
            properties=properties,
        )
        check(
            find(default_id).value(0) == vector(dimension, [1.0] * dimension),
            f"{label} {kind} keywords",
        )


def test_find(dimension):
    label = f"find {dimension}D"
    _, suffix, _ = DIMENSIONS[dimension]
    manager = vertex_manager()
    default = vector(dimension, [2.0, 3.0, 4.0][:dimension])
    for kind in KINDS:
        name = f"{kind}_{suffix}"
        attribute_id, attribute = create(manager, kind, dimension, name, default)
        expected = attribute_class(kind, dimension)
        # Typed by the generic function of the package
        found = og.find_attribute(manager, name)
        check(type(found) is expected, f"{label} find_attribute {kind}: {type(found)}")
        check(found.value(0) == default, f"{label} find_attribute {kind} value")
        # Read-only access: the most derived class
        read_only = getattr(manager, f"find_read_only_attribute_{suffix}")(attribute_id)
        check(
            isinstance(read_only, getattr(og, f"ReadOnlyAttribute{DIMENSIONS[dimension][2]}")),
            f"{label} read only {kind}",
        )
        check(read_only.value(0) == default, f"{label} read only {kind} value")
        # The typed attribute is a view of the stored one
        if kind == "constant":
            found.set_value(vector(dimension, [9.0] * dimension))
        else:
            found.set_value(0, vector(dimension, [9.0] * dimension))
        check(
            attribute.value(0) == vector(dimension, [9.0] * dimension),
            f"{label} {kind} modified in place",
        )
        # The generic attribute converts the components to floats
        generic = manager.find_generic_attribute(attribute_id)
        check(type(generic) is expected, f"{label} generic {kind}: {type(generic)}")
        check(generic.nb_items() == dimension, f"{label} generic nb_items")
        check(
            [generic.generic_item_value(0, item) for item in range(dimension)]
            == [9.0] * dimension,
            f"{label} generic_item_value {kind}",
        )
        check(generic.generic_value(0) == 9.0, f"{label} generic_value {kind}")
        check_raises(
            IndexError,
            f"[generic_item_value] item {dimension} out of range [0, {dimension})",
            lambda generic=generic: generic.generic_item_value(0, dimension),
            f"{label} generic {kind} item out of range",
        )
    # Another value type is not found by the typed functions
    other = 2 if dimension == 3 else 3
    attribute_id = manager.attribute_ids_matching_name(f"variable_{suffix}")[0]
    check_raises(
        og.OpenGeodeDataError,
        "Could not find attribute",
        lambda: manager_function(manager, "find_attribute_variable", other)(attribute_id),
        f"{label} wrong value type",
    )


def test_time_series(dimension):
    label = f"time series {dimension}D"
    vector_class, suffix, class_suffix = DIMENSIONS[dimension]
    values_class = getattr(og, f"AttributeValues{class_suffix}")
    series_class = getattr(og, f"AttributeTimeSeries{class_suffix}")
    for kind in KINDS:
        manager = vertex_manager()
        values = values_class()
        values.default_value = vector(dimension, [1.0, 2.0, 3.0][:dimension])
        create = getattr(manager, f"create_time_step_attribute_{kind}_{suffix}")
        ids = [
            create("velocity", time, values, og.AttributeProperties())
            for time in [0.0, 2.0]
        ]
        check(len(manager.time_steps("velocity")) == 2, f"{label} {kind} time_steps")
        second = vector(dimension, [4.0, 5.0, 6.0][:dimension])
        step = getattr(manager, f"find_attribute_{kind}_{suffix}")(ids[1])
        if kind == "constant":
            step.set_value(second)
        else:
            step.set_value(1, second)
        series = series_class(manager, "velocity")
        check(series.nb_time_steps() == 2, f"{label} {kind} nb_time_steps")
        check(series.time(1) == 2.0, f"{label} {kind} time")
        check(series.value(0, 1) == values.default_value, f"{label} {kind} first step")
        check(series.value(1, 1) == second, f"{label} {kind} second step")
        check(
            series.element_values(1) == [values.default_value, second],
            f"{label} {kind} element_values",
        )
        check(
            type(series.step_attribute(1)) is attribute_class(kind, dimension),
            f"{label} {kind} step_attribute class",
        )
        check_raises(
            og.OpenGeodeDataError,
            "(steps of a time series): use time_steps",
            lambda manager=manager: og.find_attribute(manager, "velocity"),
            f"{label} {kind} find_attribute of a series",
        )
        check_raises(
            IndexError,
            "[value] step 2 out of range [0, 2)",
            lambda series=series: series.value(2, 0),
            f"{label} {kind} step out of range",
        )
        check_raises(
            IndexError,
            "[step_attribute] step 2 out of range [0, 2)",
            lambda series=series: series.step_attribute(2),
            f"{label} {kind} step_attribute out of range",
        )
        if kind != "variable":
            # Constant and sparse steps accept any element
            check(
                series.value(1, NB_POINTS) == (second if kind == "constant" else values.default_value),
                f"{label} {kind} value past the size",
            )
            continue
        check_raises(
            IndexError,
            f"[value] element {NB_POINTS} out of range [0, {NB_POINTS})",
            lambda series=series: series.value(0, NB_POINTS),
            f"{label} {kind} element out of range",
        )
        check_raises(
            IndexError,
            f"[element_values] element {NB_POINTS} out of range [0, {NB_POINTS})",
            lambda series=series: series.element_values(NB_POINTS),
            f"{label} {kind} element_values out of range",
        )


def test_saved_with_the_mesh():
    points = point_set()
    manager = points.vertex_attribute_manager()
    _, normals = create(manager, "variable", 3, "normal", og.Vector3D([0.0, 0.0, 1.0]))
    normals.set_value(1, og.Vector3D([1.0, 0.0, 0.0]))
    _, planar = create(manager, "sparse", 2, "planar", og.Vector2D([0.0, 1.0]))
    planar.set_value(3, og.Vector2D([2.0, 3.0]))
    with tempfile.TemporaryDirectory() as directory:
        filename = os.path.join(directory, "points.og_pts3d")
        og.save(points, filename)
        loaded = og.load(og.PointSet3D, filename)
    loaded_manager = loaded.vertex_attribute_manager()
    normals = og.find_attribute(loaded_manager, "normal")
    check(type(normals) is og.VariableAttributeVector3D, "loaded normal class")
    check(
        normals.values_array().tolist()
        == [[0.0, 0.0, 1.0], [1.0, 0.0, 0.0], [0.0, 0.0, 1.0], [0.0, 0.0, 1.0]],
        "loaded normal values",
    )
    planar = og.find_attribute(loaded_manager, "planar")
    check(type(planar) is og.SparseAttributeVector2D, "loaded planar class")
    check(planar.value(3) == og.Vector2D([2.0, 3.0]), "loaded planar value")
    check(planar.value(0) == og.Vector2D([0.0, 1.0]), "loaded planar default")


def test_attribute_created_in_cpp():
    # The gradient computed by the mesh helpers is a Vector3D attribute: it is
    # now readable from Python
    surface = og.TriangulatedSurface3D.create()
    builder = og.builder(surface)
    for point in [[0.0, 0.0, 0.0], [1.0, 0.0, 0.0], [0.0, 1.0, 0.0], [1.0, 1.0, 0.0]]:
        builder.create_point(og.Point3D(point))
    builder.create_triangle([0, 1, 2])
    builder.create_triangle([1, 3, 2])
    builder.compute_polygon_adjacencies()
    manager = surface.vertex_attribute_manager()
    function_id, function = create_scalar(manager)
    for vertex in range(surface.nb_vertices()):
        function.set_value(vertex, surface.point(vertex).value(0))
    gradient_id = og.compute_surface_scalar_function_gradient3D(
        mesh=surface, scalar_function_id=function_id
    )
    gradient = og.find_attribute(
        manager, manager.find_generic_attribute(gradient_id).name()
    )
    check(type(gradient) is og.VariableAttributeVector3D, f"gradient class {type(gradient)}")
    array = gradient.values_array()
    check(array.shape == (4, 3), f"gradient shape {array.shape}")
    check(
        numpy.allclose(array[:, 0], 1.0) and numpy.allclose(array[:, 2], 0.0),
        f"gradient of x: {array.tolist()}",
    )


def test_no_value(dimension):
    # Vector is a value class: no_value is a copy that can be reset to None,
    # like the no_value of AttributeValuesArrayDouble
    label = f"no_value {dimension}D"
    _, suffix, class_suffix = DIMENSIONS[dimension]
    values = getattr(og, f"AttributeValues{class_suffix}")()
    marker = vector(dimension, [7.0, 8.0, 9.0][:dimension])
    values.no_value = marker
    check(values.no_value == marker, label + " set to a Vector")
    marker.set_value(0, -1.0)
    check(values.no_value.value(0) == 7.0, label + " stores a copy of the Vector")
    returned = values.no_value
    returned.set_value(0, -2.0)
    check(values.no_value.value(0) == 7.0, label + " returns a copy")
    check(returned.value(0) == -2.0, label + " returned copy is modifiable")
    values.no_value = None
    check(values.no_value is None, label + " reset to None")
    values.no_value = vector(dimension, [1.0, 2.0, 3.0][:dimension])
    check(
        components(values.no_value, dimension) == [1.0, 2.0, 3.0][:dimension],
        label + " set again after None",
    )
    check(
        "live reference" not in type(values).no_value.__doc__,
        label + " docstring: " + type(values).no_value.__doc__,
    )
    manager = vertex_manager()
    create = getattr(manager, f"create_attribute_variable_{suffix}")
    find = getattr(manager, f"find_attribute_variable_{suffix}")
    attribute = find(
        create(
            attribute_name="with_no_value",
            default_values=values,
            properties=og.AttributeProperties(),
        )
    )
    stored = attribute.default_values()
    check(
        components(stored.no_value, dimension) == [1.0, 2.0, 3.0][:dimension],
        label + " kept by the attribute",
    )
    stored.no_value = None
    check(
        attribute.default_values().no_value is not None,
        label + " default_values() is a copy",
    )


def create_scalar(manager):
    attribute_id = manager.create_attribute_variable_double("f", 0.0)
    return attribute_id, manager.find_attribute_variable_double(attribute_id)


if __name__ == "__main__":
    test_issue_snippet()
    for dimension in DIMENSIONS:
        test_variable(dimension)
        test_constant(dimension)
        test_sparse(dimension)
        test_creation_overloads(dimension)
        test_find(dimension)
        test_time_series(dimension)
        test_no_value(dimension)
    test_saved_with_the_mesh()
    test_attribute_created_in_cpp()
