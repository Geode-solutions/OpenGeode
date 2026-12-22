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

#include <absl/types/span.h>

#include <geode/basic/cell_array.hpp>
#include <geode/basic/identifier.hpp>
#include <geode/basic/pimpl.hpp>

#include <geode/image/common.hpp>

namespace geode
{
    class RGBColor;
} // namespace geode

namespace geode
{
    /*!
     * Regular grid of colored cells (pixels or voxels)
     */
    template < index_t dimension >
    class RasterImage : public CellArray< dimension >, public Identifier
    {
        friend class bitsery::Access;

    public:
        static constexpr auto dim = dimension;
        using CellIndices = typename CellArray< dimension >::CellIndices;

        RasterImage();
        /*!
         * Build a raster image with the given number of cells in each direction
         */
        explicit RasterImage( std::array< index_t, dimension > cells_number );
        RasterImage( RasterImage&& other ) noexcept;
        RasterImage& operator=( RasterImage&& other ) noexcept;
        ~RasterImage();

        [[nodiscard]] static std::string native_extension_static()
        {
            static const auto extension =
                absl::StrCat( "og_img", dimension, "d" );
            return extension;
        }

        /*!
         * Return the extension of the native OpenGeode file format of the
         * raster image
         */
        [[nodiscard]] std::string native_extension() const
        {
            return native_extension_static();
        }

        [[nodiscard]] index_t cell_index(
            const CellIndices& index ) const override;

        [[nodiscard]] CellIndices cell_indices( index_t index ) const override;

        [[nodiscard]] const RGBColor& color( index_t index ) const;

        void set_color( index_t index, RGBColor color );

        /*!
         * All the cell colors, stored contiguously in cell index order
         */
        [[nodiscard]] absl::Span< const RGBColor > colors() const;

        /*!
         * All the cell colors, stored contiguously in cell index order, for
         * bulk modifications
         */
        [[nodiscard]] absl::Span< RGBColor > modifiable_colors();

        /*!
         * Return a copy of the raster image
         */
        [[nodiscard]] RasterImage clone() const;

    private:
        template < typename Archive >
        void serialize( Archive& serializer );

        void repair_colors();

        using CellArray< dimension >::set_array_dimensions;
        using CellArray< dimension >::copy;

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_1D_AND_2D_AND_3D( RasterImage );
} // namespace geode
