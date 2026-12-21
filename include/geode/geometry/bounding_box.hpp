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
#include <geode/geometry/point.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( InfiniteLine );
    FORWARD_DECLARATION_DIMENSION_CLASS( Ray );
    FORWARD_DECLARATION_DIMENSION_CLASS( Segment );
    FORWARD_DECLARATION_DIMENSION_CLASS( Triangle );
    FORWARD_DECLARATION_DIMENSION_CLASS( Vector );
    class Tetrahedron;
} // namespace geode

namespace geode
{
    /*!
     * Axis-aligned bounding box
     */
    template < index_t dimension >
    class BoundingBox
    {
    public:
        /*!
         * Build an empty bounding box
         */
        BoundingBox();
        BoundingBox( Point< dimension > min, Point< dimension > max );
        BoundingBox( const BoundingBox& other );
        BoundingBox& operator=( const BoundingBox& other );
        BoundingBox( BoundingBox&& other ) noexcept;
        BoundingBox& operator=( BoundingBox&& other ) noexcept;
        ~BoundingBox();

        /*!
         * Extend the bounding box to contain the given box
         */
        void add_box( const BoundingBox< dimension >& box );

        /*!
         * Extend the bounding box to contain the given point
         */
        void add_point( const Point< dimension >& point );

        /*!
         * Move each face of the bounding box outwards by length, i.e. grow it
         * by length on both sides in every direction
         */
        void extends( double length );

        /*!
         * Return true if the point is inside the bounding box
         */
        bool contains( const Point< dimension >& point ) const;

        /*!
         * Return true if the given box is inside the bounding box
         */
        bool contains( const BoundingBox< dimension >& bbox ) const;

        bool epsilon_contains( const Point< dimension >& point ) const;

        bool epsilon_contains( const BoundingBox< dimension >& bbox ) const;

        /*!
         * Return true if the two bounding boxes intersect
         */
        [[nodiscard]] bool intersects(
            const BoundingBox< dimension >& bbox ) const;

        /*!
         * Return true if the ray crosses, is inside or contains the bounding
         * box
         */
        [[nodiscard]] bool intersects( const Ray< dimension >& ray ) const;

        /*!
         * Return true if the line crosses, is inside or contains the bounding
         * box
         */
        [[nodiscard]] bool intersects(
            const InfiniteLine< dimension >& line ) const;

        /*!
         * Return true if the segment crosses, is inside or contains the
         * bounding box
         */
        [[nodiscard]] bool intersects(
            const Segment< dimension >& segment ) const;

        /*!
         * Returns true if the element is crossing, is inside (or is containing
         * the bbox in 2D)
         */
        template < index_t T = dimension >
        [[nodiscard]] std::enable_if_t< T == 2 || T == 3, bool > intersects(
            const Triangle< T >& triangle ) const;

        /*!
         * Returns true if the element is crossing, is inside, or is containing
         * the bbox
         */
        template < index_t T = dimension >
        [[nodiscard]] std::enable_if_t< T == 3, bool > intersects(
            const Tetrahedron& tetra ) const;

        /*!
         * Epsilon intersection methods are equivalent to intersects ones, but
         * considering an epsilon extension of the bbox
         */
        [[nodiscard]] bool epsilon_intersects(
            const BoundingBox< dimension >& bbox ) const;

        [[nodiscard]] bool epsilon_intersects(
            const Ray< dimension >& ray ) const;

        [[nodiscard]] bool epsilon_intersects(
            const InfiniteLine< dimension >& line ) const;

        [[nodiscard]] bool epsilon_intersects(
            const Segment< dimension >& segment ) const;

        template < index_t T = dimension >
        [[nodiscard]] std::enable_if_t< T == 2 || T == 3, bool >
            epsilon_intersects( const Triangle< T >& triangle ) const;

        template < index_t T = dimension >
        [[nodiscard]] std::enable_if_t< T == 3, bool > epsilon_intersects(
            const Tetrahedron& tetra ) const;

        /*!
         * Return the distance from the point to the bounding box: 0 if the
         * point is inside
         */
        [[nodiscard]] double signed_distance(
            const Point< dimension >& point ) const;

        [[nodiscard]] double squared_signed_distance(
            const Point< dimension >& point ) const;

        /*!
         * Return the corner with the smallest coordinates
         */
        [[nodiscard]] const Point< dimension >& min() const;

        /*!
         * Return the corner with the largest coordinates
         */
        [[nodiscard]] const Point< dimension >& max() const;

        /*!
         * Return the center of the bounding box
         */
        [[nodiscard]] Point< dimension > center() const;

        /*!
         * Return the vector from the min to the max corner
         */
        [[nodiscard]] Vector< dimension > diagonal() const;

        /*!
         * Return the axis and the length of the smallest side of the bounding
         * box
         */
        [[nodiscard]] std::tuple< local_index_t, double >
            smallest_length() const;

        /*!
         * Return the axis and the length of the largest side of the bounding
         * box
         */
        [[nodiscard]] std::tuple< local_index_t, double >
            largest_length() const;

        /*!
         * Return the length (1D), area (2D) or volume (3D) of the bounding box
         */
        [[nodiscard]] double n_volume() const;

        [[nodiscard]] std::string string() const;

    private:
        Point< dimension > min_;
        Point< dimension > max_;
    };
    ALIAS_1D_AND_2D_AND_3D( BoundingBox );
} // namespace geode
