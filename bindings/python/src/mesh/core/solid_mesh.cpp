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

#include <geode/basic/attribute_manager.hpp>

#include <geode/geometry/bounding_box.hpp>
#include <geode/geometry/vector.hpp>

#include <geode/mesh/core/hybrid_solid.hpp>
#include <geode/mesh/core/polyhedral_solid.hpp>
#include <geode/mesh/core/solid_edges.hpp>
#include <geode/mesh/core/solid_facets.hpp>
#include <geode/mesh/core/solid_mesh.hpp>
#include <geode/mesh/core/tetrahedral_solid.hpp>

#define PYTHON_SOLID_MESH( dimension )                                         \
    const auto name##dimension =                                               \
        "SolidMesh" + std::to_string( dimension ) + "D";                       \
    pybind11::class_< SolidMesh##dimension##D, VertexSet,                      \
        CoordinateReferenceSystemManagers##dimension##D,                       \
        pybind11::smart_holder >(                                              \
        module, name##dimension.c_str(), DOC( geode, SolidMesh ) )             \
        .def(                                                                  \
            "__repr__",                                                        \
            []( const SolidMesh##dimension##D& object ) {                      \
                return identifier_repr( object, object.type_name().get(),      \
                    { { "nb_vertices", python_repr( object.nb_vertices() ) },  \
                        { "nb_polyhedra",                                      \
                            python_repr( object.nb_polyhedra() ) } } );        \
            },                                                                 \
            "Return an unambiguous description of the mesh: its type, its "    \
            "id, its name if it has one and its numbers of vertices and "      \
            "polyhedra" )                                                      \
        .def_static( "create",                                                 \
            static_cast< std::unique_ptr< SolidMesh##dimension##D > ( * )() >( \
                &SolidMesh##dimension##D::create ),                            \
            DOC( geode, SolidMesh, create__ ) )                                \
        .def( "point",                                                         \
            geode::checked_as< SolidMesh##dimension##D >( "point",             \
                &CoordinateReferenceSystemManagers< dimension >::point,        \
                geode::VertexCheck{} ),                                        \
            DOC( geode, CoordinateReferenceSystemManagers, point ),            \
            pybind11::arg( "vertex_id" ) )                                     \
        .def( "clone", &SolidMesh##dimension##D::clone,                        \
            DOC( geode, SolidMesh, clone ) )                                   \
        .def( "nb_polyhedra", &SolidMesh##dimension##D::nb_polyhedra,          \
            DOC( geode, SolidMesh, nb_polyhedra ) )                            \
        .def( "are_edges_enabled",                                             \
            &SolidMesh##dimension##D::are_edges_enabled,                       \
            DOC( geode, SolidMesh, are_edges_enabled ) )                       \
        .def( "enable_edges", &SolidMesh##dimension##D::enable_edges,          \
            DOC( geode, SolidMesh, enable_edges ) )                            \
        .def( "disable_edges", &SolidMesh##dimension##D::disable_edges,        \
            DOC( geode, SolidMesh, disable_edges ) )                           \
        .def( "edges",                                                         \
            static_cast< const SolidEdges##dimension##D& (                     \
                SolidMesh##dimension##D::*) () const >(                        \
                &SolidMesh##dimension##D::edges ),                             \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( geode, SolidMesh, edges ) )                                   \
        .def( "are_facets_enabled",                                            \
            &SolidMesh##dimension##D::are_facets_enabled,                      \
            DOC( geode, SolidMesh, are_facets_enabled ) )                      \
        .def( "enable_facets", &SolidMesh##dimension##D::enable_facets,        \
            DOC( geode, SolidMesh, enable_facets ) )                           \
        .def( "disable_facets", &SolidMesh##dimension##D::disable_facets,      \
            DOC( geode, SolidMesh, disable_facets ) )                          \
        .def( "facets",                                                        \
            static_cast< const SolidFacets##dimension##D& (                    \
                SolidMesh##dimension##D::*) () const >(                        \
                &SolidMesh##dimension##D::facets ),                            \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( geode, SolidMesh, facets ) )                                  \
        .def( "nb_polyhedron_vertices",                                        \
            geode::checked( "nb_polyhedron_vertices",                          \
                &SolidMesh##dimension##D::nb_polyhedron_vertices,              \
                geode::PolyhedronCheck{} ),                                    \
            DOC( geode, SolidMesh, nb_polyhedron_vertices ),                   \
            pybind11::arg( "polyhedron_id" ) )                                 \
        .def( "nb_polyhedron_facets",                                          \
            geode::checked( "nb_polyhedron_facets",                            \
                &SolidMesh##dimension##D::nb_polyhedron_facets,                \
                geode::PolyhedronCheck{} ),                                    \
            DOC( geode, SolidMesh, nb_polyhedron_facets ),                     \
            pybind11::arg( "polyhedron_id" ) )                                 \
        .def( "nb_polyhedron_facet_vertices",                                  \
            geode::checked( "nb_polyhedron_facet_vertices",                    \
                &SolidMesh##dimension##D::nb_polyhedron_facet_vertices,        \
                geode::PolyhedronFacetCheck{} ),                               \
            DOC( geode, SolidMesh, nb_polyhedron_facet_vertices ),             \
            pybind11::arg( "polyhedron_facet" ) )                              \
        .def( "polyhedron_vertex",                                             \
            geode::checked( "polyhedron_vertex",                               \
                &SolidMesh##dimension##D::polyhedron_vertex,                   \
                geode::PolyhedronVertexCheck{} ),                              \
            DOC( geode, SolidMesh, polyhedron_vertex ),                        \
            pybind11::arg( "polyhedron_vertex" ) )                             \
        .def( "polyhedron_vertices",                                           \
            geode::checked( "polyhedron_vertices",                             \
                &SolidMesh##dimension##D::polyhedron_vertices,                 \
                geode::PolyhedronCheck{} ),                                    \
            DOC( geode, SolidMesh, polyhedron_vertices ),                      \
            pybind11::arg( "polyhedron_id" ) )                                 \
        .def( "polyhedron_facet_vertex",                                       \
            geode::checked( "polyhedron_facet_vertex",                         \
                &SolidMesh##dimension##D::polyhedron_facet_vertex,             \
                geode::PolyhedronFacetVertexCheck{} ),                         \
            DOC( geode, SolidMesh, polyhedron_facet_vertex ),                  \
            pybind11::arg( "polyhedron_facet_vertex" ) )                       \
        .def( "polyhedron_facet_vertices",                                     \
            geode::checked( "polyhedron_facet_vertices",                       \
                &SolidMesh##dimension##D::polyhedron_facet_vertices,           \
                geode::PolyhedronFacetCheck{} ),                               \
            DOC( geode, SolidMesh, polyhedron_facet_vertices ),                \
            pybind11::arg( "polyhedron_facet" ) )                              \
        .def( "polyhedron_adjacent",                                           \
            geode::checked( "polyhedron_adjacent",                             \
                &SolidMesh##dimension##D::polyhedron_adjacent,                 \
                geode::PolyhedronFacetCheck{} ),                               \
            DOC( geode, SolidMesh, polyhedron_adjacent ),                      \
            pybind11::arg( "polyhedron_facet" ) )                              \
        .def( "polyhedron_adjacent_facet",                                     \
            geode::checked( "polyhedron_adjacent_facet",                       \
                &SolidMesh##dimension##D::polyhedron_adjacent_facet,           \
                geode::PolyhedronFacetCheck{} ),                               \
            DOC( geode, SolidMesh, polyhedron_adjacent_facet ),                \
            pybind11::arg( "polyhedron_facet" ) )                              \
        .def( "is_polyhedron_facet_on_border",                                 \
            geode::checked( "is_polyhedron_facet_on_border",                   \
                &SolidMesh##dimension##D::is_polyhedron_facet_on_border,       \
                geode::PolyhedronFacetCheck{} ),                               \
            DOC( geode, SolidMesh, is_polyhedron_facet_on_border ),            \
            pybind11::arg( "polyhedron_facet" ) )                              \
        .def( "polyhedron_facets_on_border",                                   \
            geode::checked( "polyhedron_facets_on_border",                     \
                &SolidMesh##dimension##D::polyhedron_facets_on_border,         \
                geode::PolyhedronCheck{} ),                                    \
            DOC( geode, SolidMesh, polyhedron_facets_on_border ),              \
            pybind11::arg( "polyhedron_id" ) )                                 \
        .def( "edge_length",                                                   \
            geode::checked( "edge_length",                                     \
                &SolidMesh##dimension##D::edge_length, geode::VertexCheck{} ), \
            DOC( geode, SolidMesh, edge_length ),                              \
            pybind11::arg( "edge_vertices" ) )                                 \
        .def( "polyhedron_barycenter",                                         \
            geode::checked( "polyhedron_barycenter",                           \
                &SolidMesh##dimension##D::polyhedron_barycenter,               \
                geode::PolyhedronCheck{} ),                                    \
            DOC( geode, SolidMesh, polyhedron_barycenter ),                    \
            pybind11::arg( "polyhedron_id" ) )                                 \
        .def( "facet_barycenter",                                              \
            geode::checked( "facet_barycenter",                                \
                &SolidMesh##dimension##D::facet_barycenter,                    \
                geode::VertexCheck{} ),                                        \
            DOC( geode, SolidMesh, facet_barycenter ),                         \
            pybind11::arg( "facet_vertices" ) )                                \
        .def( "edge_barycenter",                                               \
            geode::checked( "edge_barycenter",                                 \
                &SolidMesh##dimension##D::edge_barycenter,                     \
                geode::VertexCheck{} ),                                        \
            DOC( geode, SolidMesh, edge_barycenter ),                          \
            pybind11::arg( "edge_vertices" ) )                                 \
        .def( "polyhedron_volume",                                             \
            geode::checked( "polyhedron_volume",                               \
                &SolidMesh##dimension##D::polyhedron_volume,                   \
                geode::PolyhedronCheck{} ),                                    \
            DOC( geode, SolidMesh, polyhedron_volume ),                        \
            pybind11::arg( "polyhedron_id" ) )                                 \
        .def( "polyhedron_facet_normal",                                       \
            geode::checked( "polyhedron_facet_normal",                         \
                &SolidMesh##dimension##D::polyhedron_facet_normal,             \
                geode::PolyhedronFacetCheck{} ),                               \
            DOC( geode, SolidMesh, polyhedron_facet_normal ),                  \
            pybind11::arg( "polyhedron_facet" ) )                              \
        .def( "vertices_around_vertex",                                        \
            geode::checked( "vertices_around_vertex",                          \
                &SolidMesh##dimension##D::vertices_around_vertex,              \
                geode::VertexCheck{} ),                                        \
            DOC( geode, SolidMesh, vertices_around_vertex ),                   \
            pybind11::arg( "vertex_id" ) )                                     \
        .def( "polyhedron_around_vertex",                                      \
            geode::checked( "polyhedron_around_vertex",                        \
                &SolidMesh##dimension##D::polyhedron_around_vertex,            \
                geode::VertexCheck{} ),                                        \
            DOC( geode, SolidMesh, polyhedron_around_vertex ),                 \
            pybind11::arg( "vertex_id" ) )                                     \
        .def( "polyhedra_around_vertex",                                       \
            geode::checked( "polyhedra_around_vertex",                         \
                static_cast< const PolyhedraAroundVertex& (                    \
                    SolidMesh##dimension##D::*) ( index_t ) const >(           \
                    &SolidMesh##dimension##D::polyhedra_around_vertex ),       \
                geode::VertexCheck{} ),                                        \
            DOC( geode, SolidMesh, polyhedra_around_vertex__vertex_id ),       \
            pybind11::arg( "vertex_id" ) )                                     \
        .def( "polyhedra_around_polyhedron_vertex",                            \
            geode::checked( "polyhedra_around_polyhedron_vertex",              \
                static_cast< const PolyhedraAroundVertex& (                    \
                    SolidMesh##dimension##D::*) ( const PolyhedronVertex& )    \
                        const >(                                               \
                    &SolidMesh##dimension##D::polyhedra_around_vertex ),       \
                geode::PolyhedronVertexCheck{} ),                              \
            DOC( geode, SolidMesh,                                             \
                polyhedra_around_vertex__polyhedron_vertex ),                  \
            pybind11::arg( "polyhedron_vertex" ) )                             \
        .def( "polyhedra_around_edge",                                         \
            geode::checked( "polyhedra_around_edge",                           \
                static_cast< PolyhedraAroundEdge (                             \
                    SolidMesh##dimension##D::* )(                              \
                    const std::array< index_t, 2 >& ) const >(                 \
                    &SolidMesh##dimension##D::polyhedra_around_edge ),         \
                geode::VertexCheck{} ),                                        \
            DOC( geode, SolidMesh, polyhedra_around_edge__vertices ),          \
            pybind11::arg( "vertices" ) )                                      \
        .def( "polyhedra_around_edge_with_hint",                               \
            geode::checked( "polyhedra_around_edge_with_hint",                 \
                static_cast< PolyhedraAroundEdge (                             \
                    SolidMesh##dimension##D::* )(                              \
                    const std::array< index_t, 2 >&, index_t ) const >(        \
                    &SolidMesh##dimension##D::polyhedra_around_edge ),         \
                geode::VertexCheck{}, geode::PolyhedronCheck{} ),              \
            DOC( geode, SolidMesh,                                             \
                polyhedra_around_edge__vertices_first_polyhedron ),            \
            pybind11::arg( "vertices" ), pybind11::arg( "first_polyhedron" ) ) \
        .def( "polyhedra_from_facet_vertices",                                 \
            geode::checked( "polyhedra_from_facet_vertices",                   \
                &SolidMesh##dimension##D::polyhedra_from_facet_vertices,       \
                geode::VertexCheck{} ),                                        \
            DOC( geode, SolidMesh, polyhedra_from_facet_vertices ),            \
            pybind11::arg( "facet_vertices" ) )                                \
        .def( "polyhedron_attribute_manager",                                  \
            &SolidMesh##dimension##D::polyhedron_attribute_manager,            \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( geode, SolidMesh, polyhedron_attribute_manager ) )            \
        .def( "bounding_box", &SolidMesh##dimension##D::bounding_box,          \
            DOC( geode, SolidMesh, bounding_box ) )                            \
        .def( "texture_manager",                                               \
            geode::texture_manager_with_elements(                              \
                &SolidMesh##dimension##D::texture_manager, "nb_polyhedra" ),   \
            pybind11::keep_alive< 0, 1 >(),                                    \
            DOC( geode, SolidMesh,                                             \
                texture_manager ) ", which keeps the mesh alive" )             \
        .def( "edge_vertices_in_polyhedron",                                   \
            geode::checked( "edge_vertices_in_polyhedron",                     \
                &SolidMesh##dimension##D::edge_vertices_in_polyhedron,         \
                geode::PolyhedronCheck{}, geode::VertexCheck{} ),              \
            DOC( geode, SolidMesh, edge_vertices_in_polyhedron ),              \
            pybind11::arg( "polyhedron_id" ),                                  \
            pybind11::arg( "edge_vertices" ) )                                 \
        .def( "is_vertex_on_border",                                           \
            geode::checked( "is_vertex_on_border",                             \
                &SolidMesh##dimension##D::is_vertex_on_border,                 \
                geode::VertexCheck{} ),                                        \
            DOC( geode, SolidMesh, is_vertex_on_border ),                      \
            pybind11::arg( "vertex_id" ) )                                     \
        .def(                                                                  \
            "is_tetrahedral_type",                                             \
            []( const SolidMesh< dimension >& solid ) {                        \
                return solid.type_name()                                       \
                       == TetrahedralSolid< dimension >::type_name_static();   \
            },                                                                 \
            "Return True if the solid mesh is a tetrahedral solid" )           \
        .def(                                                                  \
            "is_polyhedral_type",                                              \
            []( const SolidMesh< dimension >& solid ) {                        \
                return solid.type_name()                                       \
                       == PolyhedralSolid< dimension >::type_name_static();    \
            },                                                                 \
            "Return True if the solid mesh is a polyhedral solid" )            \
        .def(                                                                  \
            "is_hybrid_type",                                                  \
            []( const SolidMesh< dimension >& solid ) {                        \
                return solid.type_name()                                       \
                       == HybridSolid< dimension >::type_name_static();        \
            },                                                                 \
            "Return True if the solid mesh is a hybrid solid" )

namespace geode
{
    void define_solid_mesh( pybind11::module& module )
    {
        PYTHON_SOLID_MESH( 3 );
    }
} // namespace geode
