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
    ALIAS_2D_AND_3D( InfiniteLine );
    ALIAS_2D_AND_3D( Point );
    ALIAS_2D_AND_3D( Segment );
    ALIAS_3D( Triangle );
    class Plane;
    enum struct POSITION;
} // namespace geode

namespace geode
{
    using SegmentSegmentIntersection = std::pair< POSITION, POSITION >;
    using SegmentTriangleIntersection = std::pair< POSITION, POSITION >;

    /*!
     * Return the position of the intersection on each of the two segments:
     * outside-outside if there is none, parallel-parallel if all the points are
     * colinear
     * @return the position of the intersection on the two segments.
     * Returns outside-outside if there is no intersection or parallel-parallel
     * if all points are colinear
     */
    template < index_t dimension >
    [[nodiscard]] SegmentSegmentIntersection
        segment_segment_intersection_detection(
            const Segment< dimension >& segment0,
            const Segment< dimension >& segment1 );

    /*!
     * Return the configuration of two colinear 2D segments: parallel-parallel
     * if they overlap
     * @return the position of the intersection on the two segments.
     * Returns parallel-parallel if there is segment overlap
     */
    [[nodiscard]] SegmentSegmentIntersection opengeode_geometry_api
        colinear_segment_segment_intersection_detection(
            const Segment2D& segment0, const Segment2D& segment1 );

    /*!
     * Return the position of the intersection of a 2D line on a segment:
     * outside if there is none or all the points are colinear
     * @return the position of the intersection on the segment.
     * Returns outside if there is no intersection or all points are
     * colinear
     */
    [[nodiscard]] POSITION opengeode_geometry_api
        segment_line_intersection_detection(
            const Segment2D& segment, const InfiniteLine2D& line );

    /*!
     * Return the position of the intersection of a line on a triangle: outside
     * if there is none or the line is coplanar with the triangle
     * @return the position of the intersection on the triangle.
     * Returns outside if there is no intersection or the line is
     * coplanar with the triangle
     */
    [[nodiscard]] POSITION opengeode_geometry_api
        line_triangle_intersection_detection(
            const InfiniteLine3D& line, const Triangle3D& triangle );

    /*!
     * Return the position of the intersection on the segment and on the
     * triangle: outside if there is none or the segment is coplanar with the
     * triangle
     * @return the position of the intersection on the segment and on the
     * triangle. Returns outside if there is no intersection or the segment is
     * coplanar with the triangle
     */
    [[nodiscard]] SegmentTriangleIntersection opengeode_geometry_api
        segment_triangle_intersection_detection(
            const Segment3D& segment, const Triangle3D& triangle );

    /*!
     * Return the position of the intersection of a plane on a segment: outside
     * if there is none or the segment is coplanar with the plane
     * @return the position of the intersection on the segment.
     * Returns outside if there is no intersection or the segment is
     * coplanar with the plane
     */
    [[nodiscard]] POSITION opengeode_geometry_api
        segment_plane_intersection_detection(
            const Segment3D& segment, const Plane& plane );
} // namespace geode
