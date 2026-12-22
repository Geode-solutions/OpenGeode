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

#include <vector>

#include <geode/basic/mapping.hpp>
#include <geode/basic/passkey.hpp>

#include <geode/mesh/common.hpp>
#include <geode/mesh/core/solid_mesh.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( SolidEdgesBuilder );

    class AttributeManager;
} // namespace geode

namespace geode
{
    /*!
     * Edges of a solid mesh, available once enabled with enable_edges()
     */
    template < index_t dimension >
    class SolidEdges
    {
        OPENGEODE_DISABLE_COPY( SolidEdges );
        OPENGEODE_TEMPLATE_ASSERT_3D( dimension );

    public:
        PASSKEY( SolidEdgesBuilder< dimension >, SolidEdgesKey /*key*/ );
        using Builder = SolidEdgesBuilder< dimension >;
        static constexpr auto dim = dimension;

        SolidEdges();
        explicit SolidEdges( const SolidMesh< dimension >& solid );
        ~SolidEdges();

        /*!
         * Return the number of edges
         */
        [[nodiscard]] index_t nb_edges() const;

        [[nodiscard]] bool is_edge_isolated( index_t edge_id ) const;

        /*!
         * Return the indices of the two vertices of the edge
         * @param[in] edge_id Index of an edge.
         */
        [[nodiscard]] const std::array< index_t, 2 >& edge_vertices(
            index_t edge_id ) const;

        /*!
         * Return the index of the edge between the two given vertices, in any
         * order, or std::nullopt if there is none
         * @param[in] vertices Unordered vertex indices
         */
        [[nodiscard]] std::optional< index_t > edge_from_vertices(
            const std::array< index_t, 2 >& vertices ) const;

        [[nodiscard]] bool is_opposite(
            index_t edge_id, const std::array< index_t, 2 >& vertices ) const;

        /*!
         * Return the manager of the attributes associated with the edges
         */
        [[nodiscard]] AttributeManager& edge_attribute_manager() const;

    public:
        void update_edge_vertices(
            absl::Span< const index_t > old2new, SolidEdgesKey /*key*/ );

        BijectiveMapping< index_t > update_edge_vertex(
            std::array< index_t, 2 > edge_vertices,
            index_t edge_vertex_id,
            index_t new_vertex_id,
            SolidEdgesKey /*key*/ );

        void remove_edge(
            std::array< index_t, 2 > edge_vertices, SolidEdgesKey /*key*/ );

        std::vector< index_t > delete_edges(
            const std::vector< bool >& to_delete, SolidEdgesKey /*key*/ );

        std::vector< index_t > remove_isolated_edges( SolidEdgesKey /*key*/ );

        /*!
         * Reserve memory for nb additional edges
         */
        void reserve_edges( index_t nb, SolidEdgesKey /*key*/ );

        index_t find_or_create_edge(
            std::array< index_t, 2 > edge_vertices, SolidEdgesKey /*key*/ )
        {
            return find_or_create_edge( std::move( edge_vertices ) );
        }

        void overwrite_edges(
            const SolidEdges< dimension >& from, SolidEdgesKey /*key*/ );

    private:
        index_t find_or_create_edge( std::array< index_t, 2 > edge_vertices );

        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& serializer );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_3D( SolidEdges );
} // namespace geode
