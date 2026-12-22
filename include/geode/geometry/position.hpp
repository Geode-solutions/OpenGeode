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

#include <geode/geometry/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( InfiniteLine );
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    FORWARD_DECLARATION_DIMENSION_CLASS( Segment );
    FORWARD_DECLARATION_DIMENSION_CLASS( Triangle );
    ALIAS_2D( InfiniteLine );
    ALIAS_2D_AND_3D( Point );
    ALIAS_2D_AND_3D( Segment );
    ALIAS_3D( Triangle );
    class Plane;
    class Tetrahedron;
    enum struct POSITION;
    enum struct SIDE;
} // namespace geode

namespace geode
{
    /*!
     * Return the side of the 2D segment on which the point lies
     */
    [[nodiscard]] SIDE opengeode_geometry_api point_side_to_segment(
        const Point2D& point, const Segment2D& segment );

    /*!
     * Return the side of the 2D line on which the point lies
     */
    [[nodiscard]] SIDE opengeode_geometry_api point_side_to_line(
        const Point2D& point, const InfiniteLine2D& line );

    /*!
     * Return the side of the plane on which the point lies
     */
    [[nodiscard]] SIDE opengeode_geometry_api point_side_to_plane(
        const Point3D& point, const Plane& plane );

    /*!
     * Return the side of the 3D triangle on which the point lies
     */
    [[nodiscard]] SIDE opengeode_geometry_api point_side_to_triangle(
        const Point3D& point, const Triangle3D& triangle );

    /*!
     * Return the position of a point on a segment: inside, outside or on a
     * vertex
     */
    template < index_t dimension >
    [[nodiscard]] POSITION point_segment_position(
        const Point< dimension >& point, const Segment< dimension >& segment );

    /*!
     * Return the position of a point relative to a triangle: inside, outside,
     * on a vertex or on an edge
     */
    template < index_t dimension >
    [[nodiscard]] POSITION point_triangle_position(
        const Point< dimension >& point,
        const Triangle< dimension >& triangle );

    /*!
     * Return the position of a point relative to a tetrahedron: inside,
     * outside, on a vertex, an edge or a facet
     */
    [[nodiscard]] POSITION opengeode_geometry_api point_tetrahedron_position(
        const Point3D& point, const Tetrahedron& tetra );

    /*!
     * Return true if the three points are exactly aligned.
     */
    template < index_t dimension >
    [[nodiscard]] bool are_points_aligned( const Point< dimension >& point0,
        const Point< dimension >& point1,
        const Point< dimension >& point2 );
} // namespace geode
