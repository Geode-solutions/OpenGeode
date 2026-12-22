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

#include <array>
#include <vector>

#include <geode/mesh/builder/surface_mesh_builder.hpp>
#include <geode/mesh/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( TriangulatedSurface );
} // namespace geode

namespace geode
{
    /*!
     * Builder to modify a triangulated surface
     */
    template < index_t dimension >
    class TriangulatedSurfaceBuilder : public SurfaceMeshBuilder< dimension >
    {
    public:
        static constexpr auto dim = dimension;

        TriangulatedSurfaceBuilder(
            TriangulatedSurfaceBuilder&& ) noexcept = default;

        /*!
         * Return the builder to modify the triangulated surface
         * @param[in] mesh The TriangulatedSurface to build/modify
         */
        [[nodiscard]] static std::unique_ptr<
            TriangulatedSurfaceBuilder< dimension > >
            create( TriangulatedSurface< dimension >& mesh );

        /*!
         * Create a triangle from its three vertices and return its index
         * @param[in] vertices The three vertices defining the triangle to
         * create
         * @return the index of the created triangle
         */
        index_t create_triangle( const std::array< index_t, 3 >& vertices );

        /*!
         * Create new triangles.
         * @param[in] nb Number of triangles to create
         * @return the index of the first created triangle
         */
        index_t create_triangles( index_t nb );

        /*!
         * Reserve storage for new triangles without creating them.
         * @param[in] nb Number of triangles to reserve
         */
        void reserve_triangles( index_t nb );

        void copy(
            const TriangulatedSurface< dimension >& triangulated_surface );

    protected:
        explicit TriangulatedSurfaceBuilder(
            TriangulatedSurface< dimension >& mesh );

    private:
        void do_create_polygon( absl::Span< const index_t > vertices ) final;

        virtual void do_create_triangle(
            const std::array< index_t, 3 >& vertices ) = 0;

        virtual void do_create_triangles( index_t nb ) = 0;

    private:
        TriangulatedSurface< dimension >& triangulated_surface_;
    };
    ALIAS_2D_AND_3D( TriangulatedSurfaceBuilder );
} // namespace geode
