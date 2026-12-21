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
#include "../../mesh/index_check.hpp"

#include <geode/model/helpers/component_mesh_polygons.hpp>

#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/solid_mesh.hpp>
#include <geode/mesh/core/surface_mesh.hpp>

#include <geode/model/mixin/core/block.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/core/brep.hpp>
#include <geode/model/representation/core/section.hpp>

namespace geode
{
    /*!
     * Wrap a function whose last argument is an index in the mesh of its
     * argument at component_position (a model component), checked by check
     */
    template < size_t component_position,
        typename Check,
        typename Return,
        typename... Args >
    auto checked_component_index(
        std::string_view name, Return ( *function )( Args... ), Check check )
    {
        return [name = std::string{ name }, function, check](
                   Args... args ) -> Return {
            const auto arguments = std::tie( args... );
            check( name, std::get< component_position >( arguments ).mesh(),
                std::get< sizeof...( Args ) - 1 >( arguments ) );
            return function( args... );
        };
    }

    void define_component_mesh_polygons( pybind11::module& module )
    {
        auto cls_BlockPolyhedronFacet =
            pybind11::class_< BlockPolyhedronFacet >( module,
                "BlockPolyhedronFacet", DOC( geode, BlockPolyhedronFacet ) )
                .def( pybind11::init<>(),
                    DOC( geode, BlockPolyhedronFacet, BlockPolyhedronFacet__ ) )
                .def( pybind11::init< PolyhedronFacet >(),
                    pybind11::arg( "facet" ),
                    DOC( geode, BlockPolyhedronFacet,
                        BlockPolyhedronFacet__facet_in ) )

            ;
        def_readwrite_named( cls_BlockPolyhedronFacet, "facet",
            &BlockPolyhedronFacet::facet,
            DOC( geode, BlockPolyhedronFacet, facet ) );
        def_readwrite_named( cls_BlockPolyhedronFacet, "vertices",
            &BlockPolyhedronFacet::vertices,
            DOC( geode, BlockPolyhedronFacet, vertices ) );

        auto cls_BlockPolyhedraFacetVertices =
            pybind11::class_< BlockPolyhedraFacetVertices >( module,
                "BlockPolyhedraFacetVertices",
                DOC( geode, BlockPolyhedraFacetVertices ) )
                .def( pybind11::init<>(), "Build an empty result" )
                .def( "nb_facets", &BlockPolyhedraFacetVertices::nb_facets,
                    DOC( geode, BlockPolyhedraFacetVertices, nb_facets ) )

            ;
        def_readwrite_named( cls_BlockPolyhedraFacetVertices,
            "oriented_polyhedron_facet",
            &BlockPolyhedraFacetVertices::oriented_polyhedron_facet,
            DOC( geode, BlockPolyhedraFacetVertices,
                oriented_polyhedron_facet ) );
        def_readwrite_named( cls_BlockPolyhedraFacetVertices,
            "opposite_polyhedron_facet",
            &BlockPolyhedraFacetVertices::opposite_polyhedron_facet,
            DOC( geode, BlockPolyhedraFacetVertices,
                opposite_polyhedron_facet ) );

        auto cls_SurfacePolygonEdge =
            pybind11::class_< SurfacePolygonEdge >( module,
                "SurfacePolygonEdge",
                DOC(
                    geode, SurfacePolygonEdge ) " (fields facet and vertices)" )
                .def(
                    "__repr__",
                    []( const SurfacePolygonEdge& object ) {
                        return python_call_repr( "SurfacePolygonEdge",
                            { "facet=" + python_repr( object.edge ),
                                "vertices="
                                    + python_repr( object.vertices ) } );
                    },
                    "Return an unambiguous description of the edge: its type, "
                    "its polygon edge and the indices of its two vertices" )
                .def( pybind11::init<>(),
                    DOC( geode, SurfacePolygonEdge, SurfacePolygonEdge__ ) )
                .def( pybind11::init< PolygonEdge >(), pybind11::arg( "edge" ),
                    DOC( geode, SurfacePolygonEdge,
                        SurfacePolygonEdge__edge_in ) )

            ;
        def_readwrite_named( cls_SurfacePolygonEdge, "facet",
            &SurfacePolygonEdge::edge, DOC( geode, SurfacePolygonEdge, edge ) );
        def_readwrite_named( cls_SurfacePolygonEdge, "vertices",
            &SurfacePolygonEdge::vertices,
            DOC( geode, SurfacePolygonEdge, vertices ) );

        auto cls_SurfacePolygonsEdgeVertices =
            pybind11::class_< SurfacePolygonsEdgeVertices >( module,
                "SurfacePolygonsEdgeVertices",
                DOC( geode, SurfacePolygonsEdgeVertices ) )
                .def( pybind11::init<>(), "Build an empty result" )
                .def( "nb_edges", &SurfacePolygonsEdgeVertices::nb_edges,
                    DOC( geode, SurfacePolygonsEdgeVertices, nb_edges ) )

            ;
        def_readwrite_named( cls_SurfacePolygonsEdgeVertices, "oriented_edge",
            &SurfacePolygonsEdgeVertices::oriented_edge,
            DOC( geode, SurfacePolygonsEdgeVertices, oriented_edge ) );
        def_readwrite_named( cls_SurfacePolygonsEdgeVertices, "opposite_edge",
            &SurfacePolygonsEdgeVertices::opposite_edge,
            DOC( geode, SurfacePolygonsEdgeVertices, opposite_edge ) );

        module
            .def( "block_polygon_unique_vertices",
                checked_component_index< 1 >( "block_polygon_unique_vertices",
                    static_cast< PolygonVertices ( * )(
                        const BRep&, const Block3D&, const PolyhedronFacet& ) >(
                        &polygon_unique_vertices ),
                    PolyhedronFacetCheck{} ),
                pybind11::arg( "model" ), pybind11::arg( "block" ),
                pybind11::arg( "facet" ),
                DOC( geode,
                    polygon_unique_vertices__model_block_facet ) "; raise "
                                                                 "IndexError "
                                                                 "if facet is "
                                                                 "not a facet "
                                                                 "of the Block "
                                                                 "mesh" )
            .def( "surface_polygon_unique_vertices",
                checked_component_index< 1 >( "surface_polygon_unique_vertices",
                    static_cast< PolygonVertices ( * )(
                        const BRep&, const Surface3D&, index_t ) >(
                        &polygon_unique_vertices ),
                    PolygonCheck{} ),
                pybind11::arg( "model" ), pybind11::arg( "surface" ),
                pybind11::arg( "polygon_id" ),
                DOC( geode,
                    polygon_unique_vertices__model_surface_polygon_id ) "; "
                                                                        "raise "
                                                                        "IndexE"
                                                                        "rror "
                                                                        "if "
                                                                        "polygo"
                                                                        "n_id "
                                                                        "is "
                                                                        "not a "
                                                                        "polygo"
                                                                        "n of "
                                                                        "the "
                                                                        "Surfac"
                                                                        "e "
                                                                        "mesh" )
            .def( "block_mesh_polyhedra_from_surface_polygon",
                checked_component_index< 2 >(
                    "block_mesh_polyhedra_from_surface_polygon",
                    &block_mesh_polyhedra_from_surface_polygon,
                    PolygonCheck{} ),
                pybind11::arg( "model" ), pybind11::arg( "block" ),
                pybind11::arg( "surface" ), pybind11::arg( "polygon_id" ),
                DOC( geode,
                    block_mesh_polyhedra_from_surface_polygon ) "\n\nRaise "
                                                                "IndexError if "
                                                                "polygon_id is "
                                                                "not a polygon "
                                                                "of the "
                                                                "Surface mesh" )
            .def( "block_vertices_from_surface_polygon",
                checked_component_index< 2 >(
                    "block_vertices_from_surface_polygon",
                    &block_vertices_from_surface_polygon, PolygonCheck{} ),
                pybind11::arg( "model" ), pybind11::arg( "block" ),
                pybind11::arg( "surface" ), pybind11::arg( "polygon_id" ),
                DOC( geode,
                    block_vertices_from_surface_polygon ) "\n\nRaise "
                                                          "IndexError if "
                                                          "polygon_id is not a "
                                                          "polygon of the "
                                                          "Surface mesh" )
            .def( "oriented_block_vertices_from_surface_polygon",
                checked_component_index< 2 >(
                    "oriented_block_vertices_from_surface_polygon",
                    &oriented_block_vertices_from_surface_polygon,
                    PolygonCheck{} ),
                pybind11::arg( "model" ), pybind11::arg( "block" ),
                pybind11::arg( "surface" ), pybind11::arg( "polygon_id" ),
                DOC( geode,
                    oriented_block_vertices_from_surface_polygon ) "\n\nRaise "
                                                                   "IndexError "
                                                                   "if "
                                                                   "polygon_id "
                                                                   "is not a "
                                                                   "polygon of "
                                                                   "the "
                                                                   "Surface "
                                                                   "mesh" )
            .def( "brep_surface_vertices_from_line_edge",
                checked_component_index< 2 >(
                    "brep_surface_vertices_from_line_edge",
                    static_cast< absl::InlinedVector< SurfacePolygonEdge,
                        2 > ( * )( const BRep&, const Surface3D&, const Line3D&,
                        index_t ) >( &surface_vertices_from_line_edge ),
                    EdgeCheck{} ),
                pybind11::arg( "model" ), pybind11::arg( "surface" ),
                pybind11::arg( "line" ), pybind11::arg( "edge_id" ),
                DOC( geode,
                    surface_vertices_from_line_edge ) "\n\nRaise IndexError if "
                                                      "edge_id is not an edge "
                                                      "of the Line mesh" )
            .def( "brep_oriented_surface_vertices_from_line_edge",
                checked_component_index< 2 >(
                    "brep_oriented_surface_vertices_from_line_edge",
                    static_cast< SurfacePolygonsEdgeVertices ( * )( const BRep&,
                        const Surface3D&, const Line3D&, index_t ) >(
                        &oriented_surface_vertices_from_line_edge ),
                    EdgeCheck{} ),
                pybind11::arg( "model" ), pybind11::arg( "surface" ),
                pybind11::arg( "line" ), pybind11::arg( "edge_id" ),
                DOC( geode,
                    oriented_surface_vertices_from_line_edge ) "\n\nRaise "
                                                               "IndexError if "
                                                               "edge_id is not "
                                                               "an edge of the "
                                                               "Line mesh" )
            .def( "section_surface_vertices_from_line_edge",
                checked_component_index< 2 >(
                    "section_surface_vertices_from_line_edge",
                    static_cast< absl::InlinedVector< SurfacePolygonEdge,
                        2 > ( * )( const Section&, const Surface2D&,
                        const Line2D&, index_t ) >(
                        &surface_vertices_from_line_edge ),
                    EdgeCheck{} ),
                pybind11::arg( "model" ), pybind11::arg( "surface" ),
                pybind11::arg( "line" ), pybind11::arg( "edge_id" ),
                DOC( geode,
                    surface_vertices_from_line_edge ) "\n\nRaise IndexError if "
                                                      "edge_id is not an edge "
                                                      "of the Line mesh" )
            .def( "section_oriented_surface_vertices_from_line_edge",
                checked_component_index< 2 >(
                    "section_oriented_surface_vertices_from_line_edge",
                    static_cast< SurfacePolygonsEdgeVertices ( * )(
                        const Section&, const Surface2D&, const Line2D&,
                        index_t ) >(
                        &oriented_surface_vertices_from_line_edge ),
                    EdgeCheck{} ),
                pybind11::arg( "model" ), pybind11::arg( "surface" ),
                pybind11::arg( "line" ), pybind11::arg( "edge_id" ),
                DOC( geode,
                    oriented_surface_vertices_from_line_edge ) "\n\nRaise "
                                                               "IndexError if "
                                                               "edge_id is not "
                                                               "an edge of the "
                                                               "Line mesh" );
    }
} // namespace geode