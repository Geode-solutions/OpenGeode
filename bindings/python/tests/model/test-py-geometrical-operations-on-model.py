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

import os

import geode_test_env

import opengeode_py_basic as basic
import opengeode_py_geometry as geometry
import opengeode_py_model as model
import opengeode


def check(condition, message):
    if not condition:
        raise ValueError(f"[Test] {message}")


def check_raises(function, error, message):
    try:
        function()
    except error:
        return
    raise ValueError(f"[Test] {message} should raise {error.__name__}")


def component_mesh(mod, component_id):
    dimension = 3 if isinstance(mod, model.BRep) else 2
    types = {
        "Corner": mod.corner,
        "Line": mod.line,
        "Surface": mod.surface,
    }
    if dimension == 3:
        types["Block"] = mod.block
    for name, getter in types.items():
        component_class = getattr(model, f"{name}{dimension}D")
        if component_id.type == component_class.component_type_static():
            return getter(component_id.id).mesh()
    raise ValueError(f"[Test] Unknown component type {component_id.type}")


def check_unique_vertices(mod, name):
    for unique_vertex in range(mod.nb_unique_vertices()):
        vertices = mod.component_mesh_vertices(unique_vertex)
        if not vertices:
            continue
        point = mod.point(unique_vertex)
        first = component_mesh(mod, vertices[0].component_id).point(vertices[0].vertex)
        check(point == first, f"{name}: point of unique vertex {unique_vertex} is the point of its first component mesh vertex")
        for vertex in vertices:
            vertex_point = component_mesh(mod, vertex.component_id).point(vertex.vertex)
            check(vertex_point == point, f"{name}: component mesh vertices of unique vertex {unique_vertex} stay together")


def check_box(box, expected_min, expected_max, name):
    check(
        box.min().inexact_equal(expected_min) and box.max().inexact_equal(expected_max),
        f"{name}: bounding box {box.min()} - {box.max()} instead of {expected_min} - {expected_max}",
    )


def scaled3(point, scale):
    return geometry.Point3D([point.value(d) * scale[d] for d in range(3)])


def load_layers(data_dir):
    filename = os.path.join(data_dir, "layers.og_brep")
    return opengeode.load_one(model.load_brep(filename), filename)


def test_brep(data_dir):
    # Issue #1417: exaggerate the vertical scale of a BRep ten times
    scale = [1.0, 1.0, 10.0]
    brep = load_layers(data_dir)
    box = brep.bounding_box()
    expected_min = scaled3(box.min(), scale)
    expected_max = scaled3(box.max(), scale)
    model.rescale_brep(brep, model.BRepBuilder(brep), scale)
    check_box(brep.bounding_box(), expected_min, expected_max, "rescale_brep")
    check_unique_vertices(brep, "rescale_brep")

    brep = load_layers(data_dir)
    calls = []

    def exaggerate(point):
        calls.append(point)
        return scaled3(point, scale)

    nb_unique_vertices = brep.nb_unique_vertices()
    nb_isolated = sum(brep.is_unique_vertex_isolated(v) for v in range(nb_unique_vertices))
    model.transform_brep(model=brep, builder=model.BRepBuilder(brep), transform=exaggerate)
    check_box(brep.bounding_box(), expected_min, expected_max, "transform_brep")
    check_unique_vertices(brep, "transform_brep")
    check(
        len(calls) == nb_unique_vertices - nb_isolated,
        f"transform_brep calls the transform once per unique vertex ({len(calls)} calls)",
    )
    # The transform receives copies: the model moved, the received points did not
    check(
        any(calls[i] != brep.point(i) for i in range(len(calls))),
        "transform_brep gives copies of the points to the transform",
    )

    builder = model.BRepBuilder(brep)
    translation = geometry.Vector3D([1.0, -2.0, 3.0])
    model.translate_brep(model=brep, builder=builder, translation=translation)
    check_box(
        brep.bounding_box(),
        expected_min + translation,
        expected_max + translation,
        "translate_brep",
    )
    check_unique_vertices(brep, "translate_brep")
    check_raises(
        lambda: model.rescale_brep(brep, builder, [1.0, 2.0]),
        TypeError,
        "rescale_brep with 2 scale factors",
    )

    # point / set_point round trip
    target = geometry.Point3D([1.5, 2.5, 3.5])
    builder.set_point(unique_vertex_id=0, point=target)
    check(brep.point(unique_vertex_id=0) == target, "BRep.point after BRepBuilder.set_point")
    check_unique_vertices(brep, "set_point")
    returned = brep.point(0)
    builder.set_point(0, geometry.Point3D([0.0, 0.0, 0.0]))
    check(returned == target, "BRep.point returns a copy")
    nb = brep.nb_unique_vertices()
    check_raises(lambda: brep.point(nb), IndexError, "BRep.point out of range")
    check_raises(lambda: builder.set_point(nb, target), IndexError, "BRepBuilder.set_point out of range")
    isolated = builder.create_unique_vertex()
    check_raises(lambda: brep.point(isolated), basic.OpenGeodeDataError, "BRep.point of an isolated unique vertex")
    builder.set_point(isolated, target)  # nothing to move

    # The builder of another BRep is refused
    other = load_layers(data_dir)
    check_raises(
        lambda: model.translate_brep(brep, model.BRepBuilder(other), translation),
        ValueError,
        "translate_brep with the builder of another BRep",
    )
    check_raises(
        lambda: model.transform_brep(brep, model.BRepBuilder(other), exaggerate),
        ValueError,
        "transform_brep with the builder of another BRep",
    )
    check(other.bounding_box().min().inexact_equal(box.min()), "the other BRep is unchanged")

    # Errors of the transform are propagated
    def failing(point):
        raise KeyError("failing transform")

    check_raises(lambda: model.transform_brep(brep, builder, failing), KeyError, "transform_brep with a failing transform")
    check_raises(
        lambda: model.transform_brep(brep, builder, lambda point: 1.0),
        RuntimeError,
        "transform_brep with a transform not returning a Point3D",
    )


def build_section():
    # A Corner and a Line sharing a unique vertex, and a Line vertex without
    # unique vertex
    section = model.Section()
    builder = model.SectionBuilder(section)
    corner = section.corner(builder.add_corner())
    line = section.line(builder.add_line())
    builder.corner_mesh_builder(corner).create_point(geometry.Point2D([1.0, 1.0]))
    line_builder = builder.line_mesh_builder(line)
    line_builder.create_point(geometry.Point2D([1.0, 1.0]))
    line_builder.create_point(geometry.Point2D([3.0, 2.0]))
    line_builder.create_edge_with_vertices(0, 1)
    shared = builder.create_unique_vertex()
    builder.set_unique_vertex(model.ComponentMeshVertex(corner.component_id(), 0), shared)
    builder.set_unique_vertex(model.ComponentMeshVertex(line.component_id(), 0), shared)
    isolated = builder.create_unique_vertex()
    return section, builder, corner, line, shared, isolated


def test_section():
    section, builder, corner, line, shared, isolated = build_section()
    calls = []

    def move(point):
        calls.append(point)
        return geometry.Point2D([2 * point.value(0), point.value(1) - 1])

    model.transform_section(model=section, builder=builder, transform=move)
    check(len(calls) == 2, f"transform_section: once for the shared unique vertex, once for the free vertex ({len(calls)} calls)")
    check(section.point(shared) == geometry.Point2D([2.0, 0.0]), "transform_section moves the shared unique vertex")
    check(corner.mesh().point(0) == geometry.Point2D([2.0, 0.0]), "transform_section moves the Corner")
    check(line.mesh().point(0) == geometry.Point2D([2.0, 0.0]), "transform_section moves the shared Line vertex")
    check(line.mesh().point(1) == geometry.Point2D([6.0, 1.0]), "transform_section moves the vertex without unique vertex")
    check_raises(lambda: section.point(isolated), basic.OpenGeodeDataError, "Section.point of an isolated unique vertex")

    model.rescale_section(section, builder, [0.5, 2.0])
    check_box(section.bounding_box(), geometry.Point2D([1.0, 0.0]), geometry.Point2D([3.0, 2.0]), "rescale_section")
    check_unique_vertices(section, "rescale_section")
    check_raises(lambda: model.rescale_section(section, builder, [1.0, 2.0, 3.0]), TypeError, "rescale_section with 3 scale factors")

    model.translate_section(section, builder, geometry.Vector2D([-1.0, 1.0]))
    check_box(section.bounding_box(), geometry.Point2D([0.0, 1.0]), geometry.Point2D([2.0, 3.0]), "translate_section")

    builder.set_point(unique_vertex_id=shared, point=geometry.Point2D([5.0, 5.0]))
    check(section.point(unique_vertex_id=shared) == geometry.Point2D([5.0, 5.0]), "Section.point after SectionBuilder.set_point")
    check(corner.mesh().point(0) == geometry.Point2D([5.0, 5.0]), "SectionBuilder.set_point moves the Corner")
    check(line.mesh().point(0) == geometry.Point2D([5.0, 5.0]), "SectionBuilder.set_point moves the Line vertex")
    check(line.mesh().point(1) == geometry.Point2D([2.0, 3.0]), "SectionBuilder.set_point leaves the other vertices")
    nb = section.nb_unique_vertices()
    check_raises(lambda: section.point(nb), IndexError, "Section.point out of range")
    check_raises(lambda: builder.set_point(nb, geometry.Point2D([0.0, 0.0])), IndexError, "SectionBuilder.set_point out of range")

    other, other_builder, *_ = build_section()
    check_raises(
        lambda: model.rescale_section(section, other_builder, [2.0, 2.0]),
        ValueError,
        "rescale_section with the builder of another Section",
    )
    check(other.point(0) == geometry.Point2D([1.0, 1.0]), "the other Section is unchanged")


if __name__ == "__main__":
    model.OpenGeodeModelLibrary.initialize()
    data_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), "../../../../tests/data"))
    test_brep(data_dir)
    test_section()
