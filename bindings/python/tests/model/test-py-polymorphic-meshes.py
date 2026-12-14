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
