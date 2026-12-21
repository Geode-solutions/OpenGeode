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

#include <geode/basic/pimpl.hpp>

#include <geode/mesh/common.hpp>
#include <geode/mesh/core/solid_mesh.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    FORWARD_DECLARATION_DIMENSION_CLASS( RasterImage );
    FORWARD_DECLARATION_DIMENSION_CLASS( Texture );
    ALIAS_3D( Point );
    ALIAS_3D( RasterImage );
    class AttributeManager;
} // namespace geode

namespace geode
{
    /*!
     * Texture of a mesh: a raster image with texture coordinates for the
     * vertices of the mesh elements
     */
    template <>
    class opengeode_mesh_api Texture< 3 >
    {
        OPENGEODE_DISABLE_COPY( Texture );
        friend class bitsery::Access;

    public:
        Texture( AttributeManager& manager, std::string_view name );
        Texture( Texture&& other ) noexcept;
        ~Texture();

        /*!
         * Return the raster image of the texture
         */
        [[nodiscard]] const RasterImage3D& image() const;

        void set_image( RasterImage3D&& image );

        [[nodiscard]] const Point3D& texture_coordinates(
            const PolyhedronVertex& vertex ) const;

        void set_texture_coordinates(
            const PolyhedronVertex& vertex, const Point3D& coordinates ) const;

        [[nodiscard]] uuid texture_id() const;

    private:
        Texture();

        template < typename Archive >
        void serialize( Archive& serializer );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_3D( Texture );
} // namespace geode