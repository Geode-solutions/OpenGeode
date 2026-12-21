/*
 * Copyright (c) 2019 - 2026 Geode-solutions
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 */

#include "../../common.hpp"
#include "../../doc.hpp"
#include "../../docstrings.hpp"
#include "../index_check.hpp"

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/solid_edges_builder.hpp>
#include <geode/mesh/builder/solid_facets_builder.hpp>
#include <geode/mesh/builder/solid_mesh_builder.hpp>

#define PYTHON_SOLID_MESH_BUILDER( dimension )                                 \
    const auto name##dimension =                                               \
        "SolidMeshBuilder" + std::to_string( dimension ) + "D";                \
    pybind11::class_< SolidMeshBuilder##dimension##D, VertexSetBuilder,        \
        CoordinateReferenceSystemManagersBuilder##dimension##D >(              \
        module, name##dimension.c_str(), DOC( geode, SolidMeshBuilder ) )      \
        .def_static( "create",                                                 \
            geode::builder_creator( &SolidMeshBuilder##dimension##D::create ), \
            pybind11::arg( "mesh" ), pybind11::keep_alive< 0, 1 >(),           \
            DOC( geode, SolidMeshBuilder,                                      \
                create ) "\n\nThe builder keeps the mesh alive" )              \
        .def( "create_point", &SolidMeshBuilder##dimension##D::create_point,   \
            DOC( geode, SolidMeshBuilder, create_point ),                      \
            pybind11::arg( "point" ) )                                         \
        .def( "set_point",                                                     \
            geode::checked_builder< SolidMeshBuilder##dimension##D,            \
                VertexSet >( "set_point",                                      \
                &CoordinateReferenceSystemManagersBuilder<                     \
                    dimension >::set_point,                                    \
                geode::VertexCheck{} ),                                        \
            DOC( geode, CoordinateReferenceSystemManagersBuilder, set_point ), \
            pybind11::arg( "vertex" ), pybind11::arg( "point" ) )              \
        .def( "create_polyhedron",                                             \
            &SolidMeshBuilder##dimension##D::create_polyhedron,                \
            DOC( geode, SolidMeshBuilder, create_polyhedron ),                 \
            pybind11::arg( "vertices" ), pybind11::arg( "facets" ) )           \
        .def( "set_polyhedron_vertex",                                         \
            geode::checked_builder< SolidMeshBuilder##dimension##D,            \
                SolidMesh< dimension > >( "set_polyhedron_vertex",             \
                &SolidMeshBuilder##dimension##D::set_polyhedron_vertex,        \
                geode::PolyhedronVertexCheck{}, geode::VertexCheck{} ),        \
            DOC( geode, SolidMeshBuilder, set_polyhedron_vertex ),             \
            pybind11::arg( "polyhedron_vertex" ),                              \
            pybind11::arg( "vertex_id" ) )                                     \
        .def( "set_polyhedron_adjacent",                                       \
            geode::checked_builder< SolidMeshBuilder##dimension##D,            \
                SolidMesh< dimension > >( "set_polyhedron_adjacent",           \
                &SolidMeshBuilder##dimension##D::set_polyhedron_adjacent,      \
                geode::PolyhedronFacetCheck{}, geode::PolyhedronCheck{} ),     \
            DOC( geode, SolidMeshBuilder, set_polyhedron_adjacent ),           \
            pybind11::arg( "polyhedron_facet" ),                               \
            pybind11::arg( "adjacent_id" ) )                                   \
        .def( "compute_polyhedron_adjacencies",                                \
            static_cast< void ( SolidMeshBuilder##dimension##D::* )() >(       \
                &SolidMeshBuilder##dimension##D::                              \
                    compute_polyhedron_adjacencies ),                          \
            pybind11::call_guard< pybind11::gil_scoped_release >(),            \
            DOC( geode, SolidMeshBuilder, compute_polyhedron_adjacencies__ ) ) \
        .def( "delete_polyhedra",                                              \
            &SolidMeshBuilder##dimension##D::delete_polyhedra,                 \
            DOC( geode, SolidMeshBuilder, delete_polyhedra ),                  \
            pybind11::arg( "to_delete" ) )                                     \
        .def( "permute_polyhedra",                                             \
            &SolidMeshBuilder##dimension##D::permute_polyhedra,                \
            DOC( geode, SolidMeshBuilder, permute_polyhedra ),                 \
            pybind11::arg( "permutation" ) )                                   \
        .def( "delete_isolated_vertices",                                      \
            &SolidMeshBuilder##dimension##D::delete_isolated_vertices,         \
            DOC( geode, SolidMeshBuilder, delete_isolated_vertices ) )         \
        .def( "edges_builder", &SolidMeshBuilder##dimension##D::edges_builder, \
            pybind11::keep_alive< 0, 1 >(),                                    \
            DOC( geode, SolidMeshBuilder,                                      \
                edges_builder ) ", which keeps this builder alive" )           \
        .def( "facets_builder",                                                \
            &SolidMeshBuilder##dimension##D::facets_builder,                   \
            pybind11::keep_alive< 0, 1 >(),                                    \
            DOC( geode, SolidMeshBuilder,                                      \
                facets_builder ) ", which keeps this builder alive" )          \
        .def( "associate_polyhedron_vertex_to_vertex",                         \
            geode::checked_builder< SolidMeshBuilder##dimension##D,            \
                SolidMesh< dimension > >(                                      \
                "associate_polyhedron_vertex_to_vertex",                       \
                &SolidMeshBuilder##dimension##D::                              \
                    associate_polyhedron_vertex_to_vertex,                     \
                geode::PolyhedronVertexCheck{}, geode::VertexCheck{} ),        \
            DOC( geode, SolidMeshBuilder,                                      \
                associate_polyhedron_vertex_to_vertex ) "\n\nRaise "           \
                                                        "IndexError if the "   \
                                                        "polyhedron vertex "   \
                                                        "or the vertex does "  \
                                                        "not exist",           \
            pybind11::arg( "polyhedron_vertex" ),                              \
            pybind11::arg( "vertex_id" ) )
namespace geode
{
    void define_solid_mesh_builder( pybind11::module& module )
    {
        PYTHON_SOLID_MESH_BUILDER( 3 );
    }
} // namespace geode
