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
# all copies and substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

import geode_test_env

import math
import os
import tempfile

import numpy as np

import opengeode_py_basic as basic
import opengeode_py_geometry as geom
import opengeode_py_mesh as mesh
import opengeode_py_model as model
import opengeode


def check(condition, message):
    if not condition:
        raise ValueError("[Test] " + message)


def check_raises(function, error, message):
    try:
        function()
    except error:
        return
    except Exception as exception:
        raise ValueError(
            f"[Test] {message}: raised {type(exception).__name__} instead of {error.__name__}"
        )
    raise ValueError(f"[Test] {message}: nothing raised")


def ids(components):
    return sorted(component.id().string() for component in components)


def build_chain():
    """Three Corners joined by two Lines, with vertices at 0, 1.5 and 4"""
    wire = model.Wire()
    builder = model.WireBuilder(wire)
    corners = [builder.add_corner() for _ in range(3)]
    lines = [builder.add_line() for _ in range(2)]
    for index, abscissa in enumerate([0.0, 1.5, 4.0]):
        corner_builder = builder.corner_mesh_builder(wire.corner(corners[index]))
        corner_builder.create_point(geom.Point1D([abscissa]))
    for index in range(2):
        line_builder = builder.line_mesh_builder(wire.line(lines[index]))
        line_builder.create_point(geom.Point1D([[0.0, 1.5][index]]))
        line_builder.create_point(geom.Point1D([[1.5, 4.0][index]]))
        line_builder.create_edge_with_vertices(0, 1)
        builder.add_corner_line_boundary_relationship(
            wire.corner(corners[index]), wire.line(lines[index])
        )
        builder.add_corner_line_boundary_relationship(
            wire.corner(corners[index + 1]), wire.line(lines[index])
        )
    return wire, builder, corners, lines


def test_components():
    wire, builder, corners, lines = build_chain()
    check(wire.nb_corners() == 3 and wire.nb_lines() == 2, "Wire components")
    check(wire.native_extension() == "og_wire", "Wire native extension")
    check(
        isinstance(wire.corner(corners[0]), model.Corner1D)
        and isinstance(wire.line(lines[0]), model.Line1D),
        "Wire components are 1D",
    )
    check(
        isinstance(wire.corner(corners[0]).mesh(), mesh.PointSet1D)
        and isinstance(wire.line(lines[0]).mesh(), mesh.EdgedCurve1D),
        "Wire component meshes are 1D",
    )
    check(
        isinstance(wire.wire_component(corners[0]), model.Corner1D)
        and isinstance(wire.wire_component(lines[1]), model.Line1D),
        "wire_component returns the class of the component",
    )
    check_raises(
        lambda: wire.wire_component(basic.uuid()),
        basic.OpenGeodeDataError,
        "wire_component of an unknown uuid",
    )
    check(
        wire.line(lines[1]).mesh().point(0).value(0) == 1.5, "Line mesh point"
    )
    box = wire.bounding_box()
    check(
        box.min().value(0) == 0.0 and box.max().value(0) == 4.0,
        "Wire bounding box",
    )
    check_raises(
        model.Wire().bounding_box,
        basic.OpenGeodeDataError,
        "bounding_box of an empty Wire",
    )


def test_relationships():
    wire, builder, corners, lines = build_chain()
    first, second = (wire.line(line) for line in lines)
    check(
        ids(wire.boundary_corners(first)) == sorted(c.string() for c in corners[:2]),
        "boundary corners of the first Line",
    )
    check(
        ids(wire.incident_lines(wire.corner(corners[1])))
        == sorted(line.string() for line in lines),
        "the middle Corner bounds both Lines",
    )
    check(
        len(wire.incident_lines(wire.corner(corners[0]))) == 1,
        "an end Corner bounds one Line",
    )
    check(
        wire.is_line_boundary(wire.corner(corners[0]), first)
        and not wire.is_line_boundary(wire.corner(corners[2]), first),
        "is_line_boundary",
    )
    check(wire.nb_boundaries(lines[0]) == 2, "nb_boundaries of a Line")
    check(wire.nb_incidences(corners[1]) == 2, "nb_incidences of a Corner")
    # Internal and embedding relationships
    check(wire.nb_internal_corners_of_line(first) == 0, "no internal Corner yet")
    builder.add_corner_line_internal_relationship(wire.corner(corners[2]), first)
    check(wire.nb_internal_corners_of_line(first) == 1, "one internal Corner")
    check(
        ids(wire.internal_corners_of_line(first)) == [corners[2].string()],
        "internal_corners_of_line",
    )
    check(
        wire.is_corner_in_line_internals(wire.corner(corners[2]), first)
        and not wire.is_corner_in_line_internals(wire.corner(corners[0]), first),
        "is_corner_in_line_internals",
    )
    check(
        wire.nb_embedding_lines_of_corner(wire.corner(corners[2])) == 1
        and ids(wire.embedding_lines_of_corner(wire.corner(corners[2])))
        == [lines[0].string()],
        "embedding_lines_of_corner",
    )
    check(
        wire.nb_embedding_lines_of_corner(wire.corner(corners[0])) == 0,
        "a Corner not internal to a Line has no embedding Line",
    )


def test_collections():
    wire, builder, corners, lines = build_chain()
    boundary = builder.add_model_boundary()
    corner_collection = builder.add_corner_collection()
    line_collection = builder.add_line_collection()
    builder.set_model_boundary_name(wire.model_boundary(boundary), "top")
    check(wire.nb_model_boundaries() == 1, "one ModelBoundary")
    check(wire.model_boundary(boundary).name() == "top", "ModelBoundary name")
    check(
        isinstance(wire.model_boundary(boundary), model.ModelBoundary1D)
        and isinstance(wire.corner_collection(corner_collection), model.CornerCollection1D)
        and isinstance(wire.line_collection(line_collection), model.LineCollection1D),
        "collections are 1D",
    )
    builder.add_corner_in_model_boundary(
        wire.corner(corners[0]), wire.model_boundary(boundary)
    )
    builder.add_corner_in_corner_collection(
        wire.corner(corners[1]), wire.corner_collection(corner_collection)
    )
    builder.add_corner_in_corner_collection(
        wire.corner(corners[2]), wire.corner_collection(corner_collection)
    )
    builder.add_line_in_line_collection(
        wire.line(lines[1]), wire.line_collection(line_collection)
    )
    check(
        ids(wire.model_boundary_items(wire.model_boundary(boundary)))
        == [corners[0].string()],
        "model_boundary_items",
    )
    check(
        ids(wire.corner_collection_items(wire.corner_collection(corner_collection)))
        == sorted(c.string() for c in corners[1:]),
        "corner_collection_items",
    )
    check(
        ids(wire.line_collection_items(wire.line_collection(line_collection)))
        == [lines[1].string()],
        "line_collection_items",
    )
    check(
        wire.is_model_boundary_item(
            wire.corner(corners[0]), wire.model_boundary(boundary)
        )
        and not wire.is_model_boundary_item(
            wire.corner(corners[1]), wire.model_boundary(boundary)
        ),
        "is_model_boundary_item",
    )
    check(
        wire.is_corner_collection_item(
            wire.corner(corners[1]), wire.corner_collection(corner_collection)
        )
        and not wire.is_corner_collection_item(
            wire.corner(corners[0]), wire.corner_collection(corner_collection)
        ),
        "is_corner_collection_item",
    )
    check(
        wire.is_line_collection_item(
            wire.line(lines[1]), wire.line_collection(line_collection)
        )
        and not wire.is_line_collection_item(
            wire.line(lines[0]), wire.line_collection(line_collection)
        ),
        "is_line_collection_item",
    )
    check(wire.nb_collections(corners[0]) == 1, "a Corner is in one collection")
    builder.remove_corner_collection(wire.corner_collection(corner_collection))
    builder.remove_line_collection(wire.line_collection(line_collection))
    builder.remove_model_boundary(wire.model_boundary(boundary))
    check(
        wire.nb_corner_collections() == 0
        and wire.nb_line_collections() == 0
        and wire.nb_model_boundaries() == 0,
        "collections removal",
    )


def test_removal():
    wire, builder, corners, lines = build_chain()
    builder.remove_corners([corners[0]])
    builder.remove_lines([lines[0]])
    check(wire.nb_corners() == 2 and wire.nb_lines() == 1, "remove_corners/lines")
    check(not wire.has_corner(corners[0]) and wire.has_corner(corners[1]), "has_corner")
    check(not wire.has_line(lines[0]) and wire.has_line(lines[1]), "has_line")
    builder.remove_corner(wire.corner(corners[1]))
    builder.remove_line(wire.line(lines[1]))
    check(wire.nb_corners() == 1 and wire.nb_lines() == 0, "remove_corner/line")


def test_mesh_impl():
    wire = model.Wire()
    builder = model.WireBuilder(wire)
    corner_impl = mesh.MeshImpl("OpenGeodePointSet1D")
    line_impl = mesh.MeshImpl("OpenGeodeEdgedCurve1D")
    corner = builder.add_corner(corner_impl)
    line = builder.add_line(line_impl)
    check(wire.corner(corner).mesh().impl_name() == corner_impl, "Corner mesh impl")
    check(wire.line(line).mesh().impl_name() == line_impl, "Line mesh impl")
    check(
        mesh.MeshFactory.default_impl(mesh.MeshType("PointSet1D")) == corner_impl
        and mesh.MeshFactory.default_impl(mesh.MeshType("EdgedCurve1D")) == line_impl,
        "default 1D mesh implementations",
    )
    check_raises(
        lambda: builder.add_corner(mesh.MeshImpl("OpenGeodePointSet2D")),
        basic.OpenGeodeError,
        "a 2D mesh implementation for a Corner1D",
    )


def test_unique_vertices():
    wire, builder, corners, lines = build_chain()
    builder.create_unique_vertices(3)
    for index, corner in enumerate(corners):
        builder.set_unique_vertex(
            model.ComponentMeshVertex(wire.corner(corner).component_id(), 0), index
        )
    builder.set_unique_vertex(
        model.ComponentMeshVertex(wire.line(lines[0]).component_id(), 1), 1
    )
    builder.set_unique_vertex(
        model.ComponentMeshVertex(wire.line(lines[1]).component_id(), 0), 1
    )
    check(wire.nb_unique_vertices() == 3, "unique vertices")
    check(
        len(wire.component_mesh_vertices(1)) == 3,
        "the middle unique vertex is shared by a Corner and two Lines",
    )
    check(
        wire.unique_vertex(model.ComponentMeshVertex(wire.line(lines[1]).component_id(), 0))
        == 1,
        "unique_vertex of a Line vertex",
    )
    # The vertex checks know the Wire meshes
    check_raises(
        lambda: wire.unique_vertex(
            model.ComponentMeshVertex(wire.line(lines[1]).component_id(), 2)
        ),
        IndexError,
        "unique_vertex with a vertex out of the Line mesh",
    )
    check_raises(
        lambda: builder.set_unique_vertex(
            model.ComponentMeshVertex(wire.corner(corners[0]).component_id(), 1), 0
        ),
        IndexError,
        "set_unique_vertex with a vertex out of the Corner mesh",
    )
    check_raises(
        lambda: wire.unique_vertex(
            model.ComponentMeshVertex(
                model.ComponentID(model.Corner1D.component_type_static(), basic.uuid()), 0
            )
        ),
        basic.OpenGeodeDataError,
        "unique_vertex of a component not in the Wire",
    )
    check_raises(
        lambda: builder.set_unique_vertex(
            model.ComponentMeshVertex(wire.corner(corners[0]).component_id(), 0), 9
        ),
        IndexError,
        "set_unique_vertex with an unknown unique vertex",
    )


def test_copy_and_io():
    wire, builder, corners, lines = build_chain()
    copy = model.Wire()
    mapping = model.WireBuilder(copy).copy(wire)
    check(copy.nb_corners() == 3 and copy.nb_lines() == 2, "copy components")
    check(
        copy.bounding_box().max().value(0) == 4.0, "copy geometry",
    )
    check(
        mapping.at(model.Corner1D.component_type_static()).in2out(corners[0]) is not None,
        "copy mapping",
    )
    check_raises(
        lambda: model.WireBuilder(copy).copy(wire),
        basic.OpenGeodeDataError,
        "copy into a non-empty Wire",
    )
    with tempfile.TemporaryDirectory() as directory:
        filename = os.path.join(directory, "wire." + wire.native_extension())
        check(model.is_wire_saveable(wire, filename), "og_wire is saveable")
        check(model.save_wire(wire, filename) == [filename], "save_wire")
        check(str(model.is_wire_loadable(filename)) == "100%", "og_wire is loadable")
        loaded = model.load_wire(filename)
        check(isinstance(loaded, list) and len(loaded) == 1, "load_wire returns a list")
        check(
            isinstance(loaded[0], model.Wire)
            and loaded[0].nb_corners() == 3
            and loaded[0].nb_lines() == 2
            and loaded[0].bounding_box().max().value(0) == 4.0,
            "load_wire content",
        )
        check(
            opengeode.load_one(loaded, filename).nb_lines() == 2,
            "load_one on the loaded Wires",
        )
        check(model.wire_object_priority(filename) >= 0, "wire_object_priority")
        check(
            model.wire_additional_files(filename) is not None, "wire_additional_files"
        )
        check_raises(
            lambda: model.save_wire(wire, os.path.join(directory, "wire.unknown")),
            basic.OpenGeodeDataError,
            "save_wire in an unknown format",
        )
        check(
            not model.is_wire_saveable(wire, os.path.join(directory, "wire.unknown")),
            "unknown format is not saveable",
        )
        check_raises(
            lambda: model.load_wire(os.path.join(directory, "missing.og_wire")),
            basic.OpenGeodeError,
            "load_wire of a missing file",
        )
    check(
        "og_wire" in model.WireInputFactory.list_creators()
        and "og_wire" in model.WireOutputFactory.list_creators(),
        "og_wire is registered in both factories",
    )
    check(
        "og_wire" in opengeode.input_extensions(model.Wire)
        and "og_wire" in opengeode.output_extensions(model.Wire),
        "Wire is registered in the generic registry",
    )


def curve_chain(points):
    curve = mesh.EdgedCurve3D.create()
    curve_builder = mesh.EdgedCurveBuilder3D.create(curve)
    for point in points:
        curve_builder.create_point(geom.Point3D(list(point)))
    for vertex in range(len(points) - 1):
        curve_builder.create_edge_with_vertices(vertex, vertex + 1)
    return curve, curve_builder


def corner_abscissas(wire):
    return sorted(
        corner.mesh().point(0).value(0) for corner in wire.corners()
    )


def line_vertices(wire):
    return sorted(line.mesh().nb_vertices() for line in wire.lines())


TRAJECTORY = [(0.0, 0.0, 0.0), (1.0, 0.0, 0.0), (1.0, 2.0, 0.0), (1.0, 2.0, 3.0)]


def test_convert_curve_vertices():
    curve, _ = curve_chain(TRAJECTORY)
    wire = model.convert_curve_into_wire(curve, [])
    check(wire.nb_corners() == 2 and wire.nb_lines() == 1, "chain ends only")
    check(corner_abscissas(wire) == [0.0, 6.0], "abscissas of the chain ends")
    check(line_vertices(wire) == [4], "all the curve vertices are in the Line")
    # A list of integers selects the vertices overload
    wire = model.convert_curve_into_wire(curve, [1])
    check(wire.nb_corners() == 3 and wire.nb_lines() == 2, "one internal Corner")
    check(corner_abscissas(wire) == [0.0, 1.0, 6.0], "abscissas of the Corners")
    check(line_vertices(wire) == [2, 4 - 1], "the two Lines share vertex 1")
    # Any order, duplicates and chain ends are ignored
    wire = model.convert_curve_into_wire(curve, [2, 1, 1, 0, 3])
    check(corner_abscissas(wire) == [0.0, 1.0, 3.0, 6.0], "duplicates are ignored")
    wire = model.convert_curve_into_wire(curve, corner_vertices=[2])
    check(corner_abscissas(wire) == [0.0, 3.0, 6.0], "keyword corner_vertices")
    check_raises(
        lambda: model.convert_curve_into_wire(curve, [4]),
        IndexError,
        "a Corner vertex out of the curve",
    )
    for beyond in (2**32, 2**32 + 1, 2**63 - 1):
        check_raises(
            lambda: model.convert_curve_into_wire(curve, [beyond]),
            IndexError,
            "a Corner vertex beyond the index range does not wrap",
        )
    check_raises(
        lambda: model.convert_curve_into_wire(curve, [-1]),
        IndexError,
        "a negative Corner vertex",
    )
    for wrong in ([1.0], [0.5], np.array([1.0])):
        check_raises(
            lambda: model.convert_curve_into_wire(curve, wrong),
            TypeError,
            "a non-integer Corner vertex",
        )
    for vertices in (np.array([1, 2], dtype=np.int64), np.array([1], dtype=np.int32)):
        wire = model.convert_curve_into_wire(curve, vertices)
        check(
            wire.nb_corners() == len(vertices) + 2 - (1 if 3 in vertices else 0),
            "an integer numpy array lists vertices",
        )
    check(
        corner_abscissas(model.convert_curve_into_wire(curve, np.array([1], dtype=np.int64)))
        == [0.0, 1.0, 6.0],
        "numpy int64 vertices",
    )
    # The 3D positions are in the active CRS COMPONENT_MESH_3D_CRS_NAME
    for line in wire.lines():
        manager = line.mesh().coordinate_reference_system_manager3D()
        check(
            manager.active_coordinate_reference_system_name()
            == model.COMPONENT_MESH_3D_CRS_NAME,
            "the 3D CRS COMPONENT_MESH_3D_CRS_NAME is active",
        )
        check(
            line.mesh().main_coordinate_reference_system_manager().active_coordinate_reference_system_name()
            is not None,
            "the main CRS manager is available",
        )


def test_convert_curve_abscissas():
    curve, _ = curve_chain(TRAJECTORY)
    # Floats are abscissas, even when they hit a vertex
    wire = model.convert_curve_into_wire_at_abscissas(curve, [1.0])
    check(corner_abscissas(wire) == [0.0, 1.0, 6.0], "float on a vertex")
    check(line_vertices(wire) == [2, 3], "no vertex inserted on a vertex")
    wire = model.convert_curve_into_wire_at_abscissas(curve, [0.5, 4.0])
    check(
        corner_abscissas(wire) == [0.0, 0.5, 4.0, 6.0],
        "Corners at inserted vertices",
    )
    check(line_vertices(wire) == [2, 2, 4], "vertices inserted by abscissa")
    # Whole numbers are abscissas too, positionally or by keyword
    wire = model.convert_curve_into_wire_at_abscissas(curve, [1, 5])
    check(corner_abscissas(wire) == [0.0, 1.0, 5.0, 6.0], "integer abscissas")
    wire = model.convert_curve_into_wire_at_abscissas(curve, [2])
    check(corner_abscissas(wire) == [0.0, 2.0, 6.0], "an integer is not a vertex")
    wire = model.convert_curve_into_wire_at_abscissas(curve, [3])
    check(corner_abscissas(wire) == [0.0, 3.0, 6.0], "an integer past the last vertex index")
    wire = model.convert_curve_into_wire_at_abscissas(curve, corner_abscissas=[1, 5])
    check(corner_abscissas(wire) == [0.0, 1.0, 5.0, 6.0], "integer abscissas by keyword")
    for values in (np.array([2], dtype=np.int64), np.array([2.0], dtype=np.float64)):
        wire = model.convert_curve_into_wire_at_abscissas(curve, values)
        check(corner_abscissas(wire) == [0.0, 2.0, 6.0], "numpy abscissas")
    wire = model.convert_curve_into_wire_at_abscissas(curve, corner_abscissas=[])
    check(wire.nb_corners() == 2, "empty abscissas")
    # Mixed numbers are abscissas
    wire = model.convert_curve_into_wire_at_abscissas(curve, [1, 2.5])
    check(
        corner_abscissas(wire) == [0.0, 1.0, 2.5, 6.0], "mixed list is read as abscissas"
    )
    check_raises(
        lambda: model.convert_curve_into_wire_at_abscissas(curve, [7.0]),
        basic.OpenGeodeDataError,
        "an abscissa after the end of the curve",
    )
    check_raises(
        lambda: model.convert_curve_into_wire_at_abscissas(curve, [-0.5]),
        basic.OpenGeodeDataError,
        "a negative abscissa",
    )
    check_raises(
        lambda: model.convert_curve_into_wire_at_abscissas(curve, ["a"]),
        TypeError,
        "a list of strings",
    )
    check_raises(
        lambda: model.convert_curve_into_wire_at_abscissas(curve),
        TypeError,
        "no corners argument",
    )


def read_log(line_mesh):
    manager = line_mesh.vertex_attribute_manager()
    attribute_ids = manager.attribute_ids_matching_name("log")
    check(len(attribute_ids) == 1, "the log attribute is copied on the Line mesh")
    return manager.find_read_only_attribute_double(attribute_ids[0])


def test_convert_curve_attributes():
    curve, curve_builder = curve_chain(TRAJECTORY)
    manager = curve.vertex_attribute_manager()
    attribute = manager.find_attribute_variable_double(
        manager.create_attribute_variable_double("log", 0.0)
    )
    for vertex, value in enumerate([0.0, 10.0, 30.0, 60.0]):
        attribute.set_value(vertex, value)
    wire = model.convert_curve_into_wire_at_abscissas(curve, [3.0])
    values = {}
    for line in wire.lines():
        log = read_log(line.mesh())
        for vertex in range(line.mesh().nb_vertices()):
            values[line.mesh().point(vertex).value(0)] = log.value(vertex)
    check(values[3.0] == 30.0 and values[1.0] == 10.0, "attributes copied on vertices")
    wire = model.convert_curve_into_wire_at_abscissas(curve, [2.0])
    values = {}
    for line in wire.lines():
        log = read_log(line.mesh())
        for vertex in range(line.mesh().nb_vertices()):
            values[line.mesh().point(vertex).value(0)] = log.value(vertex)
    check(
        math.isclose(values[2.0], 20.0),
        "double attributes are interpolated on inserted vertices",
    )


def test_wire_trajectory_point():
    curve, _ = curve_chain(TRAJECTORY)
    wire = model.convert_curve_into_wire_at_abscissas(curve, [2.0])
    for abscissa, coordinates in (
        (0.0, [0.0, 0.0, 0.0]),
        (2.0, [1.0, 1.0, 0.0]),
        (0.5, [0.5, 0.0, 0.0]),
        (4.5, [1.0, 2.0, 1.5]),
        (6, [1.0, 2.0, 3.0]),
    ):
        point = model.wire_trajectory_point(wire, abscissa)
        check(
            point.inexact_equal(geom.Point3D(coordinates)),
            f"trajectory point at abscissa {abscissa}",
        )
    point = model.wire_trajectory_point(wire=wire, abscissa=1.5)
    check(point.inexact_equal(geom.Point3D([1.0, 0.5, 0.0])), "keyword arguments")
    for abscissa in (-0.5, 6.5):
        check_raises(
            lambda: model.wire_trajectory_point(wire, abscissa),
            basic.OpenGeodeDataError,
            "an abscissa outside the Wire",
        )
    corner_only = model.Wire()
    builder = model.WireBuilder(corner_only)
    corner = corner_only.corner(builder.add_corner())
    builder.corner_mesh_builder(corner).create_point(geom.Point1D([1.0]))
    check_raises(
        lambda: model.wire_trajectory_point(corner_only, 1.0),
        basic.OpenGeodeDataError,
        "a Wire without active 3D CRS",
    )


def test_component_mesh_vertex_point3D():
    curve, _ = curve_chain(TRAJECTORY)
    wire = model.convert_curve_into_wire(curve, [1])
    # The Corners are on curve vertices: their 3D point is the curve point
    abscissas = {0.0: 0, 1.0: 1, 6.0: 3}
    for corner in wire.corners():
        abscissa = corner.mesh().point(0).value(0)
        check(
            model.component_mesh_vertex_point3D(corner, 0).inexact_equal(
                geom.Point3D(list(TRAJECTORY[abscissas[abscissa]]))
            ),
            "3D point of a Corner vertex",
        )
        check_raises(
            lambda: model.component_mesh_vertex_point3D(corner, 1),
            IndexError,
            "a vertex out of the Corner mesh",
        )
    for line in wire.lines():
        line_mesh = line.mesh()
        for vertex in range(line_mesh.nb_vertices()):
            abscissa = line_mesh.point(vertex).value(0)
            check(
                model.component_mesh_vertex_point3D(line=line, vertex=vertex).inexact_equal(
                    model.wire_trajectory_point(wire, abscissa)
                ),
                "3D point of a Line vertex",
            )
        check_raises(
            lambda: model.component_mesh_vertex_point3D(line, line_mesh.nb_vertices()),
            IndexError,
            "a vertex out of the Line mesh",
        )
        check_raises(
            lambda: model.component_mesh_vertex_point3D(line, -1),
            TypeError,
            "a negative vertex",
        )
    corner_only = model.Wire()
    builder = model.WireBuilder(corner_only)
    corner = corner_only.corner(builder.add_corner())
    builder.corner_mesh_builder(corner).create_point(geom.Point1D([1.0]))
    check_raises(
        lambda: model.component_mesh_vertex_point3D(corner, 0),
        basic.OpenGeodeDataError,
        "a Corner mesh without active 3D CRS",
    )


def test_convert_curve_errors():
    curve, curve_builder = curve_chain(TRAJECTORY)
    curve_builder.create_point(geom.Point3D([9.0, 9.0, 9.0]))
    curve_builder.create_point(geom.Point3D([9.0, 9.0, 10.0]))
    curve_builder.create_edge_with_vertices(4, 5)
    for convert, argument in (
        (model.convert_curve_into_wire, []),
        (model.convert_curve_into_wire_at_abscissas, [0.5]),
    ):
        check_raises(
            lambda: convert(curve, argument),
            basic.OpenGeodeDataError,
            "a disconnected curve is not a chain",
        )
    branching, _ = curve_chain([(0.0, 0.0, 0.0), (1.0, 0.0, 0.0), (2.0, 0.0, 0.0)])
    branching_builder = mesh.EdgedCurveBuilder3D.create(branching)
    branching_builder.create_point(geom.Point3D([1.0, 1.0, 0.0]))
    branching_builder.create_edge_with_vertices(1, 3)
    check_raises(
        lambda: model.convert_curve_into_wire(branching, []),
        basic.OpenGeodeDataError,
        "a branching curve is not a chain",
    )
    check_raises(
        lambda: model.convert_curve_into_wire(mesh.EdgedCurve3D.create(), []),
        basic.OpenGeodeDataError,
        "an empty curve",
    )


def test_builder_lifetime():
    wire = model.Wire()
    builder = model.WireBuilder(wire)
    check(builder._model is wire, "the builder remembers its Wire")
    corner = builder.add_corner()
    corner_builder = builder.corner_mesh_builder(wire.corner(corner))
    check(corner_builder.create_point(geom.Point1D([2.0])) == 0, "create_point")
    check_raises(
        lambda: corner_builder.set_point(5, geom.Point1D([1.0])),
        IndexError,
        "set_point out of range on a Corner mesh",
    )


def test_repr():
    wire = model.Wire()
    check(
        repr(wire) == f"Wire(id='{wire.id().string()}', nb_corners=0, nb_lines=0)",
        "Wire repr",
    )
    model.WireBuilder(wire).add_corner()
    check(
        repr(wire) == f"Wire(id='{wire.id().string()}', nb_corners=1, nb_lines=0)",
        "Wire repr with a Corner",
    )


if __name__ == "__main__":
    model.OpenGeodeModelLibrary.initialize()
    test_components()
    test_relationships()
    test_collections()
    test_removal()
    test_mesh_impl()
    test_unique_vertices()
    test_copy_and_io()
    test_convert_curve_vertices()
    test_convert_curve_abscissas()
    test_convert_curve_attributes()
    test_convert_curve_errors()
    test_wire_trajectory_point()
    test_component_mesh_vertex_point3D()
    test_builder_lifetime()
    test_repr()
