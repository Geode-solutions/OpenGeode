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

#include <absl/container/inlined_vector.h>

#include <geode/basic/cell_array.hpp>
#include <geode/basic/passkey.hpp>
#include <geode/basic/pimpl.hpp>

#include <geode/mesh/common.hpp>

namespace bitsery
{
    class Access;
} // namespace bitsery

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( BoundingBox );
    FORWARD_DECLARATION_DIMENSION_CLASS( GridBuilder );
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    FORWARD_DECLARATION_DIMENSION_CLASS( Vector );
    FORWARD_DECLARATION_DIMENSION_CLASS( CoordinateSystem );
    class AttributeManager;
} // namespace geode

namespace geode
{
    /*!
     * Grid of cells aligned on the axes of a coordinate system, with cell and
     * vertex indices given as one index per direction
     */
    template < index_t dimension >
    class Grid : public CellArray< dimension >
    {
        OPENGEODE_DISABLE_COPY( Grid );
        friend class bitsery::Access;

    public:
        PASSKEY( GridBuilder< dimension >, GridKey /*key*/ );
        using Builder = GridBuilder< dimension >;
        static constexpr auto dim = dimension;
        using CellIndices = typename CellArray< dimension >::CellIndices;
        using VertexIndices = CellIndices;
        using CellVertices = std::array< VertexIndices, 1 << dimension >;
        using CellsAroundVertex =
            absl::InlinedVector< CellIndices, 1 << dimension >;

        ~Grid();

        /*!
         * Return the coordinate system of the grid: its origin and its cell
         * directions
         */
        [[nodiscard]] const CoordinateSystem< dimension >&
            grid_coordinate_system() const;

        /*!
         * Return the number of vertices of a cell: 4 in 2D, 8 in 3D
         */
        [[nodiscard]] local_index_t nb_cell_vertices() const
        {
            return nb_cell_vertices_static();
        }

        [[nodiscard]] static constexpr local_index_t nb_cell_vertices_static()
        {
            /* returns 1*pow(2,dimension) using binary operators (faster). */
            return 1 << dimension;
        }

        [[nodiscard]] double cell_length_in_direction(
            index_t direction ) const;

        /*!
         * Return the size of a cell: its area in 2D, its volume in 3D, computed
         * as the product of its lengths
         */
        [[nodiscard]] double cell_size() const;

        [[nodiscard]] Point< dimension > grid_point(
            const VertexIndices& index ) const;

        /*!
         * Return the total number of grid vertices
         */
        [[nodiscard]] index_t nb_grid_vertices() const;

        [[nodiscard]] index_t nb_vertices_in_direction(
            index_t direction ) const;

        /*!
         * Return the number of grid vertices on the border of the grid
         */
        [[nodiscard]] index_t nb_vertices_on_borders() const;

        [[nodiscard]] virtual index_t vertex_index(
            const VertexIndices& index ) const = 0;

        [[nodiscard]] virtual VertexIndices vertex_indices(
            index_t index ) const = 0;

        [[nodiscard]] CellVertices cell_vertices(
            const CellIndices& cell_id ) const;

        [[nodiscard]] VertexIndices cell_vertex_indices(
            const CellIndices& cell_id, local_index_t vertex_id ) const;

        [[nodiscard]] local_index_t cell_local_vertex(
            const CellIndices& cell_id, const VertexIndices& vertex_id ) const;

        [[nodiscard]] std::optional< VertexIndices > next_vertex(
            const VertexIndices& index, index_t direction ) const;

        [[nodiscard]] std::optional< VertexIndices > previous_vertex(
            const VertexIndices& index, index_t direction ) const;

        [[nodiscard]] bool is_grid_vertex_on_border(
            const VertexIndices& index ) const;

        [[nodiscard]] Point< dimension > cell_barycenter(
            const CellIndices& cell_id ) const;

        /*!
         * Return true if the point is inside the grid, up to a GLOBAL_EPSILON
         * away from its bounding box
         */
        [[nodiscard]] bool contains( const Point< dimension >& query ) const;

        /*!
         * Return the indices of the grid vertex closest to the point
         */
        [[nodiscard]] VertexIndices closest_vertex(
            const Point< dimension >& query ) const;

        /*!
         * Return the indices of the cells containing the point: none if it is
         * outside, several if it is near a cell limit
         * @param[in] query Position of point
         * @return None, one or several cell index/indices that contain the
         * query point.
         */
        [[nodiscard]] CellsAroundVertex cells(
            const Point< dimension >& query ) const;

        [[nodiscard]] CellsAroundVertex cells_around(
            VertexIndices vertex_indices ) const;

        /*!
         * Return the manager of the attributes associated with the cells
         */
        [[nodiscard]] virtual AttributeManager&
            cell_attribute_manager() const = 0;

        /*!
         * Return the manager of the attributes associated with the grid
         * vertices
         */
        [[nodiscard]] virtual AttributeManager&
            grid_vertex_attribute_manager() const = 0;

        /*!
         * Return the bounding box of the grid
         */
        [[nodiscard]] BoundingBox< dimension > grid_bounding_box() const;

    public:
        void set_grid_origin( Point< dimension > origin, GridKey /*key*/ );

        void set_grid_dimensions( std::array< index_t, dimension > cells_number,
            std::array< double, dimension > cells_length,
            GridKey /*key*/ );

        void set_grid_directions(
            std::array< Vector< dimension >, dimension > directions,
            GridKey /*key*/ );

        void copy( const Grid< dimension >& grid, GridKey /*key*/ );

    protected:
        Grid();
        Grid( Grid&& other ) noexcept;
        Grid& operator=( Grid&& other ) noexcept;

        /*!
         * Called after any modification of the grid coordinate system
         */
        virtual void grid_coordinate_system_changed() {}

    private:
        template < typename Archive >
        void serialize( Archive& serializer );

        using CellArray< dimension >::set_array_dimensions;
        using CellArray< dimension >::copy;

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_2D_AND_3D( Grid );

    namespace detail
    {
        static constexpr std::array< std::array< geode::local_index_t, 2 >, 12 >
            CELL_EDGE_VERTICES_3D{ { { 0, 1 }, { 0, 2 }, { 2, 3 }, { 1, 3 },
                { 4, 5 }, { 4, 6 }, { 6, 7 }, { 5, 7 }, { 0, 4 }, { 1, 5 },
                { 2, 6 }, { 3, 7 } } };

        static constexpr std::array< std::array< geode::local_index_t, 4 >, 6 >
            CELL_FACET_VERTICES_3D{ { { 0, 2, 6, 4 }, { 1, 5, 7, 3 },
                { 0, 4, 5, 1 }, { 2, 3, 7, 6 }, { 0, 1, 3, 2 },
                { 4, 6, 7, 5 } } };

        static constexpr std::array< std::array< geode::local_index_t, 3 >, 8 >
            CELL_EDGES_AROUND_VERTEX_3D{ { { 0, 1, 8 }, { 0, 3, 9 },
                { 1, 2, 10 }, { 2, 3, 11 }, { 4, 5, 8 }, { 4, 7, 9 },
                { 5, 6, 10 }, { 6, 7, 11 } } };

        static constexpr std::array< std::array< geode::local_index_t, 3 >, 8 >
            CELL_FACETS_AROUND_VERTEX_3D{ { { 0, 2, 4 }, { 1, 2, 4 },
                { 0, 3, 4 }, { 1, 3, 4 }, { 0, 2, 5 }, { 1, 2, 5 }, { 0, 3, 5 },
                { 1, 3, 5 } } };
    } // namespace detail
} // namespace geode
