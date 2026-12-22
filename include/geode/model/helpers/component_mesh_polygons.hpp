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

#pragma once

#include <absl/container/linked_hash_map.h>

#include <geode/basic/uuid.hpp>

#include <geode/mesh/core/solid_mesh.hpp>
#include <geode/mesh/core/surface_mesh.hpp>

#include <geode/model/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Block );
    FORWARD_DECLARATION_DIMENSION_CLASS( Surface );
    FORWARD_DECLARATION_DIMENSION_CLASS( Line );
    ALIAS_3D( Block );
    ALIAS_2D_AND_3D( Surface );
    ALIAS_2D_AND_3D( Line );
    class BRep;
    class Section;
} // namespace geode

namespace geode
{
    /*!
     * Return the unique vertex of each vertex of the polygon of the Surface
     * mesh, NO_ID for a vertex without unique vertex
     */
    [[nodiscard]] PolygonVertices opengeode_model_api polygon_unique_vertices(
        const Section& model, const Surface2D& surface, index_t polygon_id );

    /*!
     * Return the unique vertex of each vertex of the polygon of the Surface
     * mesh, NO_ID for a vertex without unique vertex
     */
    [[nodiscard]] PolygonVertices opengeode_model_api polygon_unique_vertices(
        const BRep& model, const Surface3D& surface, index_t polygon_id );

    /*!
     * Return the unique vertex of each vertex of the polyhedron facet of the
     * Block mesh, NO_ID for a vertex without unique vertex
     */
    [[nodiscard]] PolygonVertices opengeode_model_api polygon_unique_vertices(
        const BRep& model, const Block3D& block, const PolyhedronFacet& facet );

    struct ModelComponentMeshPolygons
    {
        using SurfacePolygons =
            absl::linked_hash_map< uuid, std::vector< index_t > >;
        SurfacePolygons surface_polygons;
    };

    struct SectionComponentMeshPolygons : public ModelComponentMeshPolygons
    {
    };

    [[nodiscard]] SectionComponentMeshPolygons opengeode_model_api
        component_mesh_polygons( const Section& section,
            const PolygonVertices& polygon_unique_vertices );

    [[nodiscard]] SectionComponentMeshPolygons opengeode_model_api
        component_mesh_polygons( const Section& section,
            const Surface2D& surface,
            index_t polygon_id );

    struct BRepComponentMeshPolygons : public ModelComponentMeshPolygons
    {
        using BlockPolygons =
            absl::linked_hash_map< uuid, std::vector< PolyhedronFacet > >;
        BlockPolygons block_polygons;
    };

    [[nodiscard]] BRepComponentMeshPolygons opengeode_model_api
        component_mesh_polygons(
            const BRep& brep, const PolygonVertices& polygon_unique_vertices );

    [[nodiscard]] BRepComponentMeshPolygons opengeode_model_api
        component_mesh_polygons(
            const BRep& brep, const Surface3D& surface, index_t polygon_id );

    [[nodiscard]] BRepComponentMeshPolygons opengeode_model_api
        component_mesh_polygons( const BRep& brep,
            const Block3D& block,
            const PolyhedronFacet& facet );

    /*!
     * A polyhedron facet of a Block mesh together with the indices of its
     * vertices in the Block mesh
     */
    struct BlockPolyhedronFacet
    {
        /*!
         * Build an empty BlockPolyhedronFacet
         */
        BlockPolyhedronFacet() = default;
        /*!
         * Build a BlockPolyhedronFacet of the given facet, without vertices yet
         */
        BlockPolyhedronFacet( PolyhedronFacet facet_in )
            : facet{ std::move( facet_in ) }
        {
        }

        /*!
         * Polyhedron facet: polyhedron index and facet index in the Block mesh
         */
        PolyhedronFacet facet;
        /*!
         * Block mesh vertices of the facet; in the results of the helpers, they
         * follow the order of the vertices of the Surface polygon
         */
        PolygonVertices vertices;
    };

    /*!
     * The Block polyhedron facets coincident with a Surface polygon: the one
     * with the same orientation and the one with the opposite orientation, each
     * possibly std::nullopt
     */
    struct BlockPolyhedraFacetVertices
    {
        /*!
         * Return the number of facets found, between 0 and 2
         */
        [[nodiscard]] index_t nb_facets() const
        {
            index_t counter{ 0 };
            if( oriented_polyhedron_facet )
            {
                counter++;
            }
            if( opposite_polyhedron_facet )
            {
                counter++;
            }
            return counter;
        }

        /*!
         * Block facet with the same orientation as the Surface polygon, or
         * std::nullopt
         */
        std::optional< BlockPolyhedronFacet > oriented_polyhedron_facet;
        /*!
         * Block facet with the opposite orientation to the Surface polygon, or
         * std::nullopt
         */
        std::optional< BlockPolyhedronFacet > opposite_polyhedron_facet;
    };

    /*!
     * A polygon edge of a Surface mesh together with the indices of its two
     * vertices in the Surface mesh
     */
    struct SurfacePolygonEdge
    {
        /*!
         * Build an empty SurfacePolygonEdge
         */
        SurfacePolygonEdge() = default;
        /*!
         * Build a SurfacePolygonEdge of the given polygon edge, without
         * vertices yet
         */
        SurfacePolygonEdge( PolygonEdge edge_in ) : edge{ std::move( edge_in ) }
        {
        }

        /*!
         * Polygon edge: polygon index and edge index in the Surface mesh
         */
        PolygonEdge edge;
        /*!
         * Surface mesh vertices of the two ends of the edge; in the results of
         * the helpers, they follow the order of the vertices of the Line edge
         */
        std::array< index_t, 2 > vertices;
    };

    /*!
     * The Surface polygon edges coincident with a Line edge: the one with the
     * same orientation and the one with the opposite orientation, each possibly
     * std::nullopt
     */
    struct SurfacePolygonsEdgeVertices
    {
        /*!
         * Return the number of edges found, between 0 and 2
         */
        [[nodiscard]] index_t nb_edges() const
        {
            index_t counter{ 0 };
            if( oriented_edge )
            {
                counter++;
            }
            if( opposite_edge )
            {
                counter++;
            }
            return counter;
        }

        /*!
         * Surface edge with the same orientation as the Line edge, or
         * std::nullopt
         */
        std::optional< SurfacePolygonEdge > oriented_edge;
        /*!
         * Surface edge with the opposite orientation to the Line edge, or
         * std::nullopt
         */
        std::optional< SurfacePolygonEdge > opposite_edge;
    };

    /*!
     * Return the polyhedron facets of the Block mesh whose vertices are
     * identified with those of the Surface polygon (0 to 2 facets)
     * @exception OpenGeodeException if the polygon is neither a triangle nor a
     * quadrangle (internal error)
     */
    [[nodiscard]] PolyhedraAroundFacet opengeode_model_api
        block_mesh_polyhedra_from_surface_polygon( const BRep& model,
            const Block3D& block,
            const Surface3D& surface,
            index_t polygon_id );

    /*!
     * Return the BlockPolyhedronFacet coincident with the Surface polygon (0 to
     * 2): each gives the polyhedron facet and, in 'vertices', the Block mesh
     * vertices matching the polygon vertices in the polygon order
     * @exception OpenGeodeException if the polygon is neither a triangle nor a
     * quadrangle (internal error)
     */
    [[nodiscard]] absl::InlinedVector< BlockPolyhedronFacet, 2 >
        opengeode_model_api block_vertices_from_surface_polygon(
            const BRep& model,
            const Block3D& block,
            const Surface3D& surface,
            index_t polygon_id );

    /*!
     * Same as block_vertices_from_surface_polygon, the facets being sorted:
     * oriented_polyhedron_facet is the one with the same orientation as the
     * Surface polygon, opposite_polyhedron_facet the one with the opposite
     * orientation (std::nullopt if absent)
     * @exception OpenGeodeException if the polygon is neither a triangle nor a
     * quadrangle (internal error)
     */
    [[nodiscard]] BlockPolyhedraFacetVertices opengeode_model_api
        oriented_block_vertices_from_surface_polygon( const BRep& model,
            const Block3D& block,
            const Surface3D& surface,
            index_t polygon_id );

    /*!
     * Return the SurfacePolygonEdge of the Surface coincident with the edge of
     * the Line (0 to 2): each gives the polygon edge and the Surface mesh
     * vertices matching the Line edge vertices in the edge order; the edge
     * vertices must be identified with Surface vertices (unique vertices)
     */
    [[nodiscard]] absl::InlinedVector< SurfacePolygonEdge, 2 >
        opengeode_model_api surface_vertices_from_line_edge( const BRep& model,
            const Surface3D& surface,
            const Line3D& line,
            index_t edge_id );

    /*!
     * Return the SurfacePolygonEdge of the Surface coincident with the edge of
     * the Line, sorted: oriented_edge is the one with the same orientation as
     * the Line edge, opposite_edge the one with the opposite orientation
     * (std::nullopt if absent); the edge vertices must be identified with
     * Surface vertices (unique vertices)
     */
    [[nodiscard]] SurfacePolygonsEdgeVertices opengeode_model_api
        oriented_surface_vertices_from_line_edge( const BRep& model,
            const Surface3D& surface,
            const Line3D& line,
            index_t edge_id );

    /*!
     * Return the SurfacePolygonEdge of the Surface coincident with the edge of
     * the Line (0 to 2): each gives the polygon edge and the Surface mesh
     * vertices matching the Line edge vertices in the edge order; the edge
     * vertices must be identified with Surface vertices (unique vertices)
     */
    [[nodiscard]] absl::InlinedVector< SurfacePolygonEdge, 2 >
        opengeode_model_api surface_vertices_from_line_edge(
            const Section& model,
            const Surface2D& surface,
            const Line2D& line,
            index_t edge_id );

    /*!
     * Return the SurfacePolygonEdge of the Surface coincident with the edge of
     * the Line, sorted: oriented_edge is the one with the same orientation as
     * the Line edge, opposite_edge the one with the opposite orientation
     * (std::nullopt if absent); the edge vertices must be identified with
     * Surface vertices (unique vertices)
     */
    [[nodiscard]] SurfacePolygonsEdgeVertices opengeode_model_api
        oriented_surface_vertices_from_line_edge( const Section& model,
            const Surface2D& surface,
            const Line2D& line,
            index_t edge_id );

    namespace detail
    {
        template < typename Model >
        [[nodiscard]] ModelComponentMeshPolygons::SurfacePolygons
            surface_component_mesh_polygons( const Model& model,
                const PolygonVertices& polygon_unique_vertices );

        [[nodiscard]] BRepComponentMeshPolygons::BlockPolygons
            opengeode_model_api
            block_component_mesh_polygons( const BRep& brep,
                const PolygonVertices& polygon_unique_vertices );

        [[nodiscard]] std::vector< PolyhedronFacet >
            opengeode_model_api block_component_mesh_polygons( const BRep& brep,
                const PolygonVertices& polygon_unique_vertices,
                const Block3D& block );
    } // namespace detail
} // namespace geode