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

import numpy as np

import opengeode_py_basic as basic
import opengeode_py_geometry as geom
import opengeode_py_mesh as mesh
import opengeode_py_model as model

# Name of the inactive 3D CRS: the 3D "points" of the 3D surface the 2D
# surfaces are converted from
OTHER_CRS_NAME = "points"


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


def position3d(point):
    """3D position of a 2D vertex in the active 3D CRS"""
    return geom.Point3D([point.value(0), 5.0, point.value(1)])


def other3d(point):
    """3D position of a 2D vertex in the inactive 3D CRS"""
    return geom.Point3D([point.value(0), point.value(1), 0.0])


def value(vertex):
    return 10.0 * vertex


def triangulated_surface(points, triangles):
    """A TriangulatedSurface2D with two 3D CRSs: COMPONENT_MESH_3D_CRS_NAME
    (active, at position3d) and OTHER_CRS_NAME (at other3d), and a double
    vertex attribute "value". Python cannot create a 3D CRS on a 2D mesh: the
    surface is built in 3D, given a second 3D CRS, then converted into 2D,
    which keeps both 3D CRSs."""
    surface3d = mesh.TriangulatedSurface3D.create()
    builder3d = mesh.TriangulatedSurfaceBuilder3D.create(surface3d)
    for x, y in points:
        builder3d.create_point(geom.Point3D([x, y, 0.0]))
    for triangle in triangles:
        builder3d.create_triangle(triangle)
    mesh.create_surface_mesh_coordinate_system3D(
        surface3d,
        builder3d,
        model.COMPONENT_MESH_3D_CRS_NAME,
        geom.CoordinateSystem2D(),
        geom.CoordinateSystem2D(),
    )
    surface = mesh.convert_triangulated_surface3D_into_2D(surface3d, 2)
    builder = mesh.TriangulatedSurfaceBuilder2D.create(surface)
    crs_builder = builder.coordinate_reference_system_manager_builder3D()
    crs_builder.set_active_coordinate_reference_system(model.COMPONENT_MESH_3D_CRS_NAME)
    active = crs_builder.coordinate_reference_system(model.COMPONENT_MESH_3D_CRS_NAME)
    manager = surface.vertex_attribute_manager()
    attribute = manager.find_attribute_variable_double(
        manager.create_attribute_variable_double("value", -1.0)
    )
    for vertex in range(surface.nb_vertices()):
        active.set_point(vertex, position3d(surface.point(vertex)))
        attribute.set_value(vertex, value(vertex))
    crs_manager = surface.coordinate_reference_system_manager3D()
    check(
        sorted(crs_manager.coordinate_reference_system_names())
        == sorted([model.COMPONENT_MESH_3D_CRS_NAME, OTHER_CRS_NAME]),
        "the input surface has the two 3D CRSs",
    )
    return surface


def triangle_grid():
    """3x3 vertices grid: vertex = 3 * j + i at (i, j), 8 triangles"""
    points = [(i, j) for j in range(3) for i in range(3)]
    triangles = []
    for j in range(2):
        for i in range(2):
            vertex = 3 * j + i
            triangles.append([vertex, vertex + 1, vertex + 4])
            triangles.append([vertex, vertex + 4, vertex + 3])
    return triangulated_surface(points, triangles)


def holed_grid():
    """4x4 vertices grid: vertex = 4 * j + i at (i, j), 8 quads around a
    central hole, without 3D CRS or attribute"""
    surface = mesh.PolygonalSurface2D.create()
    builder = mesh.PolygonalSurfaceBuilder2D.create(surface)
    for j in range(4):
        for i in range(4):
            builder.create_point(geom.Point2D([i, j]))
    for j in range(3):
        for i in range(3):
            if i == 1 and j == 1:
                continue
            vertex = 4 * j + i
            builder.create_polygon([vertex, vertex + 1, vertex + 5, vertex + 4])
    return surface


def unique_vertex(section, component, vertex):
    return section.unique_vertex(model.ComponentMeshVertex(component.component_id(), vertex))


def single_surface(section):
    check(section.nb_surfaces() == 1, "the Section should have one Surface")
    return section.surfaces()[0]


def check_mesh_crs(component_mesh):
    crs_manager = component_mesh.coordinate_reference_system_manager3D()
    check(
        sorted(crs_manager.coordinate_reference_system_names())
        == sorted([model.COMPONENT_MESH_3D_CRS_NAME, OTHER_CRS_NAME]),
        "a component mesh has the two 3D CRSs of the surface",
    )
    check(
        crs_manager.active_coordinate_reference_system_name()
        == model.COMPONENT_MESH_3D_CRS_NAME,
        "the COMPONENT_MESH_3D_CRS_NAME CRS stays active",
    )


def check_component_vertices(section, surface, component):
    component_mesh = component.mesh()
    check_mesh_crs(component_mesh)
    manager = component_mesh.vertex_attribute_manager()
    value_ids = manager.attribute_ids_matching_name("value")
    check(len(value_ids) == 1, "the value attribute is on every component mesh once")
    attribute = manager.find_read_only_attribute_double(value_ids[0])
    other = component_mesh.coordinate_reference_system_manager3D().find_coordinate_reference_system(
        OTHER_CRS_NAME
    )
    for vertex in range(component_mesh.nb_vertices()):
        surface_vertex = unique_vertex(section, component, vertex)
        check(
            0 <= surface_vertex < surface.nb_vertices(),
            "every component vertex has the unique vertex of its surface vertex",
        )
        check(
            component_mesh.point(vertex).inexact_equal(surface.point(surface_vertex)),
            "the 2D point is the surface point",
        )
        check(
            model.component_mesh_vertex_point3D(component, vertex).inexact_equal(
                position3d(surface.point(surface_vertex))
            ),
            "component_mesh_vertex_point3D reads the active 3D CRS",
        )
        check(
            other.point(vertex).inexact_equal(other3d(surface.point(surface_vertex))),
            "the inactive 3D CRS is copied",
        )
        check(
            abs(attribute.value(vertex) - value(surface_vertex)) < basic.GLOBAL_EPSILON,
            "the attribute values are copied",
        )
    nb_vertices = component_mesh.nb_vertices()
    check_raises(
        lambda: model.component_mesh_vertex_point3D(component, nb_vertices),
        IndexError,
        "component_mesh_vertex_point3D with a vertex out of the mesh",
    )
    check_raises(
        lambda: model.component_mesh_vertex_point3D(component, -1),
        TypeError,
        "component_mesh_vertex_point3D with a negative vertex",
    )


def check_vertices(section, surface):
    for corner in section.corners():
        check_component_vertices(section, surface, corner)
    for line in section.lines():
        check_component_vertices(section, surface, line)
    for section_surface in section.surfaces():
        check_component_vertices(section, surface, section_surface)


def check_lines_on_surface(section):
    surface = single_surface(section)
    for line in section.lines():
        check(
            section.is_boundary(line.id(), surface.id()),
            "every Line is a boundary of the Surface",
        )
    check(
        section.nb_boundaries(surface.id()) == section.nb_lines(),
        "the Surface boundaries are the Lines",
    )


def test_single_loop():
    grid = triangle_grid()
    section = model.convert_surface_into_section(grid, [])
    check(
        section.nb_corners() == 1 and section.nb_lines() == 1,
        "single loop: 1 Corner and 1 Line",
    )
    check(
        section.nb_unique_vertices() == grid.nb_vertices(),
        "one unique vertex per surface vertex",
    )
    surface = single_surface(section)
    check(
        surface.mesh().type_name().get() == "TriangulatedSurface2D",
        "the Surface mesh is triangulated",
    )
    check(
        surface.mesh().nb_polygons() == grid.nb_polygons(),
        "the Surface mesh copies the polygons",
    )
    corner = section.corners()[0]
    line = section.lines()[0]
    check(unique_vertex(section, corner, 0) == 0, "the Corner is on the lowest border vertex")
    check(
        section.nb_boundaries(line.id()) == 1
        and section.is_boundary(corner.id(), line.id()),
        "the closed Line has its Corner as boundary once",
    )
    check(
        line.mesh().nb_vertices() == 9 and line.mesh().nb_edges() == 8,
        "the closed Line has 8 edges and 9 vertices",
    )
    check(
        unique_vertex(section, line, 0) == 0 and unique_vertex(section, line, 8) == 0,
        "the closed Line starts and ends on the Corner",
    )
    check(section.is_line_closed(line), "the single Line is closed")
    check_lines_on_surface(section)
    check_vertices(section, grid)


def check_square_sides(section):
    check(
        section.nb_corners() == 4 and section.nb_lines() == 4,
        "square: 4 Corners and 4 Lines",
    )
    corner_vertices = {
        unique_vertex(section, corner, 0): corner for corner in section.corners()
    }
    check(sorted(corner_vertices) == [0, 2, 6, 8], "the Corners are on the given vertices")
    for line in section.lines():
        check(
            line.mesh().nb_vertices() == 3 and not section.is_line_closed(line),
            "each side is an open Line of 2 edges",
        )
        ends = {unique_vertex(section, line, 0), unique_vertex(section, line, 2)}
        for vertex, corner in corner_vertices.items():
            check(
                section.is_boundary(corner.id(), line.id()) == (vertex in ends),
                "Corner-Line boundary relationships",
            )


def test_corner_vertices():
    grid = triangle_grid()
    # Any order, duplicates ignored
    section = model.convert_surface_into_section(grid, [8, 2, 0, 6, 2])
    check_square_sides(section)
    check_lines_on_surface(section)
    check_vertices(section, grid)
    section = model.convert_surface_into_section(surface=grid, corner_vertices=[0, 2, 6, 8])
    check_square_sides(section)
    for vertices in (
        np.array([0, 2, 6, 8], dtype=np.int64),
        np.array([0, 2, 6, 8], dtype=np.int32),
    ):
        check_square_sides(model.convert_surface_into_section(grid, vertices))
    # A loop holding a given Corner gets no Corner at its lowest vertex
    section = model.convert_surface_into_section(grid, [1])
    check(
        section.nb_corners() == 1 and unique_vertex(section, section.corners()[0], 0) == 1,
        "a given Corner replaces the lowest vertex Corner",
    )
    check(
        section.nb_lines() == 1 and section.is_line_closed(section.lines()[0]),
        "one Corner gives one closed Line",
    )
    # Two Corners split the border loop into two Lines
    section = model.convert_surface_into_section(grid, [7, 1])
    check(section.nb_corners() == 2 and section.nb_lines() == 2, "two Corners, two Lines")
    check(
        [line.mesh().nb_vertices() for line in section.lines()] == [5, 5],
        "the Lines run between the two Corners",
    )
    check_vertices(section, grid)


def test_hole():
    grid = holed_grid()
    section = model.convert_surface_into_section(grid, [])
    check(
        section.nb_corners() == 2 and section.nb_lines() == 2,
        "holed surface: 2 Corners and 2 Lines",
    )
    surface = single_surface(section)
    check(
        surface.mesh().type_name().get() == "PolygonalSurface2D",
        "the Surface mesh is polygonal",
    )
    corner_vertices = set()
    for corner in section.corners():
        corner_vertices.add(unique_vertex(section, corner, 0))
        check(
            corner.mesh().coordinate_reference_system_manager3D().nb_coordinate_reference_systems()
            == 0,
            "no 3D CRS is created",
        )
        check_raises(
            lambda: model.component_mesh_vertex_point3D(corner, 0),
            basic.OpenGeodeDataError,
            "component_mesh_vertex_point3D without active 3D CRS",
        )
    check(corner_vertices == {0, 5}, "the Corners are on the lowest vertex of each loop")
    for line in section.lines():
        check(section.is_line_closed(line), "each loop Line is closed")
        nb_vertices = line.mesh().nb_vertices()
        check(nb_vertices in (13, 5), "number of vertices of a loop Line")
        for vertex in range(nb_vertices):
            check(
                line.mesh()
                .point(vertex)
                .inexact_equal(grid.point(unique_vertex(section, line, vertex))),
                "Line points",
            )
    check_lines_on_surface(section)


def test_pinch():
    # Two triangles sharing vertex 0 only
    surface = triangulated_surface(
        [(0, 0), (1, 0), (1, 1), (-1, 0), (-1, -1)], [[0, 1, 2], [0, 3, 4]]
    )
    section = model.convert_surface_into_section(surface, [])
    check(
        section.nb_corners() == 1 and section.nb_lines() == 2,
        "pinched surface: 1 Corner and 2 Lines",
    )
    corner = section.corners()[0]
    check(unique_vertex(section, corner, 0) == 0, "the Corner is on the pinch vertex")
    for line in section.lines():
        check(
            section.is_line_closed(line)
            and section.is_boundary(corner.id(), line.id())
            and line.mesh().nb_edges() == 3,
            "each triangle border is a closed Line on the pinch Corner",
        )
    check_lines_on_surface(section)
    check_vertices(section, surface)


def test_errors():
    check_raises(
        lambda: model.convert_surface_into_section(mesh.TriangulatedSurface2D.create(), []),
        basic.OpenGeodeDataError,
        "an empty surface",
    )
    grid = triangle_grid()
    check_raises(
        lambda: model.convert_surface_into_section(grid, [9]),
        IndexError,
        "a Corner vertex out of the surface",
    )
    for beyond in (2**32, 2**32 + 2, 2**63 - 1):
        check_raises(
            lambda: model.convert_surface_into_section(grid, [beyond]),
            IndexError,
            "a Corner vertex beyond the index range does not wrap",
        )
    check_raises(
        lambda: model.convert_surface_into_section(grid, [-1]),
        IndexError,
        "a negative Corner vertex",
    )
    check_raises(
        lambda: model.convert_surface_into_section(grid, [4]),
        basic.OpenGeodeDataError,
        "an interior Corner vertex",
    )
    for wrong in ([1.0], [0.5], np.array([1.0]), ["a"]):
        check_raises(
            lambda: model.convert_surface_into_section(grid, wrong),
            TypeError,
            "a non-integer Corner vertex",
        )
    check_raises(
        lambda: model.convert_surface_into_section(grid),
        TypeError,
        "no corner_vertices argument",
    )
    disconnected = triangulated_surface(
        [(0, 0), (1, 0), (0, 1), (5, 0), (6, 0), (5, 1)], [[0, 1, 2], [3, 4, 5]]
    )
    check_raises(
        lambda: model.convert_surface_into_section(disconnected, []),
        basic.OpenGeodeDataError,
        "a disconnected surface",
    )
    isolated = triangulated_surface([(0, 0), (1, 0), (0, 1), (5, 5)], [[0, 1, 2]])
    check_raises(
        lambda: model.convert_surface_into_section(isolated, []),
        basic.OpenGeodeDataError,
        "a surface with an isolated vertex",
    )
    non_manifold = triangulated_surface(
        [(0, 0), (1, 0), (0, 1), (0, -1), (1, 1)], [[0, 1, 2], [1, 0, 3], [0, 1, 4]]
    )
    check_raises(
        lambda: model.convert_surface_into_section(non_manifold, []),
        basic.OpenGeodeDataError,
        "a surface with a non-manifold edge",
    )


def test_point3d_errors():
    section = model.convert_surface_into_section(triangle_grid(), [])
    surface = single_surface(section)
    check(
        model.component_mesh_vertex_point3D(surface=surface, vertex=4).inexact_equal(
            geom.Point3D([1.0, 5.0, 1.0])
        ),
        "component_mesh_vertex_point3D keywords on a Surface",
    )
    check(
        model.component_mesh_vertex_point3D(corner=section.corners()[0], vertex=0).inexact_equal(
            geom.Point3D([0.0, 5.0, 0.0])
        ),
        "component_mesh_vertex_point3D keywords on a Corner",
    )
    check_raises(
        lambda: model.component_mesh_vertex_point3D(surface, 1.0),
        TypeError,
        "a float vertex",
    )
    check_raises(
        lambda: model.component_mesh_vertex_point3D(section, 0),
        TypeError,
        "a Section is not a component",
    )
    # Without active 3D CRS: the CRS exists but is no longer active
    surface_mesh = surface.mesh()
    builder = model.SectionBuilder(section)
    mesh_builder = builder.surface_mesh_builder(surface)
    mesh_builder.coordinate_reference_system_manager_builder3D().delete_coordinate_reference_system(
        model.COMPONENT_MESH_3D_CRS_NAME
    )
    check(
        surface_mesh.coordinate_reference_system_manager3D().active_coordinate_reference_system_name()
        == "",
        "no active 3D CRS after deleting the active one",
    )
    check_raises(
        lambda: model.component_mesh_vertex_point3D(surface, 0),
        basic.OpenGeodeDataError,
        "a mesh without active 3D CRS",
    )


def test_constant():
    check(
        isinstance(model.COMPONENT_MESH_3D_CRS_NAME, str)
        and model.COMPONENT_MESH_3D_CRS_NAME == "position_3D",
        "COMPONENT_MESH_3D_CRS_NAME is the str position_3D",
    )


if __name__ == "__main__":
    model.OpenGeodeModelLibrary.initialize()
    test_constant()
    test_single_loop()
    test_corner_vertices()
    test_hole()
    test_pinch()
    test_errors()
    test_point3d_errors()
