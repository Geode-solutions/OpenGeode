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
#include <vector>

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
    FORWARD_DECLARATION_DIMENSION_CLASS( Vector );
    FORWARD_DECLARATION_DIMENSION_CLASS( BoundingBox );
    FORWARD_DECLARATION_DIMENSION_CLASS( SolidEdges );
    FORWARD_DECLARATION_DIMENSION_CLASS( SolidFacets );
    FORWARD_DECLARATION_DIMENSION_CLASS( SolidMeshBuilder );

    ALIAS_2D_AND_3D( Vector );

    class AttributeManager;
    struct PolyhedronFacet;
} // namespace geode

namespace geode
{
    /*!
     * Local vertex of a polyhedron: the polyhedron index and the index of the
     * vertex in the polyhedron
     */
    struct opengeode_mesh_api PolyhedronVertex
    {
        /*!
         * Build a polyhedron vertex with invalid indices (NO_ID, NO_LID)
         */
        PolyhedronVertex() = default;
        explicit PolyhedronVertex( const PolyhedronFacet& facet );
        /*!
         * Build the local vertex vertex_id of the polyhedron polyhedron_id
         */
        PolyhedronVertex( index_t polyhedron_id_in, local_index_t vertex_id_in )
            : polyhedron_id( polyhedron_id_in ), vertex_id( vertex_id_in )
        {
        }
        [[nodiscard]] bool operator==( const PolyhedronVertex& other ) const
        {
            return polyhedron_id == other.polyhedron_id
                   && vertex_id == other.vertex_id;
        }
        [[nodiscard]] bool operator!=( const PolyhedronVertex& other ) const
        {
            return !( *this == other );
        }
        [[nodiscard]] bool operator<( const PolyhedronVertex& other ) const
        {
            if( polyhedron_id != other.polyhedron_id )
            {
                return polyhedron_id < other.polyhedron_id;
            }
            return vertex_id < other.vertex_id;
        }
        [[nodiscard]] std::string string() const
        {
            return absl::StrCat( "(", polyhedron_id, ", ", vertex_id, ")" );
        }
        template < typename Archive >
        void serialize( Archive& serializer );

        template < typename H >
        friend H AbslHashValue( H h, const PolyhedronVertex& value )
        {
            return H::combine(
                std::move( h ), value.polyhedron_id, value.vertex_id );
        }

        /*!
         * Index of the polyhedron
         */
        index_t polyhedron_id{ NO_ID };
        /*!
         * Index of the vertex in the polyhedron
         */
        local_index_t vertex_id{ NO_LID };
    };

    /*!
     * Local facet of a polyhedron: the polyhedron index and the index of the
     * facet in the polyhedron
     */
    struct opengeode_mesh_api PolyhedronFacet
    {
        /*!
         * Build a polyhedron facet with invalid indices (NO_ID, NO_LID)
         */
        PolyhedronFacet() = default;
        explicit PolyhedronFacet( const PolyhedronVertex& vertex );
        /*!
         * Build the local facet facet_id of the polyhedron polyhedron_id
         */
        PolyhedronFacet( index_t polyhedron_id_in, local_index_t facet_id_in )
            : polyhedron_id( polyhedron_id_in ), facet_id( facet_id_in )
        {
        }
        [[nodiscard]] bool operator==( const PolyhedronFacet& other ) const
        {
            return polyhedron_id == other.polyhedron_id
                   && facet_id == other.facet_id;
        }
        [[nodiscard]] bool operator!=( const PolyhedronFacet& other ) const
        {
            return !( *this == other );
        }
        [[nodiscard]] bool operator<( const PolyhedronFacet& other ) const
        {
            if( polyhedron_id != other.polyhedron_id )
            {
                return polyhedron_id < other.polyhedron_id;
            }
            return facet_id < other.facet_id;
        }
        [[nodiscard]] std::string string() const
        {
            return absl::StrCat( "(", polyhedron_id, ", ", facet_id, ")" );
        }
        template < typename Archive >
        void serialize( Archive& serializer );

        template < typename H >
        friend H AbslHashValue( H h, const PolyhedronFacet& value )
        {
            return H::combine(
                std::move( h ), value.polyhedron_id, value.facet_id );
        }

        /*!
         * Index of the polyhedron
         */
        index_t polyhedron_id{ NO_ID };
        /*!
         * Index of the facet in the polyhedron
         */
        local_index_t facet_id{ NO_LID };
    };

    /*!
     * Local vertex of a polyhedron facet: the polyhedron facet and the index of
     * the vertex in the facet
     */
    struct opengeode_mesh_api PolyhedronFacetVertex
    {
        /*!
         * Build a polyhedron facet vertex with invalid indices
         */
        PolyhedronFacetVertex() = default;
        /*!
         * Build the local vertex vertex_id of the polyhedron facet
         */
        PolyhedronFacetVertex(
            PolyhedronFacet facet, local_index_t vertex_id_in )
            : polyhedron_facet( std::move( facet ) ), vertex_id( vertex_id_in )
        {
        }
        [[nodiscard]] bool operator==(
            const PolyhedronFacetVertex& other ) const
        {
            return polyhedron_facet == other.polyhedron_facet
                   && vertex_id == other.vertex_id;
        }
        [[nodiscard]] bool operator!=(
            const PolyhedronFacetVertex& other ) const
        {
            return !( *this == other );
        }
        [[nodiscard]] bool operator<( const PolyhedronFacetVertex& other ) const
        {
            if( polyhedron_facet != other.polyhedron_facet )
            {
                return polyhedron_facet < other.polyhedron_facet;
            }
            return vertex_id < other.vertex_id;
        }
        [[nodiscard]] std::string string() const
        {
            return absl::StrCat( "(", polyhedron_facet.polyhedron_id, ", ",
                polyhedron_facet.facet_id, ", ", vertex_id, ")" );
        }
        template < typename Archive >
        void serialize( Archive& serializer );

        template < typename H >
        friend H AbslHashValue( H h, const PolyhedronFacetVertex& value )
        {
            return H::combine(
                std::move( h ), value.polyhedron_facet, value.vertex_id );
        }

        /*!
         * Polyhedron facet containing the vertex
         */
        PolyhedronFacet polyhedron_facet;
        /*!
         * Index of the vertex in the facet
         */
        local_index_t vertex_id{ NO_LID };
    };

    /*!
     * Local edge of a polyhedron facet: the polyhedron facet and the index of
     * the edge in the facet
     */
    struct opengeode_mesh_api PolyhedronFacetEdge
    {
        /*!
         * Build a polyhedron facet edge with invalid indices
         */
        PolyhedronFacetEdge() = default;
        /*!
         * Build the local edge edge_id of the polyhedron facet
         */
        PolyhedronFacetEdge( PolyhedronFacet facet, local_index_t edge_id_in )
            : polyhedron_facet( std::move( facet ) ), edge_id( edge_id_in )
        {
        }
        [[nodiscard]] bool operator==( const PolyhedronFacetEdge& other ) const
        {
            return polyhedron_facet == other.polyhedron_facet
                   && edge_id == other.edge_id;
        }
        [[nodiscard]] bool operator!=( const PolyhedronFacetEdge& other ) const
        {
            return !( *this == other );
        }
        [[nodiscard]] bool operator<( const PolyhedronFacetEdge& other ) const
        {
            if( polyhedron_facet != other.polyhedron_facet )
            {
                return polyhedron_facet < other.polyhedron_facet;
            }
            return edge_id < other.edge_id;
        }
        [[nodiscard]] std::string string() const
        {
            return absl::StrCat( "(", polyhedron_facet.polyhedron_id, ", ",
                polyhedron_facet.facet_id, ", ", edge_id, ")" );
        }
        template < typename Archive >
        void serialize( Archive& serializer );

        template < typename H >
        friend H AbslHashValue( H h, const PolyhedronFacetEdge& value )
        {
            return H::combine(
                std::move( h ), value.polyhedron_facet, value.edge_id );
        }

        /*!
         * Polyhedron facet containing the edge
         */
        PolyhedronFacet polyhedron_facet;
        /*!
         * Index of the edge in the facet
         */
        local_index_t edge_id{ NO_LID };
    };

    using PolyhedronEdgesVertices =
        absl::InlinedVector< std::array< index_t, 2 >, 6 >;

    using PolyhedronFacetVertices = absl::InlinedVector< index_t, 3 >;

    using PolyhedronFacetLocalVertices =
        absl::InlinedVector< local_index_t, 3 >;

    using PolyhedronFacetsVertices =
        absl::InlinedVector< PolyhedronFacetVertices, 4 >;

    using PolyhedronFacetsLocalVertices =
        absl::InlinedVector< PolyhedronFacetLocalVertices, 4 >;

    using PolyhedronVertices = absl::InlinedVector< index_t, 4 >;

    using PolyhedronFacets = absl::InlinedVector< PolyhedronFacet, 4 >;

    using PolyhedronFacetsOnBorder = PolyhedronFacets;

    using PolyhedraAroundVertex = absl::InlinedVector< PolyhedronVertex, 20 >;

    using PolyhedraAroundEdge = absl::InlinedVector< index_t, 10 >;

    using PolyhedraAroundFacet = absl::InlinedVector< PolyhedronFacet, 2 >;

    /*!
     * Solid made of polyhedra whose vertices have coordinates
     */
    template < index_t dimension >
    class SolidMesh : public VertexSet,
                      public CoordinateReferenceSystemManagers< dimension >
    {
        OPENGEODE_DISABLE_COPY( SolidMesh );
        OPENGEODE_TEMPLATE_ASSERT_3D( dimension );

    public:
        PASSKEY( SolidMeshBuilder< dimension >, SolidMeshKey /*key*/ );
        using Builder = SolidMeshBuilder< dimension >;
        static constexpr auto dim = dimension;
        using VerticesAroundVertex = absl::InlinedVector< index_t, 20 >;

        SolidMesh( BITSERY );

        ~SolidMesh();

        /*!
         * Create an empty solid mesh with the default data structure
         */
        [[nodiscard]] static std::unique_ptr< SolidMesh< dimension > > create();

        /*!
         * Create a new SolidMesh using a specified data structure.
         * @param[in] impl Data structure implementation.
         */
        [[nodiscard]] static std::unique_ptr< SolidMesh< dimension > > create(
            const MeshImpl& impl );

        /*!
         * Return a copy of the solid mesh, with the same data structure, name
         * and identifier
         */
        [[nodiscard]] std::unique_ptr< SolidMesh< dimension > > clone() const;
        /*!
         * Return the number of polyhedra
         */
        index_t nb_polyhedra() const;

        [[nodiscard]] bool is_vertex_isolated( index_t vertex_id ) const;

        /*!
         * Return the number of vertices of the polyhedron
         */
        [[nodiscard]] local_index_t nb_polyhedron_vertices(
            index_t polyhedron_id ) const;

        /*!
         * Return the number of facets of the polyhedron
         */
        [[nodiscard]] local_index_t nb_polyhedron_facets(
            index_t polyhedron_id ) const;

        /*!
         * Return the number of vertices of the polyhedron facet
         * @param[in] polyhedron_facet Local index of the facet in polyhedron.
         */
        [[nodiscard]] local_index_t nb_polyhedron_facet_vertices(
            const PolyhedronFacet& polyhedron_facet ) const;

        /*!
         * Return the index in the mesh of a local vertex of a polyhedron
         * @param[in] polyhedron_vertex Local index of vertex in polyhedron.
         */
        [[nodiscard]] index_t polyhedron_vertex(
            const PolyhedronVertex& polyhedron_vertex ) const;

        /*!
         * Return the indices in the mesh of all the vertices of the polyhedron
         * @param[in] polyhedron_id Index of polyhedron.
         */
        [[nodiscard]] PolyhedronVertices polyhedron_vertices(
            index_t polyhedron_id ) const;

        /*!
         * Return the local index in the polyhedron of a vertex in the mesh.
         * @param[in] polyhedron_id Index of polyhedron.
         * @param[in] vertex_id Index of a vertex in the mesh.
         * @return Index in [0,nb_polyhedron_vertices()[ if polyhedron is around
         * the given vertex
         */
        [[nodiscard]] std::optional< local_index_t > vertex_in_polyhedron(
            index_t polyhedron_id, index_t vertex_id ) const;

        /*!
         * Return the index in the mesh of a local vertex of a polyhedron facet
         * @param[in] polyhedron_facet_vertex Local index of the vertex in the
         * facet of a polyhedron.
         */
        [[nodiscard]] index_t polyhedron_facet_vertex(
            const PolyhedronFacetVertex& polyhedron_facet_vertex ) const;

        [[nodiscard]] PolyhedronVertex polyhedron_facet_vertex_id(
            const PolyhedronFacetVertex& polyhedron_facet_vertex ) const;

        /*!
         * Return the indices in the mesh of the two polyhedron edge vertices.
         * @param[in] polyhedron_facet_edge Local index of edge in a polyhedron.
         */
        [[nodiscard]] std::array< index_t, 2 > polyhedron_facet_edge_vertices(
            const PolyhedronFacetEdge& polyhedron_facet_edge ) const;

        [[nodiscard]] std::optional< PolyhedronFacetEdge >
            polyhedron_facet_edge_from_vertices(
                const std::array< index_t, 2 >& edge_vertices ) const;

        [[nodiscard]] std::optional< PolyhedronFacetEdge >
            polyhedron_facet_edge_from_vertices(
                const std::array< index_t, 2 >& edge_vertices,
                index_t polyhedron_id ) const;

        [[nodiscard]] virtual PolyhedronEdgesVertices polyhedron_edges_vertices(
            index_t polyhedron ) const;

        [[nodiscard]] std::optional< PolyhedronFacet >
            polyhedron_facet_from_vertices(
                PolyhedronFacetVertices polyhedron_facet_vertices ) const;

        [[nodiscard]] std::optional< PolyhedronFacet >
            polyhedron_facet_from_vertices(
                PolyhedronFacetVertices polyhedron_facet_vertices,
                index_t polyhedron_id ) const;

        /*!
         * Return the indices in the mesh of all the vertices of the polyhedron
         * facet
         */
        [[nodiscard]] PolyhedronFacetVertices polyhedron_facet_vertices(
            const PolyhedronFacet& polyhedron_facet ) const;

        [[nodiscard]] virtual PolyhedronFacetsVertices
            polyhedron_facets_vertices( index_t polyhedron ) const;

        [[nodiscard]] virtual PolyhedronFacetsLocalVertices
            polyhedron_facets_local_vertices( index_t polyhedron ) const;

        [[nodiscard]] virtual PolyhedronFacets polyhedron_vertex_facets(
            const PolyhedronVertex& polyhedron_vertex ) const;

        /*!
         * Return the index of the polyhedron adjacent through the facet, or
         * std::nullopt if there is none
         * @param[in] polyhedron_facet Local index of facet in polyhedron.
         * @return the index of the adjacent polyhedron if it exists.
         */
        [[nodiscard]] std::optional< index_t > polyhedron_adjacent(
            const PolyhedronFacet& polyhedron_facet ) const;

        /*!
         * Return the facet of the adjacent polyhedron through which the
         * polyhedra are adjacent, or std::nullopt if there is none
         * @param[in] polyhedron_facet Local index of facet in polyhedron.
         * @return the index of the adjacent polyhedron facet if it exists.
         */
        [[nodiscard]] virtual std::optional< PolyhedronFacet >
            polyhedron_adjacent_facet(
                const PolyhedronFacet& polyhedron_facet ) const;

        /*!
         * Return true if the polyhedron has no adjacent polyhedron through the
         * facet
         * @param[in] polyhedron_facet Local index of facet in polyhedron.
         */
        [[nodiscard]] bool is_polyhedron_facet_on_border(
            const PolyhedronFacet& polyhedron_facet ) const;

        /*!
         * Return true if at least one polyhedron facet is on border
         * @param[in] polyhedron_id Index of a polyhedron
         */
        [[nodiscard]] bool is_polyhedron_on_border(
            index_t polyhedron_id ) const;

        /*!
         * Return true if the edge belongs to the facet
         * @param[in] polyhedron_facet Local index of facet in polyhedron.
         * @param[in] edge_vertices Indices of edge vertices.
         */
        [[nodiscard]] bool is_edge_in_polyhedron_facet(
            const PolyhedronFacet& polyhedron_facet,
            const std::array< index_t, 2 >& edge_vertices ) const;

        /*!
         * Return the facets of the polyhedron that are on the border
         * @param[in] polyhedron_id Index of a polyhedron
         */
        [[nodiscard]] PolyhedronFacetsOnBorder polyhedron_facets_on_border(
            index_t polyhedron_id ) const;

        /*!
         * Return the length of the edge between the two given vertices
         * @param[in] edge_vertices Indices of edge vertices.
         */
        [[nodiscard]] double edge_length(
            const std::array< index_t, 2 >& edge_vertices ) const;

        /*!
         * Return the barycenter of the polyhedron
         * @param[in] polyhedron_id Index of a polyhedron
         */
        [[nodiscard]] Point< dimension > polyhedron_barycenter(
            index_t polyhedron_id ) const;

        /*!
         * Return the barycenter of the facet defined by the given vertices
         * @param[in] facet_vertices Vertex indices of the facet.
         */
        [[nodiscard]] Point< dimension > facet_barycenter(
            const PolyhedronFacetVertices& facet_vertices ) const;

        /*!
         * Return the barycenter of the edge between the two given vertices
         * @param[in] edge_vertices Indices of edge vertices.
         */
        [[nodiscard]] Point< dimension > edge_barycenter(
            const std::array< index_t, 2 >& edge_vertices ) const;

        /*!
         * Return the volume of the polyhedron
         * @param[in] polyhedron_id Index of a polyhedron.
         */
        [[nodiscard]] double polyhedron_volume( index_t polyhedron_id ) const;

        /*!
         * Return the area of a given PolyhedronFacet.
         * @param[in] polyhedron_facet Local index of facet in polyhedron.
         */
        [[nodiscard]] double polyhedron_facet_area(
            const PolyhedronFacet& polyhedron_facet ) const;

        /*!
         * Return the normal of the polyhedron facet, oriented towards the
         * inside of the polyhedron, or std::nullopt if the facet is degenerated
         * @param[in] polyhedron_facet Local index of facet in polyhedron.
         */
        [[nodiscard]] std::optional< Vector3D > polyhedron_facet_normal(
            const PolyhedronFacet& polyhedron_facet ) const;

        /*!
         * Return if a polyhedron is degenerated (means stands into an
         * epsilon-large plane)
         */
        [[nodiscard]] bool is_polyhedron_degenerated(
            index_t polyhedron_id ) const;

        /*!
         * Return the vertices linked to the vertex by a polyhedron edge; the
         * polyhedron adjacencies must be computed
         */
        [[nodiscard]] virtual VerticesAroundVertex vertices_around_vertex(
            index_t vertex_id ) const;

        /*!
         * Return all the polyhedron vertices located at the vertex; the
         * polyhedron adjacencies must be computed
         * @param[in] vertex_id Index of the vertex.
         * @pre This function needs that polyhedron adjacencies are computed
         * @warning The returned reference points into an internal cache. It is
         * invalidated by any modification of the mesh (e.g. builder operations
         * reset it).
         * Copy the result if it must outlive such operations.
         */
        [[nodiscard]] const PolyhedraAroundVertex& polyhedra_around_vertex(
            index_t vertex_id ) const;

        /*!
         * Return all the polyhedron vertices located at the vertex of the given
         * polyhedron vertex; the polyhedron adjacencies must be computed
         * @param[in] polyhedron_vertex Local index of vertex in polyhedron.
         * @pre This function needs that polyhedron adjacencies are computed
         * @warning The returned reference points into an internal cache. It is
         * invalidated by any modification of the mesh (e.g. builder operations
         * reset it).
         * Copy the result if it must outlive such operations.
         */
        [[nodiscard]] const PolyhedraAroundVertex& polyhedra_around_vertex(
            const PolyhedronVertex& polyhedron_vertex ) const;

        /*!
         * Return true if a polyhedron facet around the vertex is on the border;
         * the polyhedron adjacencies must be computed
         * @param[in] vertex_id Index of the vertex.
         * @pre This function needs that polyhedron adjacencies are computed
         */
        [[nodiscard]] bool is_vertex_on_border( index_t vertex_id ) const;

        /*!
         * Return true if at least one of the polyhedron facets around the edge
         * is on border
         * @param[in] vertices Indices of edge vertices.
         */
        [[nodiscard]] bool is_edge_on_border(
            const std::array< index_t, 2 >& vertices ) const;

        /*!
         * Return true if at least one of the polyhedron facets around the edges
         * is on border
         * @param[in] vertices Indices of edge vertices.
         * @param[in] first_polyhedron One polyhedron index to begin research
         */
        [[nodiscard]] bool is_edge_on_border(
            const std::array< index_t, 2 >& vertices,
            index_t first_polyhedron ) const;

        /*!
         * Return the indices of all the polyhedra that contain both vertices of
         * the edge; the polyhedron adjacencies must be computed
         * @param[in] vertices Indices of edge vertices.
         * @pre This function needs that polyhedron adjacencies are computed
         */
        [[nodiscard]] virtual PolyhedraAroundEdge polyhedra_around_edge(
            const std::array< index_t, 2 >& vertices ) const;

        /*!
         * Get all the polyhedra around the edge.
         * @param[in] edge Local index of an edge in a polyhedron.
         * @pre This function needs that polyhedron adjacencies are computed
         */
        [[nodiscard]] virtual PolyhedraAroundEdge polyhedra_around_edge(
            const PolyhedronFacetEdge& edge ) const;

        /*!
         * Get one polyhedron with both edge vertices.
         * @param[in] vertices Indices of edge vertices.
         * @pre This function needs that polyhedron adjacencies are computed
         */
        [[nodiscard]] std::optional< index_t > polyhedron_around_edge(
            const std::array< index_t, 2 >& vertices ) const;

        /*!
         * Return the indices of all the polyhedra that contain both vertices of
         * the edge, starting the search from the polyhedron first_polyhedron,
         * which must contain the edge: the result always contains
         * first_polyhedron, even if it does not contain the edge (no polyhedron
         * is then reliably found around the edge); the polyhedron adjacencies
         * must be computed
         * @param[in] vertices Indices of edge vertices.
         * @param[in] first_polyhedron One polyhedron index to begin research.
         * @pre This function needs that polyhedron adjacencies are computed
         */
        [[nodiscard]] virtual PolyhedraAroundEdge polyhedra_around_edge(
            const std::array< index_t, 2 >& vertices,
            index_t first_polyhedron ) const;

        /*!
         * Return all the polyhedron facets made of the given vertices; the
         * polyhedron adjacencies must be computed
         * @param[in] facet_vertices Vertex indices of the facet.
         */
        [[nodiscard]] PolyhedraAroundFacet polyhedra_from_facet_vertices(
            PolyhedronFacetVertices facet_vertices ) const;

        /*!
         * Return the local indices in the polyhedron of the two given vertices,
         * NO_LID for a vertex that is not in the polyhedron
         * @param[in] polyhedron_id Index of polyhedron.
         * @param[in] edge_vertices Global indices of the two edge vertices.
         */
        [[nodiscard]] std::array< local_index_t, 2 >
            edge_vertices_in_polyhedron( index_t polyhedron_id,
                const std::array< index_t, 2 >& edge_vertices ) const;

        /*!
         * Return true if the edges of the solid are enabled
         */
        [[nodiscard]] bool are_edges_enabled() const;

        /*!
         * Compute and enable the edges of the solid, which are then available
         * through edges(). Several threads can call it at the same time: the
         * edges are computed once.
         */
        void enable_edges() const;

        /*!
         * Disable the edges of the solid and free them
         */
        void disable_edges() const;

        /*!
         * Return the edges of the solid
         * @exception OpenGeodeException if they are not enabled
         */
        [[nodiscard]] const SolidEdges< dimension >& edges() const;

        /*!
         * Return true if the facets of the solid are enabled
         */
        [[nodiscard]] bool are_facets_enabled() const;

        /*!
         * Compute and enable the facets of the solid, which are then available
         * through facets(). Several threads can call it at the same time: the
         * facets are computed once.
         */
        void enable_facets() const;

        /*!
         * Disable the facets of the solid and free them
         */
        void disable_facets() const;

        /*!
         * Return the facets of the solid
         * @exception OpenGeodeException if they are not enabled
         */
        [[nodiscard]] const SolidFacets< dimension >& facets() const;

        /*!
         * Return the manager of the attributes associated with the polyhedra
         */
        [[nodiscard]] AttributeManager& polyhedron_attribute_manager() const;

        /*!
         * Return the manager of the textures of the solid mesh
         */
        [[nodiscard]] TextureManager3D texture_manager() const;

        /*!
         * Return the bounding box of the vertices of the solid mesh
         */
        [[nodiscard]] BoundingBox< dimension > bounding_box() const;

        /*!
         * Return one polyhedron vertex located at the vertex, or std::nullopt
         * if no polyhedron uses it
         * @param[in] vertex_id Index of the vertex.
         */
        [[nodiscard]] std::optional< PolyhedronVertex >
            polyhedron_around_vertex( index_t vertex_id ) const;

        [[nodiscard]] double polyhedron_minimum_height(
            index_t polyhedron_id ) const;

    public:
        void associate_polyhedron_vertex_to_vertex(
            const PolyhedronVertex& polyhedron_vertex,
            index_t vertex_id,
            SolidMeshKey /*key*/ );

        void reset_polyhedra_around_vertex(
            index_t vertex_id, SolidMeshKey /*key*/ );

        void reset_polyhedra_around_vertices(
            absl::Span< const index_t > vertices, SolidMeshKey /*key*/ );

        void resize_vertex_storage( index_t nb_vertices, SolidMeshKey /*key*/ );

        void delete_vertex_storage(
            const std::vector< bool >& to_delete, SolidMeshKey /*key*/ );

        void permute_vertex_storage(
            absl::Span< const index_t > permutation, SolidMeshKey /*key*/ );

        [[nodiscard]] SolidEdges< dimension >& edges( SolidMeshKey /*key*/ );

        void copy_edges(
            const SolidMesh< dimension >& solid, SolidMeshKey /*key*/ );

        [[nodiscard]] SolidFacets< dimension >& facets( SolidMeshKey /*key*/ );

        void copy_facets(
            const SolidMesh< dimension >& solid, SolidMeshKey /*key*/ );

    protected:
        SolidMesh();
        SolidMesh( SolidMesh&& other ) noexcept;
        SolidMesh& operator=( SolidMesh&& other ) noexcept;

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& serializer );

        [[nodiscard]] virtual index_t get_polyhedron_vertex(
            const PolyhedronVertex& polyhedron_vertex ) const = 0;

        [[nodiscard]] virtual local_index_t get_nb_polyhedron_vertices(
            index_t polyhedron_id ) const = 0;

        [[nodiscard]] virtual local_index_t get_nb_polyhedron_facets(
            index_t polyhedron_id ) const = 0;

        [[nodiscard]] virtual local_index_t get_nb_polyhedron_facet_vertices(
            const PolyhedronFacet& polyhedron_facet ) const = 0;

        [[nodiscard]] virtual PolyhedronVertex get_polyhedron_facet_vertex_id(
            const PolyhedronFacetVertex& polyhedron_facet_vertex ) const = 0;

        [[nodiscard]] virtual std::optional< index_t > get_polyhedron_adjacent(
            const PolyhedronFacet& polyhedron_facet ) const = 0;

        [[nodiscard]] virtual std::optional< PolyhedronVertex >
            get_polyhedron_around_vertex( index_t vertex_id ) const;

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_3D( SolidMesh );
} // namespace geode

namespace std
{
    template <>
    struct opengeode_mesh_api hash< geode::PolyhedronVertex >
    {
        size_t operator()(
            const geode::PolyhedronVertex& polyhedron_vertex ) const;
    };

    template <>
    struct opengeode_mesh_api hash< geode::PolyhedronFacet >
    {
        size_t operator()(
            const geode::PolyhedronFacet& polyhedron_facet ) const;
    };

    template <>
    struct opengeode_mesh_api hash< geode::PolyhedronFacetVertex >
    {
        size_t operator()(
            const geode::PolyhedronFacetVertex& polyhedron_facet_vertex ) const;
    };

    template <>
    struct opengeode_mesh_api hash< geode::PolyhedronFacetEdge >
    {
        size_t operator()(
            const geode::PolyhedronFacetEdge& polyhedron_facet_edge ) const;
    };
} // namespace std