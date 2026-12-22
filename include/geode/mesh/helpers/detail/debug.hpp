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

#include <string_view>

#include <absl/types/span.h>

#include <geode/mesh/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Segment );
    FORWARD_DECLARATION_DIMENSION_CLASS( Triangle );
    FORWARD_DECLARATION_DIMENSION_CLASS( TetrahedralSolid );
    FORWARD_DECLARATION_DIMENSION_CLASS( TriangulatedSurface );
    ALIAS_3D( TetrahedralSolid );
    class Tetrahedron;
} // namespace geode

namespace geode
{
    namespace detail
    {
        /*!
         * Save the segment as the edged curve file segment_<suffix>.og_edc2d
         * (og_edc3d in 3D) in the current directory; debugging helper
         */
        template < index_t dimension >
        void save_segment(
            const Segment< dimension >& segment, std::string_view suffix );

        /*!
         * Save the triangle as the triangulated surface file
         * triangle_<suffix>.og_tsf2d (og_tsf3d in 3D) in the current
         * directory; debugging helper
         */
        template < index_t dimension >
        void save_triangle(
            const Triangle< dimension >& triangle, std::string_view suffix );

        /*!
         * Save each triangle of the surface listed in indices as a
         * triangulated surface file triangle_<index>_<suffix>.og_tsf2d
         * (og_tsf3d in 3D) in the current directory; debugging helper
         */
        template < index_t dimension >
        void save_triangles( const TriangulatedSurface< dimension >& surface,
            absl::Span< const index_t > indices,
            std::string_view suffix );

        /*!
         * Save the tetrahedron as the triangulated surface file
         * tet_<suffix>.og_tsf3d in the current directory; debugging helper
         */
        void opengeode_mesh_api save_tetrahedron(
            const Tetrahedron& tetrahedron, std::string_view suffix );

        /*!
         * Save each tetrahedron of the solid listed in indices as a
         * triangulated surface file tet_<index>_<suffix>.og_tsf3d in the
         * current directory; debugging helper
         */
        void opengeode_mesh_api save_tetrahedra(
            const TetrahedralSolid3D& solid,
            absl::Span< const index_t > indices,
            std::string_view suffix );
    } // namespace detail
} // namespace geode
