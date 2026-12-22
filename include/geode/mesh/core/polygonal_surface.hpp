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

#include <geode/mesh/common.hpp>
#include <geode/mesh/core/surface_mesh.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( PolygonalSurfaceBuilder );
    ALIAS_2D_AND_3D( Vector );
    class AttributeManager;
    struct PolygonEdge;
} // namespace geode

namespace geode
{
    /*!
     * Surface mesh made of polygons (triangles, quads, ...)
     */
    template < index_t dimension >
    class PolygonalSurface : public SurfaceMesh< dimension >
    {
    public:
        using Builder = PolygonalSurfaceBuilder< dimension >;
        static constexpr auto dim = dimension;

        PolygonalSurface( BITSERY );

        /*!
         * Create an empty polygonal surface with the default data structure
         */
        [[nodiscard]] static std::unique_ptr< PolygonalSurface< dimension > >
            create();

        /*!
         * Create a new PolygonalSurface using a specified data structure.
         * @param[in] impl Data structure implementation
         */
        [[nodiscard]] static std::unique_ptr< PolygonalSurface< dimension > >
            create( const MeshImpl& impl );

        [[nodiscard]] static MeshType type_name_static();

        /*!
         * Return a copy of the polygonal surface, with the same data structure,
         * name and identifier
         */
        [[nodiscard]] std::unique_ptr< PolygonalSurface< dimension > >
            clone() const;

    protected:
        PolygonalSurface() = default;
        PolygonalSurface( PolygonalSurface&& other ) noexcept = default;
        PolygonalSurface& operator=(
            PolygonalSurface&& other ) noexcept = default;
    };
    ALIAS_2D_AND_3D( PolygonalSurface );
} // namespace geode
