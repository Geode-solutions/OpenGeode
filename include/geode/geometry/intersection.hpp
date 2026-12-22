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

#include <optional>

#include <absl/container/inlined_vector.h>

#include <geode/geometry/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( InfiniteLine );
    FORWARD_DECLARATION_DIMENSION_CLASS( OwnerInfiniteLine );
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    FORWARD_DECLARATION_DIMENSION_CLASS( Segment );
    FORWARD_DECLARATION_DIMENSION_CLASS( Sphere );
    FORWARD_DECLARATION_DIMENSION_CLASS( Triangle );
    FORWARD_DECLARATION_DIMENSION_CLASS( Ellipse );
    FORWARD_DECLARATION_DIMENSION_CLASS( OwnerEllipse );
    ALIAS_2D_AND_3D( InfiniteLine );
    ALIAS_2D_AND_3D( OwnerInfiniteLine );
    ALIAS_2D_AND_3D( Point );
    ALIAS_2D_AND_3D( Segment );
    ALIAS_3D( Triangle );
    ALIAS_2D_AND_3D( Ellipse );
    ALIAS_1D_AND_2D_AND_3D( OwnerEllipse );
    class Circle;
    class Cylinder;
    class Plane;
} // namespace geode

namespace geode
{
    /*!
     * Outcome of an intersection computation: none (too far), intersect,
     * parallel (no unique point) or incorrect (computed points are not within
     * the global epsilon of the objects)
     *
     * Objects closer than GLOBAL_EPSILON are considered intersecting.
     * - none: the objects are farther than GLOBAL_EPSILON.
     * - intersect: the result points are within GLOBAL_EPSILON of both objects.
     * - parallel: no point is returned. Depending on the function, the
     *   objects have parallel directions (up to GLOBAL_EPSILON over their
     *   extent), whatever their distance, or overlap in a common support
     *   (line or plane). Check the distance between the objects when needed.
     * - incorrect: the computed points are not within GLOBAL_EPSILON of both
     *   objects.
     */
    enum struct INTERSECTION_TYPE
    {
        none,
        intersect,
        parallel,
        incorrect
    };

    template < typename Intersection >
    struct CorrectnessInfo
    {
        using Correctness = std::pair< bool, Intersection >;

        CorrectnessInfo(
            Correctness& first_correctness, Correctness& second_correctness )
            : first{ std::move( first_correctness ) },
              second{ std::move( second_correctness ) }
        {
        }

        Correctness first;
        Correctness second;
    };

    /*!
     * Result of an intersection computation: type, and the intersection when
     * there is one
     */
    template < typename Intersection >
    struct IntersectionResult
    {
        IntersectionResult( Intersection intersection,
            CorrectnessInfo< Intersection > correctness_info )
            : result( std::move( intersection ) ),
              type( INTERSECTION_TYPE::intersect ),
              correctness( std::move( correctness_info ) )
        {
            if( !correctness->first.first || !correctness->second.first )
            {
                type = INTERSECTION_TYPE::incorrect;
            }
        }
        IntersectionResult( INTERSECTION_TYPE intersection_type )
            : type( intersection_type )
        {
        }

        /*!
         * Return true if the objects intersect
         */
        [[nodiscard]] bool has_intersection() const
        {
            return type == INTERSECTION_TYPE::intersect;
        }

        operator bool() const
        {
            return has_intersection();
        }

        /*!
         * Intersection (point, points or line), meaningful only if
         * has_intersection()
         */
        std::optional< Intersection > result;
        /*!
         * Kind of result: none, intersect, parallel or incorrect
         */
        INTERSECTION_TYPE type;
        std::optional< CorrectnessInfo< Intersection > > correctness;
    };

    /*!
     * Intersect an infinite line and a plane and return an IntersectionResult
     * holding the point
     * @return the IntersectionResult, whose result is the intersection point
     * if any.
     */
    [[nodiscard]] IntersectionResult< Point3D >
        opengeode_geometry_api line_plane_intersection(
            const InfiniteLine3D& line, const Plane& plane );

    /*!
     * Intersect an infinite line and a sphere and return an IntersectionResult
     * holding the intersection points
     * @return the IntersectionResult, whose result holds the intersection
     * points if any.
     */
    template < index_t dimension >
    [[nodiscard]] IntersectionResult<
        absl::InlinedVector< Point< dimension >, 2 > >
        line_sphere_intersection( const InfiniteLine< dimension >& line,
            const Sphere< dimension >& sphere );

    /*!
     * Intersect a segment and a sphere and return an IntersectionResult holding
     * the intersection points
     * @return the IntersectionResult, whose result holds the intersection
     * points if any.
     */
    template < index_t dimension >
    [[nodiscard]] IntersectionResult<
        absl::InlinedVector< Point< dimension >, 2 > >
        segment_sphere_intersection( const Segment< dimension >& segment,
            const Sphere< dimension >& sphere );

    /*!
     * Intersect a segment and a plane and return an IntersectionResult holding
     * the point (no point if the segment lies in the plane)
     * @return the IntersectionResult, whose result is the intersection point
     * if any.
     * @warning if the segment is included in the plane nothing is returned
     */
    [[nodiscard]] IntersectionResult< Point3D >
        opengeode_geometry_api segment_plane_intersection(
            const Segment3D& segment, const Plane& plane );

    /*!
     * Intersect a segment and a triangle and return an IntersectionResult
     * holding the point
     *
     * The result is parallel when the segment direction deviates from the
     * triangle plane by less than GLOBAL_EPSILON over the triangle extent
     * (whatever their distance), or when the segment lies within
     * GLOBAL_EPSILON of the triangle plane near the triangle and of the
     * triangle. A segment shorter than GLOBAL_EPSILON is considered as a point.
     * @return the IntersectionResult, whose result is the intersection point
     * if any.
     */
    [[nodiscard]] IntersectionResult< Point3D >
        opengeode_geometry_api segment_triangle_intersection(
            const Segment3D& segment, const Triangle3D& triangle );

    /*!
     * Intersect an infinite line and a triangle and return an
     * IntersectionResult holding the point
     *
     * The result is parallel when the line direction deviates from the
     * triangle plane by less than GLOBAL_EPSILON over the triangle extent
     * (whatever their distance), or when the line lies within GLOBAL_EPSILON
     * of the triangle plane near the triangle and of the triangle.
     * @return the IntersectionResult, whose result is the intersection point
     * if any.
     */
    [[nodiscard]] IntersectionResult< Point3D >
        opengeode_geometry_api line_triangle_intersection(
            const InfiniteLine3D& line, const Triangle3D& triangle );

    /*!
     * Intersect two 2D infinite lines and return an IntersectionResult holding
     * the point
     * @return the IntersectionResult, whose result is the intersection point
     * if any.
     */
    [[nodiscard]] IntersectionResult< Point2D >
        opengeode_geometry_api line_line_intersection(
            const InfiniteLine2D& line0, const InfiniteLine2D& line1 );

    /*!
     * Intersect two 2D segments and return an IntersectionResult holding the
     * point
     *
     * The result is parallel when the segment0 direction deviates from
     * segment1 by less than GLOBAL_EPSILON over the segment1 extent (whatever
     * their distance), or when the segments overlap within GLOBAL_EPSILON. A
     * segment shorter than GLOBAL_EPSILON is considered as a point.
     * @return the IntersectionResult, whose result is the intersection point
     * if any.
     */
    [[nodiscard]] IntersectionResult< Point2D >
        opengeode_geometry_api segment_segment_intersection(
            const Segment2D& segment0, const Segment2D& segment1 );

    /*!
     * Intersect a 2D segment and an infinite line and return an
     * IntersectionResult holding the point
     *
     * The result is parallel when the segment deviates from the line
     * direction by less than GLOBAL_EPSILON over the segment extent (whatever
     * their distance), or when the segment lies within GLOBAL_EPSILON of the
     * line.
     * @return the IntersectionResult, whose result is the intersection point
     * if any.
     */
    [[nodiscard]] IntersectionResult< Point2D >
        opengeode_geometry_api segment_line_intersection(
            const Segment2D& segment, const InfiniteLine2D& line );

    /*!
     * Intersect a segment and a cylinder and return an IntersectionResult
     * holding the intersection points
     * @return the IntersectionResult, whose result holds the intersection
     * points if any.
     */
    [[nodiscard]] IntersectionResult< absl::InlinedVector< Point3D, 2 > >
        opengeode_geometry_api segment_cylinder_intersection(
            const Segment3D& segment, const Cylinder& cylinder );

    /*!
     * Intersect an infinite line and a cylinder and return an
     * IntersectionResult holding the intersection points
     * @return the IntersectionResult, whose result holds the intersection
     * points if any.
     */
    [[nodiscard]] IntersectionResult< absl::InlinedVector< Point3D, 2 > >
        opengeode_geometry_api line_cylinder_intersection(
            const InfiniteLine3D& line, const Cylinder& cylinder );

    /*!
     * Intersect a triangle and a circle and return an IntersectionResult
     * holding the intersection points
     * @return the IntersectionResult, whose result holds the intersection
     * points if any.
     */
    [[nodiscard]] IntersectionResult< absl::InlinedVector< Point3D, 2 > >
        opengeode_geometry_api triangle_circle_intersection(
            const Triangle3D& triangle, const Circle& circle );

    /*!
     * Intersect a plane and a circle and return an IntersectionResult holding
     * the intersection points
     *
     * The result is parallel when the circle lies within GLOBAL_EPSILON of the
     * plane, none when it is parallel to the plane over its extent and farther
     * than GLOBAL_EPSILON.
     * @return the IntersectionResult, whose result holds the intersection
     * points if any.
     */
    [[nodiscard]] IntersectionResult< absl::InlinedVector< Point3D, 2 > >
        opengeode_geometry_api plane_circle_intersection(
            const Plane& plane, const Circle& circle );

    /*!
     * Compute the intersection between two planes
     * @return the IntersectionResult, whose result is the intersection line
     * if any.
     * @details the planes are parallel when the sine of their angle is below
     * GLOBAL_EPSILON: parallel when the plane0 origin is within GLOBAL_EPSILON
     * of plane1, none otherwise.
     */
    [[nodiscard]] IntersectionResult< OwnerInfiniteLine3D >
        opengeode_geometry_api plane_plane_intersection(
            const Plane& plane0, const Plane& plane1 );

    /*!
     * Compute the intersection between a segment and an ellipse
     * @return the IntersectionResult, whose result holds the intersection
     * points if any.
     */
    template < index_t dimension >
    [[nodiscard]] IntersectionResult<
        absl::InlinedVector< Point< dimension >, 2 > >
        opengeode_geometry_api segment_ellipse_intersection(
            const Segment< dimension >& segment,
            const Ellipse< dimension >& ellipse );

    /*!
     * Compute the intersection between a line and an ellipse
     * @return the IntersectionResult, whose result holds the intersection
     * points if any.
     */
    template < index_t dimension >
    [[nodiscard]] IntersectionResult<
        absl::InlinedVector< Point< dimension >, 2 > >
        opengeode_geometry_api line_ellipse_intersection(
            const InfiniteLine< dimension >& line,
            const Ellipse< dimension >& ellipse );

} // namespace geode