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

#include <geode/mesh/core/polygonal_surface.hpp>
#include <geode/mesh/core/surface_edges.hpp>
#include <geode/mesh/core/surface_mesh.hpp>
#include <geode/mesh/core/triangulated_surface.hpp>

#define PYTHON_SURFACE_MESH( dimension )                                       \
    const auto name##dimension =                                               \
        "SurfaceMesh" + std::to_string( dimension ) + "D";                     \
    pybind11::class_< SurfaceMesh##dimension##D, VertexSet,                    \
        CoordinateReferenceSystemManagers##dimension##D,                       \
        pybind11::smart_holder >(                                              \
        module, name##dimension.c_str(), DOC( geode, SurfaceMesh ) )           \
        .def(                                                                  \
            "__repr__",                                                        \
            []( const SurfaceMesh##dimension##D& object ) {                    \
                return identifier_repr( object, object.type_name().get(),      \
                    { { "nb_vertices", python_repr( object.nb_vertices() ) },  \
                        { "nb_polygons",                                       \
                            python_repr( object.nb_polygons() ) } } );         \
            },                                                                 \
            "Return an unambiguous description of the mesh: its type, its "    \
            "id, its name if it has one and its numbers of vertices and "      \
            "polygons" )                                                       \
        .def( "are_edges_enabled",                                             \
            &SurfaceMesh##dimension##D::are_edges_enabled,                     \
            DOC( geode, SurfaceMesh, are_edges_enabled ) )                     \
        .def( "enable_edges", &SurfaceMesh##dimension##D::enable_edges,        \
            DOC( geode, SurfaceMesh, enable_edges ) )                          \
        .def( "disable_edges", &SurfaceMesh##dimension##D::disable_edges,      \
            DOC( geode, SurfaceMesh, disable_edges ) )                         \
        .def( "edges",                                                         \
            static_cast< const SurfaceEdges##dimension##D& (                   \
                SurfaceMesh##dimension##D::*) () const >(                      \
                &SurfaceMesh##dimension##D::edges ),                           \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( geode, SurfaceMesh, edges ) )                                 \
        .def( "nb_polygons", &SurfaceMesh##dimension##D::nb_polygons,          \
            DOC( geode, SurfaceMesh, nb_polygons ) )                           \
        .def( "nb_polygon_vertices",                                           \
            geode::checked( "nb_polygon_vertices",                             \
                &SurfaceMesh##dimension##D::nb_polygon_vertices,               \
                geode::PolygonCheck{} ),                                       \
            DOC( geode, SurfaceMesh, nb_polygon_vertices ),                    \
            pybind11::arg( "polygon_id" ) )                                    \
        .def( "nb_polygon_edges",                                              \
            geode::checked( "nb_polygon_edges",                                \
                &SurfaceMesh##dimension##D::nb_polygon_edges,                  \
                geode::PolygonCheck{} ),                                       \
            DOC( geode, SurfaceMesh, nb_polygon_edges ),                       \
            pybind11::arg( "polygon_id" ) )                                    \
        .def( "polygon_vertex",                                                \
            geode::checked( "polygon_vertex",                                  \
                &SurfaceMesh##dimension##D::polygon_vertex,                    \
                geode::PolygonVertexCheck{} ),                                 \
            DOC( geode, SurfaceMesh, polygon_vertex ),                         \
            pybind11::arg( "polygon_vertex" ) )                                \
        .def( "polygon_vertices",                                              \
            geode::checked( "polygon_vertices",                                \
                &SurfaceMesh##dimension##D::polygon_vertices,                  \
                geode::PolygonCheck{} ),                                       \
            DOC( geode, SurfaceMesh, polygon_vertices ),                       \
            pybind11::arg( "polygon_id" ) )                                    \
        .def( "polygon_edge_vertex",                                           \
            geode::checked( "polygon_edge_vertex",                             \
                &SurfaceMesh##dimension##D::polygon_edge_vertex,               \
                geode::PolygonEdgeCheck{} ),                                   \
            DOC( geode, SurfaceMesh, polygon_edge_vertex ),                    \
            pybind11::arg( "polygon_edge" ), pybind11::arg( "vertex_id" ) )    \
        .def( "next_polygon_vertex",                                           \
            geode::checked( "next_polygon_vertex",                             \
                &SurfaceMesh##dimension##D::next_polygon_vertex,               \
                geode::PolygonVertexCheck{} ),                                 \
            DOC( geode, SurfaceMesh, next_polygon_vertex ),                    \
            pybind11::arg( "polygon_vertex" ) )                                \
        .def( "previous_polygon_vertex",                                       \
            geode::checked( "previous_polygon_vertex",                         \
                &SurfaceMesh##dimension##D::previous_polygon_vertex,           \
                geode::PolygonVertexCheck{} ),                                 \
            DOC( geode, SurfaceMesh, previous_polygon_vertex ),                \
            pybind11::arg( "polygon_vertex" ) )                                \
        .def( "next_polygon_edge",                                             \
            geode::checked( "next_polygon_edge",                               \
                &SurfaceMesh##dimension##D::next_polygon_edge,                 \
                geode::PolygonEdgeCheck{} ),                                   \
            DOC( geode, SurfaceMesh, next_polygon_edge ),                      \
            pybind11::arg( "polygon_edge" ) )                                  \
        .def( "polygon_adjacent",                                              \
            geode::checked( "polygon_adjacent",                                \
                &SurfaceMesh##dimension##D::polygon_adjacent,                  \
                geode::PolygonEdgeCheck{} ),                                   \
            DOC( geode, SurfaceMesh, polygon_adjacent ),                       \
            pybind11::arg( "polygon_edge" ) )                                  \
        .def( "polygon_adjacent_edge",                                         \
            geode::checked( "polygon_adjacent_edge",                           \
                &SurfaceMesh##dimension##D::polygon_adjacent_edge,             \
                geode::PolygonEdgeCheck{} ),                                   \
            DOC( geode, SurfaceMesh, polygon_adjacent_edge ),                  \
            pybind11::arg( "polygon_edge" ) )                                  \
        .def( "is_edge_on_border",                                             \
            geode::checked( "is_edge_on_border",                               \
                &SurfaceMesh##dimension##D::is_edge_on_border,                 \
                geode::PolygonEdgeCheck{} ),                                   \
            DOC( geode, SurfaceMesh, is_edge_on_border ),                      \
            pybind11::arg( "polygon_edge" ) )                                  \
        .def( "polygon_edges_on_border",                                       \
            geode::checked( "polygon_edges_on_border",                         \
                &SurfaceMesh##dimension##D::polygon_edges_on_border,           \
                geode::PolygonCheck{} ),                                       \
            DOC( geode, SurfaceMesh, polygon_edges_on_border ),                \
            pybind11::arg( "polygon_id" ) )                                    \
        .def( "next_on_border",                                                \
            geode::checked( "next_on_border",                                  \
                &SurfaceMesh##dimension##D::next_on_border,                    \
                geode::PolygonEdgeCheck{} ),                                   \
            DOC( geode, SurfaceMesh, next_on_border ),                         \
            pybind11::arg( "polygon_edge" ) )                                  \
        .def( "previous_on_border",                                            \
            geode::checked( "previous_on_border",                              \
                &SurfaceMesh##dimension##D::previous_on_border,                \
                geode::PolygonEdgeCheck{} ),                                   \
            DOC( geode, SurfaceMesh, previous_on_border ),                     \
            pybind11::arg( "polygon_edge" ) )                                  \
        .def( "polygon_edge_length",                                           \
            geode::checked( "polygon_edge_length",                             \
                static_cast< double ( SurfaceMesh##dimension##D::* )(          \
                    const PolygonEdge& ) const >(                              \
                    &SurfaceMesh##dimension##D::edge_length ),                 \
                geode::PolygonEdgeCheck{} ),                                   \
            DOC( geode, SurfaceMesh, edge_length__polygon_edge ),              \
            pybind11::arg( "polygon_edge" ) )                                  \
        .def( "edge_length",                                                   \
            geode::checked( "edge_length",                                     \
                static_cast< double ( SurfaceMesh##dimension##D::* )(          \
                    const std::array< index_t, 2 >& ) const >(                 \
                    &SurfaceMesh##dimension##D::edge_length ),                 \
                geode::VertexCheck{} ),                                        \
            DOC( geode, SurfaceMesh, edge_length__polygon_edge_vertices ),     \
            pybind11::arg( "edge_vertices" ) )                                 \
        .def( "polygon_edge_barycenter",                                       \
            geode::checked( "polygon_edge_barycenter",                         \
                static_cast< Point< dimension > (                              \
                    SurfaceMesh##dimension##D::* )( const PolygonEdge& )       \
                        const >(                                               \
                    &SurfaceMesh##dimension##D::edge_barycenter ),             \
                geode::PolygonEdgeCheck{} ),                                   \
            DOC( geode, SurfaceMesh, edge_barycenter__polygon_edge ),          \
            pybind11::arg( "polygon_edge" ) )                                  \
        .def( "edge_barycenter",                                               \
            geode::checked( "edge_barycenter",                                 \
                static_cast< Point< dimension > (                              \
                    SurfaceMesh##dimension##D::* )(                            \
                    const std::array< index_t, 2 >& ) const >(                 \
                    &SurfaceMesh##dimension##D::edge_barycenter ),             \
                geode::VertexCheck{} ),                                        \
            DOC( geode, SurfaceMesh, edge_barycenter__polygon_edge_vertices ), \
            pybind11::arg( "edge_vertices" ) )                                 \
        .def( "polygon_barycenter",                                            \
            geode::checked( "polygon_barycenter",                              \
                &SurfaceMesh##dimension##D::polygon_barycenter,                \
                geode::PolygonCheck{} ),                                       \
            DOC( geode, SurfaceMesh, polygon_barycenter ),                     \
            pybind11::arg( "polygon_id" ) )                                    \
        .def( "polygon_area",                                                  \
            geode::checked( "polygon_area",                                    \
                &SurfaceMesh##dimension##D::polygon_area,                      \
                geode::PolygonCheck{} ),                                       \
            DOC( geode, SurfaceMesh, polygon_area ),                           \
            pybind11::arg( "polygon_id" ) )                                    \
        .def( "vertices_around_vertex",                                        \
            geode::checked( "vertices_around_vertex",                          \
                &SurfaceMesh##dimension##D::vertices_around_vertex,            \
                geode::VertexCheck{} ),                                        \
            DOC( geode, SurfaceMesh, vertices_around_vertex ),                 \
            pybind11::arg( "vertex_id" ) )                                     \
        .def( "polygon_around_vertex",                                         \
            geode::checked( "polygon_around_vertex",                           \
                &SurfaceMesh##dimension##D::polygon_around_vertex,             \
                geode::VertexCheck{} ),                                        \
            DOC( geode, SurfaceMesh, polygon_around_vertex ),                  \
            pybind11::arg( "vertex_id" ) )                                     \
        .def( "polygons_around_vertex",                                        \
            geode::checked( "polygons_around_vertex",                          \
                static_cast< const PolygonsAroundVertex& (                     \
                    SurfaceMesh##dimension##D::*) ( index_t ) const >(         \
                    &SurfaceMesh##dimension##D::polygons_around_vertex ),      \
                geode::VertexCheck{} ),                                        \
            DOC( geode, SurfaceMesh, polygons_around_vertex__vertex_id ),      \
            pybind11::arg( "vertex_id" ) )                                     \
        .def( "polygons_around_polygon_vertex",                                \
            geode::checked( "polygons_around_polygon_vertex",                  \
                static_cast< const PolygonsAroundVertex& (                     \
                    SurfaceMesh##dimension##D::*) ( const PolygonVertex& )     \
                        const >(                                               \
                    &SurfaceMesh##dimension##D::polygons_around_vertex ),      \
                geode::PolygonVertexCheck{} ),                                 \
            DOC( geode, SurfaceMesh, polygons_around_vertex__vertex ),         \
            pybind11::arg( "polygon_vertex" ) )                                \
        .def( "polygon_edge_from_vertices",                                    \
            geode::checked( "polygon_edge_from_vertices",                      \
                &SurfaceMesh##dimension##D::polygon_edge_from_vertices,        \
                geode::VertexCheck{}, geode::VertexCheck{} ),                  \
            DOC( geode, SurfaceMesh, polygon_edge_from_vertices ),             \
            pybind11::arg( "from_vertex_id" ),                                 \
            pybind11::arg( "to_vertex_id" ) )                                  \
        .def( "polygon_edge_from_edge_vertices",                               \
            geode::checked( "polygon_edge_from_edge_vertices",                 \
                &SurfaceMesh##dimension##D::polygon_edge_from_edge_vertices,   \
                geode::VertexCheck{} ),                                        \
            DOC( geode, SurfaceMesh, polygon_edge_from_edge_vertices ),        \
            pybind11::arg( "edge_vertices" ) )                                 \
        .def( "polygons_from_edge_vertices",                                   \
            geode::checked( "polygons_from_edge_vertices",                     \
                &SurfaceMesh##dimension##D::polygons_from_edge_vertices,       \
                geode::VertexCheck{} ),                                        \
            DOC( geode, SurfaceMesh, polygons_from_edge_vertices ),            \
            pybind11::arg( "edge_vertices" ) )                                 \
        .def( "polygon_attribute_manager",                                     \
            &SurfaceMesh##dimension##D::polygon_attribute_manager,             \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( geode, SurfaceMesh, polygon_attribute_manager ) )             \
        .def( "is_vertex_on_border",                                           \
            geode::checked( "is_vertex_on_border",                             \
                &SurfaceMesh##dimension##D::is_vertex_on_border,               \
                geode::VertexCheck{} ),                                        \
            DOC( geode, SurfaceMesh, is_vertex_on_border ),                    \
            pybind11::arg( "vertex_id" ) )                                     \
        .def( "texture_manager",                                               \
            geode::texture_manager_with_elements(                              \
                &SurfaceMesh##dimension##D::texture_manager, "nb_polygons" ),  \
            pybind11::keep_alive< 0, 1 >(),                                    \
            DOC( geode, SurfaceMesh,                                           \
                texture_manager ) ", which keeps the mesh alive" )             \
        .def( "bounding_box", &SurfaceMesh##dimension##D::bounding_box,        \
            DOC( geode, SurfaceMesh, bounding_box ) )                          \
        .def_static( "create",                                                 \
            static_cast<                                                       \
                std::unique_ptr< SurfaceMesh##dimension##D > ( * )() >(        \
                &SurfaceMesh##dimension##D::create ),                          \
            DOC( geode, SurfaceMesh, create__ ) )                              \
        .def( "point",                                                         \
            geode::checked_as< SurfaceMesh##dimension##D >( "point",           \
                &CoordinateReferenceSystemManagers< dimension >::point,        \
                geode::VertexCheck{} ),                                        \
            DOC( geode, CoordinateReferenceSystemManagers, point ),            \
            pybind11::arg( "vertex_id" ) )                                     \
        .def( "clone", &SurfaceMesh##dimension##D::clone,                      \
            DOC( geode, SurfaceMesh, clone ) )                                 \
        .def(                                                                  \
            "is_triangulated_type",                                            \
            []( const SurfaceMesh< dimension >& surface ) {                    \
                return surface.type_name()                                     \
                       == TriangulatedSurface<                                 \
                           dimension >::type_name_static();                    \
            },                                                                 \
            "Return True if the surface mesh is a triangulated surface" )      \
        .def(                                                                  \
            "is_polygonal_type",                                               \
            []( const SurfaceMesh< dimension >& surface ) {                    \
                return surface.type_name()                                     \
                       == PolygonalSurface< dimension >::type_name_static();   \
            },                                                                 \
            "Return True if the surface mesh is a polygonal surface" )

namespace geode
{
    void define_surface_mesh( pybind11::module& module )
    {
        PYTHON_SURFACE_MESH( 2 );
        PYTHON_SURFACE_MESH( 3 )
            .def( "polygon_normal",
                geode::checked( "polygon_normal",
                    &SurfaceMesh3D::polygon_normal< 3 >,
                    geode::PolygonCheck{} ),
                DOC( geode, SurfaceMesh, polygon_normal ),
                pybind11::arg( "polygon_id" ) )
            .def( "polygon_vertex_normal",
                geode::checked( "polygon_vertex_normal",
                    &SurfaceMesh3D::polygon_vertex_normal< 3 >,
                    geode::VertexCheck{} ),
                DOC( geode, SurfaceMesh, polygon_vertex_normal ),
                pybind11::arg( "vertex_id" ) );
    }
} // namespace geode
