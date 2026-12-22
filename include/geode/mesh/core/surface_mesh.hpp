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

#include <optional>

#include <absl/container/inlined_vector.h>
#include <absl/hash/hash.h>

#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/passkey.hpp>

#include <geode/mesh/common.hpp>
#include <geode/mesh/core/coordinate_reference_system_managers.hpp>
#include <geode/mesh/core/texture_manager.hpp>
#include <geode/mesh/core/vertex_set.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    FORWARD_DECLARATION_DIMENSION_CLASS( Polygon );
    FORWARD_DECLARATION_DIMENSION_CLASS( Vector );
    FORWARD_DECLARATION_DIMENSION_CLASS( BoundingBox );
    FORWARD_DECLARATION_DIMENSION_CLASS( Segment );
    FORWARD_DECLARATION_DIMENSION_CLASS( SurfaceEdges );
    FORWARD_DECLARATION_DIMENSION_CLASS( SurfaceMeshBuilder );

    ALIAS_2D_AND_3D( Vector );

    class AttributeManager;

    struct PolygonEdge;
} // namespace geode

namespace geode
{
    /*!
     * Local vertex of a polygon: the polygon index and the index of the vertex
     * in the polygon
     */
    struct opengeode_mesh_api PolygonVertex
    {
        /*!
         * Build a polygon vertex with invalid indices (NO_ID, NO_LID)
         */
        PolygonVertex() = default;
        /*!
         * Build the local vertex vertex_id of the polygon polygon_id
         */
        PolygonVertex( index_t polygon_id_in, local_index_t vertex_id_in )
            : polygon_id( polygon_id_in ), vertex_id( vertex_id_in )
        {
        }
        /*!
         * Build the polygon vertex at the start of the polygon edge
         */
        explicit PolygonVertex( const PolygonEdge& polygon_edge );
        [[nodiscard]] bool operator==( const PolygonVertex& other ) const
        {
            return polygon_id == other.polygon_id
                   && vertex_id == other.vertex_id;
        }
        [[nodiscard]] bool operator!=( const PolygonVertex& other ) const
        {
            return !( *this == other );
        }
        [[nodiscard]] bool operator<( const PolygonVertex& other ) const
        {
            if( polygon_id != other.polygon_id )
            {
                return polygon_id < other.polygon_id;
            }
            return vertex_id < other.vertex_id;
        }
        [[nodiscard]] std::string string() const
        {
            return absl::StrCat( "(", polygon_id, ", ", vertex_id, ")" );
        }
        template < typename Archive >
        void serialize( Archive& serializer );

        template < typename H >
        friend H AbslHashValue( H h, const PolygonVertex& value )
        {
            return H::combine(
                std::move( h ), value.polygon_id, value.vertex_id );
        }

        /*!
         * Index of the polygon
         */
        index_t polygon_id{ NO_ID };
        /*!
         * Index of the vertex in the polygon
         */
        local_index_t vertex_id{ NO_LID };
    };

    /*!
     * Local edge of a polygon: the polygon index and the index of the edge in
     * the polygon, edge i going from the vertex i to the vertex i + 1
     */
    struct opengeode_mesh_api PolygonEdge
    {
        /*!
         * Build a polygon edge with invalid indices (NO_ID, NO_LID)
         */
        PolygonEdge() = default;
        /*!
         * Build the local edge edge_id of the polygon polygon_id
         */
        PolygonEdge( index_t polygon_id_in, local_index_t edge_id_in )
            : polygon_id( polygon_id_in ), edge_id( edge_id_in )
        {
        }
        /*!
         * Build the polygon edge starting at the polygon vertex
         */
        explicit PolygonEdge( const PolygonVertex& polygon_vertex );
        [[nodiscard]] bool operator==( const PolygonEdge& other ) const
        {
            return polygon_id == other.polygon_id && edge_id == other.edge_id;
        }
        [[nodiscard]] bool operator!=( const PolygonEdge& other ) const
        {
            return !( *this == other );
        }
        [[nodiscard]] bool operator<( const PolygonEdge& other ) const
        {
            if( polygon_id != other.polygon_id )
            {
                return polygon_id < other.polygon_id;
            }
            return edge_id < other.edge_id;
        }
        [[nodiscard]] std::string string() const
        {
            return absl::StrCat( "(", polygon_id, ", ", edge_id, ")" );
        }
        template < typename Archive >
        void serialize( Archive& serializer );

        template < typename H >
        friend H AbslHashValue( H h, const PolygonEdge& value )
        {
            return H::combine(
                std::move( h ), value.polygon_id, value.edge_id );
        }

        /*!
         * Index of the polygon
         */
        index_t polygon_id{ NO_ID };
        /*!
         * Index of the edge in the polygon
         */
        local_index_t edge_id{ NO_LID };
    };

    using PolygonVertices = absl::InlinedVector< index_t, 3 >;

    using PolygonEdgesOnBorder = absl::InlinedVector< PolygonEdge, 3 >;

    using PolygonsAroundVertex = absl::InlinedVector< PolygonVertex, 10 >;

    using PolygonsAroundEdge = absl::InlinedVector< PolygonEdge, 2 >;

    /*!
     * Surface made of polygons (triangles, quads, ...) whose vertices have
     * coordinates
     */
    template < index_t dimension >
    class opengeode_mesh_api SurfaceMesh
        : public VertexSet,
          public CoordinateReferenceSystemManagers< dimension >
    {
        OPENGEODE_DISABLE_COPY( SurfaceMesh );

    public:
        PASSKEY( SurfaceMeshBuilder< dimension >, SurfaceMeshKey /*key*/ );
        using Builder = SurfaceMeshBuilder< dimension >;
        static constexpr auto dim = dimension;
        using VerticesAroundVertex = absl::InlinedVector< index_t, 10 >;

        SurfaceMesh( BITSERY );

        ~SurfaceMesh();

        /*!
         * Create an empty surface mesh with the default data structure
         */
        [[nodiscard]] static std::unique_ptr< SurfaceMesh< dimension > >
            create();

        /*!
         * Create a new SurfaceMesh using a specified data structure.
         * @param[in] impl Data structure implementation
         */
        [[nodiscard]] static std::unique_ptr< SurfaceMesh< dimension > > create(
            const MeshImpl& impl );

        /*!
         * Return a copy of the surface mesh, with the same data structure, name
         * and identifier
         */
        [[nodiscard]] std::unique_ptr< SurfaceMesh< dimension > > clone() const;

        /*!
         * Return the number of polygons
         */
        [[nodiscard]] index_t nb_polygons() const;

        [[nodiscard]] bool is_vertex_isolated( index_t vertex_id ) const;

        /*!
         * Return the number of vertices of the polygon
         */
        [[nodiscard]] local_index_t nb_polygon_vertices(
            index_t polygon_id ) const;

        /*!
         * Return the number of edges of the polygon
         */
        [[nodiscard]] local_index_t nb_polygon_edges(
            index_t polygon_id ) const;

        /*!
         * Return the index in the mesh of a local vertex of a polygon
         * @param[in] polygon_vertex Local index of vertex in polygon
         */
        [[nodiscard]] index_t polygon_vertex(
            const PolygonVertex& polygon_vertex ) const;

        /*!
         * Return the indices in the mesh of all the vertices of the polygon
         * @param[in] polygon_id Index of polygon.
         */
        [[nodiscard]] PolygonVertices polygon_vertices(
            index_t polygon_id ) const;

        /*!
         * Return the local index in the polygon of a vertex in the mesh.
         * @param[in] polygon_id Index of polygon.
         * @param[in] vertex_id Index of a vertex in the mesh.
         * @return Index in [0,nb_polygon_vertices()[ if polygon is around
         * the given vertex
         */
        [[nodiscard]] std::optional< local_index_t > vertex_in_polygon(
            index_t polygon_id, index_t vertex_id ) const;

        Polygon< dimension > polygon( index_t polygon_id ) const;

        /*!
         * Return the index in the mesh of a vertex of a polygon edge, vertex_id
         * being the local vertex of the edge (0 or 1)
         * @param[in] polygon_edge Local index of edge in a polygon.
         * @param[in] vertex_id Local index of vertex in the edge (0 or 1).
         */
        [[nodiscard]] index_t polygon_edge_vertex(
            const PolygonEdge& polygon_edge, local_index_t vertex_id ) const;

        /*!
         * Return the indices in the mesh of the two polygon edge vertices.
         * @param[in] polygon_edge Local index of edge in a polygon.
         */
        [[nodiscard]] std::array< index_t, 2 > polygon_edge_vertices(
            const PolygonEdge& polygon_edge ) const;

        /*!
         * Return the next vertex in the polygon (local indexation)
         * @param[in] polygon_vertex Local index of vertex in polygon
         */
        [[nodiscard]] PolygonVertex next_polygon_vertex(
            const PolygonVertex& polygon_vertex ) const;

        /*!
         * Return the previous vertex in the polygon (local indexation)
         * @param[in] polygon_vertex Local index of vertex in polygon
         */
        [[nodiscard]] PolygonVertex previous_polygon_vertex(
            const PolygonVertex& polygon_vertex ) const;

        /*!
         * Return the next edge in the polygon (local indexation)
         * @param[in] polygon_edge Local index of edge in polygon
         */
        [[nodiscard]] PolygonEdge next_polygon_edge(
            const PolygonEdge& polygon_edge ) const;

        /*!
         * Return the previous edge in a polygon (local indexation)
         * @param[in] polygon_edge Local index of edge in polygon
         */
        [[nodiscard]] PolygonEdge previous_polygon_edge(
            const PolygonEdge& polygon_edge ) const;

        /*!
         * Return the index of the polygon adjacent through the edge, or
         * std::nullopt if there is none
         * @param[in] polygon_edge Local index of edge in polygon.
         * @return the index of the adjacent polygon if it exists.
         */
        [[nodiscard]] std::optional< index_t > polygon_adjacent(
            const PolygonEdge& polygon_edge ) const;

        /*!
         * Return the edge of the adjacent polygon through which the polygons
         * are adjacent, or std::nullopt if there is none
         * @param[in] polygon_edge Local index of edge in polygon.
         * @return the index of the adjacent polygon edge if it exists.
         */
        [[nodiscard]] std::optional< PolygonEdge > polygon_adjacent_edge(
            const PolygonEdge& polygon_edge ) const;

        /*!
         * Return true if the vertex is on the border (the fan of polygons
         * around the vertex is open), or if no polygon uses the vertex; the
         * polygon adjacencies must be computed
         * @param[in] vertex_id Index the vertex.
         */
        [[nodiscard]] bool is_vertex_on_border( index_t vertex_id ) const;

        /*!
         * Return true if the polygon has no adjacent polygon through the edge
         * @param[in] polygon_edge Local index of edge in polygon.
         */
        [[nodiscard]] bool is_edge_on_border(
            const PolygonEdge& polygon_edge ) const;

        /*!
         * Return true if at least one of the polygon edges is on border
         * @param[in] polygon_id Index of a polygon
         */
        [[nodiscard]] bool is_polygon_on_border( index_t polygon_id ) const;

        /*!
         * Return the edges of the polygon that are on the border
         * @param[in] polygon_id Index of a polygon
         */
        [[nodiscard]] PolygonEdgesOnBorder polygon_edges_on_border(
            index_t polygon_id ) const;

        /*!
         * Return the next edge on the border; the given edge must be on the
         * border
         * @param[in] polygon_edge Local index of edge in a polygon.
         * @pre The given polygon edge should be on border.
         */
        [[nodiscard]] PolygonEdge next_on_border(
            const PolygonEdge& polygon_edge ) const;

        /*!
         * Return the previous edge on the border; the given edge must be on the
         * border
         * @param[in] polygon_edge Local index of edge in a polygon.
         * @pre The given polygon edge should be on border.
         */
        [[nodiscard]] PolygonEdge previous_on_border(
            const PolygonEdge& polygon_edge ) const;

        /*!
         * Return the length of the polygon edge
         * @param[in] polygon_edge Local index of edge in a polygon.
         */
        [[nodiscard]] double edge_length(
            const PolygonEdge& polygon_edge ) const;
        /*!
         * Return the length of the edge between the two given vertices
         */
        [[nodiscard]] double edge_length(
            const std::array< index_t, 2 >& polygon_edge_vertices ) const;

        /*!
         * Return the barycenter of the polygon edge
         * @param[in] polygon_edge Local index of edge in a polygon.
         */
        [[nodiscard]] Point< dimension > edge_barycenter(
            const PolygonEdge& polygon_edge ) const;
        /*!
         * Return the barycenter of the edge between the two given vertices
         */
        [[nodiscard]] Point< dimension > edge_barycenter(
            const std::array< index_t, 2 >& polygon_edge_vertices ) const;

        /*!
         * Return the barycenter of the polygon
         * @param[in] polygon_id Index of a polygon
         */
        [[nodiscard]] Point< dimension > polygon_barycenter(
            index_t polygon_id ) const;

        /*!
         * Return the area of the polygon, guaranteed only for a convex polygon
         * @param[in] polygon_id Index of a polygon.
         * @warning Result guaranteed only for convex polygon.
         * @note In 2D, the area is signed: negative if the polygon vertices are
         * in clockwise order.
         */
        [[nodiscard]] double polygon_area( index_t polygon_id ) const;

        /*!
         * Return the normal of the polygon, or std::nullopt if the polygon is
         * degenerated
         */
        template < index_t T = dimension >
        [[nodiscard]]
        std::enable_if_t< T == 3, std::optional< Vector3D > > polygon_normal(
            index_t polygon_id ) const;

        /*!
         * Return the normal at the vertex, the average of the normals of the
         * polygons around it weighted by their angle at the vertex, or
         * std::nullopt if it cannot be computed; the polygon adjacencies must
         * be computed
         */
        template < index_t T = dimension >
        [[nodiscard]]
        std::enable_if_t< T == 3, std::optional< Vector3D > >
            polygon_vertex_normal( index_t vertex_id ) const;

        /*!
         * Return if a polygon is degenerated (means stands into an
         * epsilon-large segment)
         */
        [[nodiscard]] bool is_polygon_degenerated( index_t polygon_id ) const;

        /*!
         * Return the vertices linked to the vertex by a polygon edge; the
         * polygon adjacencies must be computed
         */
        [[nodiscard]] virtual VerticesAroundVertex vertices_around_vertex(
            index_t vertex_id ) const;

        /*!
         * Return all the polygon vertices located at the vertex; the polygon
         * adjacencies must be computed
         * @param[in] vertex_id Index of the vertex.
         * @pre This function needs that polygon adjacencies are computed
         * @warning The returned reference points into an internal cache. It is
         * invalidated by any modification of the mesh (e.g. vertex creation
         * may reallocate the cache, builder operations reset it) and its
         * content may be recomputed by a later query on the same vertex.
         * Copy the result if it must outlive such operations.
         */
        [[nodiscard]] const PolygonsAroundVertex& polygons_around_vertex(
            index_t vertex_id ) const;

        /*!
         * Return all the polygon vertices located at the vertex of the given
         * polygon vertex; the polygon adjacencies must be computed
         * @param[in] polygon_vertex Local index of vertex in polygon.
         * @pre This function needs that polygon adjacencies are computed
         * @warning The returned reference points into an internal cache. It is
         * invalidated by any modification of the mesh (e.g. vertex creation
         * may reallocate the cache, builder operations reset it) and its
         * content may be recomputed by a later query on the same vertex.
         * Copy the result if it must outlive such operations.
         */
        [[nodiscard]] const PolygonsAroundVertex& polygons_around_vertex(
            const PolygonVertex& vertex ) const;

        /*!
         * Return the polygon edge going from the first vertex to the second
         * one, or std::nullopt if there is none; the polygon adjacencies must
         * be computed
         * @param[in] from_vertex_id Index of the vertex from which starts the
         * edge
         * @param[in] to_vertex_id Index of the vertex to which ends the edge
         * @return Local index if the edge is found.
         */
        [[nodiscard]] std::optional< PolygonEdge > polygon_edge_from_vertices(
            index_t from_vertex_id, index_t to_vertex_id ) const;

        /*!
         * Return one polygon edge between the two vertices given in any order,
         * or std::nullopt if there is none; the polygon adjacencies must be
         * computed
         * @param[in] edge_vertices Indices of the two edge vertices, in any
         * order
         * @return Local index of one of the edges if found.
         */
        [[nodiscard]] std::optional< PolygonEdge >
            polygon_edge_from_edge_vertices(
                const std::array< index_t, 2 >& edge_vertices ) const;

        [[nodiscard]] Segment< dimension > segment(
            const PolygonEdge& polygon_edge ) const;

        /*!
         * Return all the polygon edges between the two given vertices; the
         * polygon adjacencies must be computed
         * @return Local indices of the edges found
         */
        [[nodiscard]] PolygonsAroundEdge polygons_from_edge_vertices(
            absl::Span< const index_t > edge_vertices ) const;

        /*!
         * Return true if the edges of the surface are enabled
         */
        [[nodiscard]] bool are_edges_enabled() const;

        /*!
         * Compute and enable the edges of the surface, which are then available
         * through edges(). Several threads can call it at the same time: the
         * edges are computed once.
         */
        void enable_edges() const;

        /*!
         * Disable the edges of the surface and free them
         */
        void disable_edges() const;

        /*!
         * Return the edges of the surface
         * @exception OpenGeodeException if they are not enabled
         */
        [[nodiscard]] const SurfaceEdges< dimension >& edges() const;

        /*!
         * Return the manager of the attributes associated with the polygons
         */
        [[nodiscard]] AttributeManager& polygon_attribute_manager() const;

        /*!
         * Return the manager of the textures of the surface mesh
         */
        [[nodiscard]] TextureManager2D texture_manager() const;

        /*!
         * Return the bounding box of the vertices of the surface mesh
         */
        [[nodiscard]] BoundingBox< dimension > bounding_box() const;

        /*!
         * Return one polygon vertex located at the vertex, or std::nullopt if
         * no polygon uses it
         * @param[in] vertex_id Index of the vertex.
         */
        [[nodiscard]] std::optional< PolygonVertex > polygon_around_vertex(
            index_t vertex_id ) const;

        [[nodiscard]] double polygon_minimum_height( index_t polygon_id ) const;

    public:
        void associate_polygon_vertex_to_vertex(
            const PolygonVertex& polygon_vertex,
            index_t vertex_id,
            SurfaceMeshKey /*key*/ );

        void reset_polygons_around_vertex(
            index_t vertex_id, SurfaceMeshKey /*key*/ );

        void resize_vertex_storage(
            index_t nb_vertices, SurfaceMeshKey /*key*/ );

        void delete_vertex_storage(
            const std::vector< bool >& to_delete, SurfaceMeshKey /*key*/ );

        void permute_vertex_storage(
            absl::Span< const index_t > permutation, SurfaceMeshKey /*key*/ );

        [[nodiscard]] SurfaceEdges< dimension >& edges(
            SurfaceMeshKey /*key*/ );

        void copy_edges( const SurfaceMesh< dimension >& surface_mesh,
            SurfaceMeshKey /*key*/ );

    protected:
        SurfaceMesh();
        SurfaceMesh( SurfaceMesh&& other ) noexcept;
        SurfaceMesh& operator=( SurfaceMesh&& other ) noexcept;

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& serializer );

        [[nodiscard]] virtual index_t get_polygon_vertex(
            const PolygonVertex& polygon_vertex ) const = 0;

        [[nodiscard]] virtual local_index_t get_nb_polygon_vertices(
            index_t polygon_id ) const = 0;

        [[nodiscard]] virtual std::optional< index_t > get_polygon_adjacent(
            const PolygonEdge& polygon_edge ) const = 0;

        [[nodiscard]] virtual std::optional< PolygonVertex >
            get_polygon_around_vertex( index_t vertex_id ) const;

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_2D_AND_3D( SurfaceMesh );
} // namespace geode

namespace std
{
    template <>
    struct opengeode_mesh_api hash< geode::PolygonVertex >
    {
        size_t operator()( const geode::PolygonVertex& polygon_vertex ) const;
    };

    template <>
    struct opengeode_mesh_api hash< geode::PolygonEdge >
    {
        size_t operator()( const geode::PolygonEdge& polygon_edge ) const;
    };
} // namespace std