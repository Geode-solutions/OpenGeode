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


import gc
import os

import geode_test_env

import opengeode
import opengeode_py_mesh as mesh
import opengeode_py_model as model


def check_type(obj, expected, message):
    if type(obj) is not expected:
        raise ValueError(
            "[Test] {}: got {}, expected {}".format(
                message, type(obj).__name__, expected.__name__
            )
        )


def test_block_meshes():
    brep = model.BRep()
    builder = model.BRepBuilder(brep)
    for impl, expected in [
        (None, mesh.PolyhedralSolid3D),
        ("OpenGeodePolyhedralSolid3D", mesh.PolyhedralSolid3D),
        ("OpenGeodeTetrahedralSolid3D", mesh.TetrahedralSolid3D),
        ("OpenGeodeHybridSolid3D", mesh.HybridSolid3D),
    ]:
        if impl is None:
            block_id = builder.add_block()
        else:
            block_id = builder.add_block(mesh.MeshImpl(impl))
        check_type(brep.block(block_id).mesh(), expected, "Block3D.mesh() of {}".format(impl))


def test_surface_meshes():
    brep = model.BRep()
    builder = model.BRepBuilder(brep)
    for impl, expected in [
        (None, mesh.PolygonalSurface3D),
        ("OpenGeodeTriangulatedSurface3D", mesh.TriangulatedSurface3D),
    ]:
        if impl is None:
            surface_id = builder.add_surface()
        else:
            surface_id = builder.add_surface(mesh.MeshImpl(impl))
        check_type(brep.surface(surface_id).mesh(), expected, "Surface3D.mesh() of {}".format(impl))

    section = model.Section()
    section_builder = model.SectionBuilder(section)
    for impl, expected in [
        (None, mesh.PolygonalSurface2D),
        ("OpenGeodeTriangulatedSurface2D", mesh.TriangulatedSurface2D),
    ]:
        if impl is None:
            surface_id = section_builder.add_surface()
        else:
            surface_id = section_builder.add_surface(mesh.MeshImpl(impl))
        check_type(section.surface(surface_id).mesh(), expected, "Surface2D.mesh() of {}".format(impl))


def test_created_meshes():
    check_type(mesh.SolidMesh3D.create(), mesh.PolyhedralSolid3D, "SolidMesh3D.create()")
    tetrahedral = mesh.TetrahedralSolid3D.create()
    check_type(mesh.SolidMesh3D.clone(tetrahedral), mesh.TetrahedralSolid3D, "SolidMesh3D.clone()")
    curve = mesh.EdgedCurve3D.create()
    check_type(mesh.VertexSet.clone(curve), mesh.EdgedCurve3D, "VertexSet.clone() of an EdgedCurve3D")
    check_type(mesh.Graph.clone(mesh.EdgedCurve2D.create()), mesh.EdgedCurve2D, "Graph.clone() of an EdgedCurve2D")
    check_type(mesh.VertexSet.create(), mesh.VertexSet, "VertexSet.create()")


def test_converted_brep():
    test_dir = os.path.dirname(__file__)
    data_dir = os.path.abspath(os.path.join(test_dir, "../../../../tests/data"))
    brep_filename = os.path.join(data_dir, "test_mesh3.og_brep")
    brep = opengeode.load_one(model.load_brep(brep_filename), brep_filename)
    solid, _ = model.convert_brep_into_solid(brep)
    check_type(solid, mesh.TetrahedralSolid3D, "convert_brep_into_solid")


def test_created_surface_meshes():
    for dimension in [2, 3]:
        base = getattr(mesh, "SurfaceMesh{}D".format(dimension))
        polygonal = getattr(mesh, "PolygonalSurface{}D".format(dimension))
        triangulated = getattr(mesh, "TriangulatedSurface{}D".format(dimension))
        check_type(base.create(), polygonal, "SurfaceMesh{}D.create()".format(dimension))
        check_type(
            base.clone(triangulated.create()),
            triangulated,
            "SurfaceMesh{}D.clone() of a TriangulatedSurface{}D".format(dimension, dimension),
        )
        check_type(
            base.clone(polygonal.create()),
            polygonal,
            "SurfaceMesh{}D.clone() of a PolygonalSurface{}D".format(dimension, dimension),
        )


def test_cloned_regular_grids():
    grid3d = mesh.RegularGrid3D.create()
    mesh.RegularGridBuilder3D.create(grid3d).initialize_cartesian_grid(opengeode.Point3D([0, 0, 0]), [2, 2, 2], 1.0)
    check_type(mesh.SolidMesh3D.clone(grid3d), mesh.RegularGrid3D, "SolidMesh3D.clone() of a RegularGrid3D")
    check_type(mesh.VertexSet.clone(grid3d), mesh.RegularGrid3D, "VertexSet.clone() of a RegularGrid3D")
    # SurfaceMesh2D.clone copies the polygons one by one, which a non-empty
    # RegularGrid2D refuses: clone an empty one
    grid2d = mesh.RegularGrid2D.create()
    check_type(mesh.SurfaceMesh2D.clone(grid2d), mesh.RegularGrid2D, "SurfaceMesh2D.clone() of a RegularGrid2D")
    check_type(mesh.VertexSet.clone(grid2d), mesh.RegularGrid2D, "VertexSet.clone() of a RegularGrid2D")


def test_converted_surface_meshes():
    triangulated3d = mesh.TriangulatedSurface3D.create()
    builder3d = mesh.TriangulatedSurfaceBuilder3D.create(triangulated3d)
    for point in [[0, 0, 0], [1, 0, 0], [0, 1, 0]]:
        builder3d.create_point(opengeode.Point3D(point))
    builder3d.create_triangle([0, 1, 2])
    surface2d = mesh.convert_surface_mesh3D_into_2D(triangulated3d, 2)
    check_type(surface2d, mesh.PolygonalSurface2D, "convert_surface_mesh3D_into_2D")
    surface3d = mesh.convert_surface_mesh2D_into_3D(surface2d, 2, 1.0)
    check_type(surface3d, mesh.PolygonalSurface3D, "convert_surface_mesh2D_into_3D")
    if surface3d.nb_polygons() != 1:
        raise ValueError("[Test] The converted surface should have one polygon")


def test_converted_section():
    test_dir = os.path.dirname(__file__)
    data_dir = os.path.abspath(os.path.join(test_dir, "../../../../tests/data"))
    section_filename = os.path.join(data_dir, "quad.og_sctn")
    section = opengeode.load_one(model.load_section(section_filename), section_filename)
    surface, _ = model.convert_section_into_surface(section)
    check_type(surface, mesh.PolygonalSurface2D, "convert_section_into_surface")


def test_identity_and_lifetime():
    brep = model.BRep()
    builder = model.BRepBuilder(brep)
    block = brep.block(builder.add_block(mesh.MeshImpl("OpenGeodeTetrahedralSolid3D")))
    block_mesh = block.mesh()
    if block_mesh is not block.mesh():
        raise ValueError("[Test] Block3D.mesh() should return the same object")
    if block_mesh is not block.tetrahedral_mesh():
        raise ValueError("[Test] Block3D.mesh() and tetrahedral_mesh() should be the same object")
    del block, builder, brep
    gc.collect()
    check_type(block_mesh, mesh.TetrahedralSolid3D, "Block3D.mesh() after the BRep is released")
    if block_mesh.nb_vertices() != 0 or block_mesh.nb_polyhedra() != 0:
        raise ValueError("[Test] The block mesh should stay alive and empty")


def check_index_error(function, message):
    try:
        function()
    except IndexError:
        return
    raise ValueError("[Test] {} should raise IndexError".format(message))


def test_block_mesh_builders():
    brep = model.BRep()
    builder = model.BRepBuilder(brep)
    for impl, expected in [
        (None, mesh.PolyhedralSolidBuilder3D),
        ("OpenGeodeTetrahedralSolid3D", mesh.TetrahedralSolidBuilder3D),
        ("OpenGeodeHybridSolid3D", mesh.HybridSolidBuilder3D),
    ]:
        if impl is None:
            block_id = builder.add_block()
        else:
            block_id = builder.add_block(mesh.MeshImpl(impl))
        block = brep.block(block_id)
        check_type(
            builder.block_mesh_builder(block), expected, "block_mesh_builder() of {}".format(impl)
        )

    block = brep.block(builder.add_block(mesh.MeshImpl("OpenGeodeTetrahedralSolid3D")))
    mesh_builder = builder.block_mesh_builder(block)
    for point in [[0, 0, 0], [1, 0, 0], [0, 1, 0], [0, 0, 1]]:
        mesh_builder.create_point(opengeode.Point3D(point))
    if mesh_builder.create_tetrahedron([0, 1, 2, 3]) != 0:
        raise ValueError("[Test] create_tetrahedron should return 0")
    if block.mesh().nb_polyhedra() != 1:
        raise ValueError("[Test] The block mesh should have one tetrahedron")
    check_type(mesh_builder._mesh, mesh.TetrahedralSolid3D, "_mesh of block_mesh_builder()")
    check_index_error(
        lambda: mesh_builder.create_tetrahedron([0, 1, 2, 4]),
        "create_tetrahedron with vertex 4 of 4",
    )
    check_index_error(
        lambda: mesh_builder.set_point(4, opengeode.Point3D([0, 0, 0])),
        "set_point of vertex 4 of 4",
    )
    if block.mesh().nb_polyhedra() != 1:
        raise ValueError("[Test] A refused tetrahedron should not be created")


def test_surface_mesh_builders():
    brep = model.BRep()
    builder = model.BRepBuilder(brep)
    for impl, expected in [
        (None, mesh.PolygonalSurfaceBuilder3D),
        ("OpenGeodeTriangulatedSurface3D", mesh.TriangulatedSurfaceBuilder3D),
    ]:
        if impl is None:
            surface_id = builder.add_surface()
        else:
            surface_id = builder.add_surface(mesh.MeshImpl(impl))
        check_type(
            builder.surface_mesh_builder(brep.surface(surface_id)),
            expected,
            "surface_mesh_builder() 3D of {}".format(impl),
        )

    section = model.Section()
    section_builder = model.SectionBuilder(section)
    for impl, expected in [
        (None, mesh.PolygonalSurfaceBuilder2D),
        ("OpenGeodeTriangulatedSurface2D", mesh.TriangulatedSurfaceBuilder2D),
    ]:
        if impl is None:
            surface_id = section_builder.add_surface()
        else:
            surface_id = section_builder.add_surface(mesh.MeshImpl(impl))
        check_type(
            section_builder.surface_mesh_builder(section.surface(surface_id)),
            expected,
            "surface_mesh_builder() 2D of {}".format(impl),
        )

    surface = section.surface(section_builder.add_surface(mesh.MeshImpl("OpenGeodeTriangulatedSurface2D")))
    mesh_builder = section_builder.surface_mesh_builder(surface)
    for point in [[0, 0], [1, 0], [0, 1]]:
        mesh_builder.create_point(opengeode.Point2D(point))
    if mesh_builder.create_triangle([0, 1, 2]) != 0:
        raise ValueError("[Test] create_triangle should return 0")
    if surface.mesh().nb_polygons() != 1:
        raise ValueError("[Test] The surface mesh should have one triangle")
    check_index_error(
        lambda: mesh_builder.create_triangle([0, 1, 3]),
        "create_triangle with vertex 3 of 3",
    )


def test_created_mesh_builders():
    tetrahedral = mesh.TetrahedralSolid3D.create()
    tetrahedral_builder = mesh.SolidMeshBuilder3D.create(tetrahedral)
    check_type(tetrahedral_builder, mesh.TetrahedralSolidBuilder3D, "SolidMeshBuilder3D.create(TetrahedralSolid3D)")
    tetrahedral_builder.create_vertices(4)
    tetrahedral_builder.create_tetrahedron([0, 1, 2, 3])
    if tetrahedral.nb_polyhedra() != 1:
        raise ValueError("[Test] The tetrahedral solid should have one tetrahedron")
    check_index_error(
        lambda: tetrahedral_builder.create_tetrahedron([0, 1, 2, 4]),
        "SolidMeshBuilder3D.create(...).create_tetrahedron with vertex 4 of 4",
    )

    grid3d = mesh.RegularGrid3D.create()
    grid3d_builder = mesh.SolidMeshBuilder3D.create(grid3d)
    check_type(grid3d_builder, mesh.RegularGridBuilder3D, "SolidMeshBuilder3D.create(RegularGrid3D)")
    grid3d_builder.initialize_cartesian_grid(opengeode.Point3D([0, 0, 0]), [2, 2, 2], 1.0)
    if grid3d.nb_cells() != 8 or grid3d.nb_vertices() != 27:
        raise ValueError("[Test] The grid built through SolidMeshBuilder3D.create should have 8 cells")
    grid2d = mesh.RegularGrid2D.create()
    grid2d_builder = mesh.SurfaceMeshBuilder2D.create(grid2d)
    check_type(grid2d_builder, mesh.RegularGridBuilder2D, "SurfaceMeshBuilder2D.create(RegularGrid2D)")
    grid2d_builder.initialize_cartesian_grid(opengeode.Point2D([0, 0]), [3, 2], 1.0)
    if grid2d.nb_cells() != 6:
        raise ValueError("[Test] The grid built through SurfaceMeshBuilder2D.create should have 6 cells")

    check_type(
        mesh.SurfaceMeshBuilder3D.create(mesh.TriangulatedSurface3D.create()),
        mesh.TriangulatedSurfaceBuilder3D,
        "SurfaceMeshBuilder3D.create(TriangulatedSurface3D)",
    )
    check_type(
        mesh.SurfaceMeshBuilder2D.create(mesh.PolygonalSurface2D.create()),
        mesh.PolygonalSurfaceBuilder2D,
        "SurfaceMeshBuilder2D.create(PolygonalSurface2D)",
    )
    for dimension in [1, 2, 3]:
        curve_builder = mesh.GraphBuilder.create(getattr(mesh, "EdgedCurve{}D".format(dimension)).create())
        check_type(
            curve_builder,
            getattr(mesh, "EdgedCurveBuilder{}D".format(dimension)),
            "GraphBuilder.create(EdgedCurve{}D)".format(dimension),
        )
        curve_builder.create_vertices(2)
        check_index_error(
            lambda: curve_builder.create_edge_with_vertices(0, 2),
            "GraphBuilder.create(EdgedCurve{}D).create_edge_with_vertices with vertex 2 of 2".format(dimension),
        )
    check_type(mesh.GraphBuilder.create(mesh.Graph.create()), mesh.GraphBuilder, "GraphBuilder.create(Graph)")

    for mesh_type, expected in [
        (mesh.TetrahedralSolid3D, mesh.TetrahedralSolidBuilder3D),
        (mesh.PolyhedralSolid3D, mesh.PolyhedralSolidBuilder3D),
        (mesh.HybridSolid3D, mesh.HybridSolidBuilder3D),
        (mesh.RegularGrid3D, mesh.RegularGridBuilder3D),
        (mesh.TriangulatedSurface2D, mesh.TriangulatedSurfaceBuilder2D),
        (mesh.PolygonalSurface2D, mesh.PolygonalSurfaceBuilder2D),
        (mesh.RegularGrid2D, mesh.RegularGridBuilder2D),
        (mesh.TriangulatedSurface3D, mesh.TriangulatedSurfaceBuilder3D),
        (mesh.PolygonalSurface3D, mesh.PolygonalSurfaceBuilder3D),
        (mesh.EdgedCurve1D, mesh.EdgedCurveBuilder1D),
        (mesh.EdgedCurve2D, mesh.EdgedCurveBuilder2D),
        (mesh.EdgedCurve3D, mesh.EdgedCurveBuilder3D),
        (mesh.PointSet1D, mesh.PointSetBuilder1D),
        (mesh.PointSet2D, mesh.PointSetBuilder2D),
        (mesh.PointSet3D, mesh.PointSetBuilder3D),
        (mesh.Graph, mesh.GraphBuilder),
        (mesh.VertexSet, mesh.VertexSetBuilder),
    ]:
        vertex_set_builder = mesh.VertexSetBuilder.create(mesh_type.create())
        check_type(vertex_set_builder, expected, "VertexSetBuilder.create({})".format(mesh_type.__name__))
        if vertex_set_builder.create_vertices(3) != 0:
            raise ValueError("[Test] VertexSetBuilder.create({}).create_vertices".format(mesh_type.__name__))

    point_set = mesh.PointSet3D.create()
    point_set_builder = mesh.VertexSetBuilder.create(point_set)
    point_set_builder.create_point(opengeode.Point3D([1, 2, 3]))
    check_index_error(
        lambda: point_set_builder.set_point(1, opengeode.Point3D([0, 0, 0])),
        "VertexSetBuilder.create(PointSet3D).set_point of vertex 1 of 1",
    )
    del tetrahedral_builder, grid3d_builder, grid2d_builder, point_set_builder
    gc.collect()


if __name__ == "__main__":
    test_block_meshes()
    test_surface_meshes()
    test_created_meshes()
    test_created_surface_meshes()
    test_cloned_regular_grids()
    test_converted_surface_meshes()
    test_converted_brep()
    test_converted_section()
    test_identity_and_lifetime()
    test_block_mesh_builders()
    test_surface_mesh_builders()
    test_created_mesh_builders()
