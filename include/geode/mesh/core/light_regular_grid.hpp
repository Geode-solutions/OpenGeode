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

#include <geode/basic/identifier.hpp>
#include <geode/basic/passkey.hpp>
#include <geode/basic/pimpl.hpp>

#include <geode/mesh/common.hpp>
#include <geode/mesh/core/grid.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( BoundingBox );
    FORWARD_DECLARATION_DIMENSION_CLASS( GridCoordinateReferenceSystemManager );
    FORWARD_DECLARATION_DIMENSION_CLASS(
        GridCoordinateReferenceSystemManagerBuilder );
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    FORWARD_DECLARATION_DIMENSION_CLASS( Vector );
    class AttributeManager;
} // namespace geode

namespace geode
{
    /*!
     * Regular grid that only stores its geometry (origin, cell numbers and
     * lengths), without explicit vertices or cells
     */
    template < index_t dimension >
    class LightRegularGrid : public Grid< dimension >, public Identifier
    {
    public:
        PASSKEY( GridCoordinateReferenceSystemManagerBuilder< dimension >,
            GridCRSManagerBuilderKey );

        static constexpr auto dim = dimension;
        using CellIndices = typename Grid< dimension >::CellIndices;
        using VertexIndices = typename Grid< dimension >::VertexIndices;
        using VerticesAroundVertex =
            absl::InlinedVector< index_t, 2 * dimension >;

        /*!
         * Build a grid from its origin, the number of cells and the cell length
         * in each direction, the directions being the axes
         */
        LightRegularGrid( Point< dimension > origin,
            std::array< index_t, dimension > cells_number,
            std::array< double, dimension > cells_length );
        /*!
         * Build a grid from its origin, the number of cells in each direction
         * and the vector of a cell along each direction
         */
        LightRegularGrid( Point< dimension > origin,
            std::array< index_t, dimension > cells_number,
            std::array< Vector< dimension >, dimension > directions );
        LightRegularGrid( LightRegularGrid&& other ) noexcept;
        LightRegularGrid& operator=( LightRegularGrid&& other ) noexcept;
        ~LightRegularGrid();

        [[nodiscard]] static std::string_view native_extension_static()
        {
            static const auto extension =
                absl::StrCat( "og_lrgd", dimension, "d" );
            return extension;
        }

        /*!
         * Return the file extension of the native format of the grid
         */
        [[nodiscard]] std::string_view native_extension() const
        {
            return native_extension_static();
        }

        [[nodiscard]] index_t vertex_index(
            const VertexIndices& index ) const override;

        [[nodiscard]] VertexIndices vertex_indices(
            index_t index ) const override;

        [[nodiscard]] index_t cell_index(
            const CellIndices& index ) const override;

        [[nodiscard]] CellIndices cell_indices( index_t index ) const override;

        [[nodiscard]] Point< dimension > point( index_t vertex_id ) const;

        [[nodiscard]] VerticesAroundVertex vertices_around_vertex(
            index_t vertex_id ) const;

        [[nodiscard]] AttributeManager& cell_attribute_manager() const override;

        [[nodiscard]] AttributeManager&
            grid_vertex_attribute_manager() const override;

        [[nodiscard]] BoundingBox< dimension > bounding_box() const;

        [[nodiscard]] LightRegularGrid< dimension > clone() const;

        /*!
         * Return the manager of the grid coordinate reference systems
         */
        [[nodiscard]] const GridCoordinateReferenceSystemManager< dimension >&
            grid_coordinate_reference_system_manager() const;

    public:
        [[nodiscard]] GridCoordinateReferenceSystemManager< dimension >&
            modifiable_grid_coordinate_reference_system_manager(
                GridCRSManagerBuilderKey /*key*/ );

    private:
        void grid_coordinate_system_changed() override;

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& serializer );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_2D_AND_3D( LightRegularGrid );
} // namespace geode
