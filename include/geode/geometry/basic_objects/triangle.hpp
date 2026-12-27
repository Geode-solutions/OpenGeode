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

#include <geode/basic/cached_value.hpp>

#include <geode/geometry/common.hpp>
#include <geode/geometry/vector.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( BoundingBox );
    FORWARD_DECLARATION_DIMENSION_CLASS( OwnerTriangle );
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    class OwnerPlane;
    class Plane;

    template < index_t dimension >
    using RefPoint = std::reference_wrapper< const Point< dimension > >;
    ALIAS_2D_AND_3D( RefPoint );
} // namespace geode

namespace geode
{
    namespace internal
    {
        struct PivotNormalResult
        {
            geode::local_index_t pivot{ geode::NO_LID };
            geode::Vector3D normal{ { 0, 0, 0 } };
            std::array< double, 3 > lengths;
        };

        // Pivot and normal cache, only meaningful (and stored) in 3D
        template < index_t dimension >
        class TrianglePivotCache
        {
        };

        template <>
        class TrianglePivotCache< 3 >
        {
        protected:
            CachedValue< std::optional< PivotNormalResult > > pivot_and_normal_;
        };
    } // namespace internal

    template < typename PointType, index_t dimension >
    class GenericTriangle : private internal::TrianglePivotCache< dimension >
    {
    public:
        static constexpr auto dim = dimension;

        GenericTriangle(
            PointType point0, PointType point1, PointType point2 ) noexcept;

        GenericTriangle(
            const GenericTriangle< PointType, dimension >& other ) noexcept;
        GenericTriangle< PointType, dimension >& operator=(
            const GenericTriangle< PointType, dimension >& other ) noexcept;
        GenericTriangle(
            GenericTriangle< PointType, dimension >&& other ) noexcept;
        GenericTriangle< PointType, dimension >& operator=(
            GenericTriangle< PointType, dimension >&& other ) noexcept;

        /*!
         * Return the centroid of the triangle (mean of its vertices)
         */
        [[nodiscard]] Point< dimension > barycenter() const;
        /*!
         * Return the normal of the triangle, or std::nullopt if it is
         * degenerated
         */
        template < index_t T = dimension >
        [[nodiscard]]
        std::enable_if_t< T == 3, std::optional< Vector3D > > normal() const;
        /*!
         * Return the supporting plane of the triangle, or std::nullopt if it is
         * degenerated
         */
        template < index_t T = dimension >
        [[nodiscard]]
        std::enable_if_t< T == 3, std::optional< Plane > > plane() const;
        template < index_t T = dimension >
        [[nodiscard]]
        std::enable_if_t< T == 3, std::optional< OwnerPlane > >
            owner_plane() const;
        template < index_t T = dimension >
        [[nodiscard]]
        std::enable_if_t< T == 3, std::optional< local_index_t > >
            pivot() const;
        template < index_t T = dimension >
        [[nodiscard]] std::enable_if_t< T == 3,
            std::optional< std::pair< local_index_t, Vector3D > > >
            pivot_and_normal() const;
        void set_point( local_index_t vertex, PointType point );
        [[nodiscard]] const std::array< PointType, 3 >& vertices() const;
        /*!
         * Return the bounding box of the triangle
         */
        [[nodiscard]] BoundingBox< dimension > bounding_box() const;
        /*!
         * Return the index of the longest edge (edge i goes from vertex i to
         * vertex i+1), or NO_LID if the triangle is reduced to a point
         */
        [[nodiscard]] local_index_t longest_edge_index() const;
        /*!
         * Return the index of the smallest edge (edge i goes from vertex i to
         * vertex i+1)
         */
        [[nodiscard]] local_index_t smallest_edge_index() const;
        /*!
         * Return the smallest height of the triangle: the distance from the
         * vertex opposite to the longest edge to this edge, 0 if the triangle
         * is reduced to a point
         */
        [[nodiscard]] double minimum_height() const;
        /*!
         * Return true if the smallest height of the triangle is below the
         * global epsilon
         *
         * That is, all its vertices lie in a strip (thick line) of thickness
         * GLOBAL_EPSILON.
         */
        [[nodiscard]] bool is_degenerated() const;
        [[nodiscard]] std::string string() const;

    private:
        std::array< PointType, 3 > vertices_;
    };

    template < index_t dimension >
    class OwnerTriangle
        : public GenericTriangle< Point< dimension >, dimension >
    {
        using Base = GenericTriangle< Point< dimension >, dimension >;

    public:
        explicit OwnerTriangle( Point< dimension > point0,
            Point< dimension > point1,
            Point< dimension > point2 ) noexcept;

        OwnerTriangle( const OwnerTriangle< dimension >& other ) noexcept;
        OwnerTriangle< dimension >& operator=(
            const OwnerTriangle< dimension >& other ) noexcept;
        OwnerTriangle( OwnerTriangle< dimension >&& other ) noexcept;
        OwnerTriangle< dimension >& operator=(
            OwnerTriangle< dimension >&& other ) noexcept;
    };
    ALIAS_2D_AND_3D( OwnerTriangle );
    /*!
     * Triangle defined by its three vertices
     */
    template < index_t dimension >
    class Triangle : public GenericTriangle< RefPoint< dimension >, dimension >
    {
        using Base = GenericTriangle< RefPoint< dimension >, dimension >;

    public:
        /*!
         * Build a triangle from its three vertices.
         */
        Triangle( const Point< dimension >& point0,
            const Point< dimension >& point1,
            const Point< dimension >& point2 ) noexcept;

        Triangle( const Triangle< dimension >& other ) noexcept;
        Triangle( const OwnerTriangle< dimension >& other ) noexcept;
        Triangle< dimension >& operator=(
            const Triangle< dimension >& other ) noexcept;
        Triangle( Triangle< dimension >&& other ) noexcept;
        Triangle< dimension >& operator=(
            Triangle< dimension >&& other ) noexcept;
    };
    ALIAS_2D_AND_3D( Triangle );
} // namespace geode
