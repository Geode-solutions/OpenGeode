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

#include <array>
#include <limits>
#include <string_view>
#include <tuple>

#include <geode/basic/range.hpp>

#include <geode/geometry/basic_objects/tetrahedron.hpp>
#include <geode/geometry/basic_objects/triangle.hpp>
#include <geode/geometry/detail/finite_points.hpp>
#include <geode/geometry/point.hpp>

#include <geode/tests/common.hpp>

namespace
{
    constexpr auto INF = std::numeric_limits< double >::infinity();
    constexpr auto NOT_A_NUMBER = std::numeric_limits< double >::quiet_NaN();

    template < geode::index_t dimension >
    geode::Point< dimension > create_finite_point()
    {
        geode::Point< dimension > point;
        for( const auto axis : geode::LRange{ dimension } )
        {
            point.set_value( axis, 1.5 + axis );
        }
        return point;
    }

    template < geode::index_t dimension >
    void test_point()
    {
        const auto finite_point = create_finite_point< dimension >();
        geode::OpenGeodeGeometryException::test(
            geode::detail::is_point_finite( finite_point ), "[", dimension,
            "D] Point should be finite" );
        for( const auto axis : geode::LRange{ dimension } )
        {
            for( const auto value : { NOT_A_NUMBER, INF, -INF } )
            {
                auto point = finite_point;
                point.set_value( axis, value );
                geode::OpenGeodeGeometryException::test(
                    !geode::detail::is_point_finite( point ), "[", dimension,
                    "D] Point with ", value, " in coordinate ", axis,
                    " should not be finite" );
            }
            auto largest = finite_point;
            largest.set_value( axis, std::numeric_limits< double >::max() );
            geode::OpenGeodeGeometryException::test(
                geode::detail::is_point_finite( largest ), "[", dimension,
                "D] Point with the largest double should be finite" );
        }
    }

    template < geode::index_t dimension, typename Element, typename Points >
    void test_element( const Points& points, std::string_view name )
    {
        geode::OpenGeodeGeometryException::test(
            geode::detail::are_points_finite< dimension >( points ), name,
            ": points should be finite" );
        geode::OpenGeodeGeometryException::test(
            geode::detail::are_points_finite< dimension >(
                std::make_from_tuple< Element >( points ).vertices() ),
            name, ": vertices should be finite" );
        for( const auto vertex : geode::Indices{ points } )
        {
            for( const auto value : { NOT_A_NUMBER, INF, -INF } )
            {
                auto wrong_points = points;
                wrong_points[vertex].set_value( dimension - 1, value );
                geode::OpenGeodeGeometryException::test(
                    !geode::detail::are_points_finite< dimension >(
                        wrong_points ),
                    name, ": points with ", value, " in point ", vertex,
                    " should not be finite" );
                const auto element =
                    std::make_from_tuple< Element >( wrong_points );
                geode::OpenGeodeGeometryException::test(
                    !geode::detail::are_points_finite< dimension >(
                        element.vertices() ),
                    name, ": vertices with ", value, " in vertex ", vertex,
                    " should not be finite" );
            }
        }
    }
} // namespace

void test()
{
    test_point< 1 >();
    test_point< 2 >();
    test_point< 3 >();
    const std::array< geode::Point2D, 3 > triangle2D{ geode::Point2D{
                                                          { 0, 0 } },
        geode::Point2D{ { 1, 0 } }, geode::Point2D{ { 0, 1 } } };
    test_element< 2, geode::Triangle2D >( triangle2D, "Triangle2D" );
    const std::array< geode::Point3D, 3 > triangle3D{ geode::Point3D{
                                                          { 0, 0, 0 } },
        geode::Point3D{ { 1, 0, 0 } }, geode::Point3D{ { 0, 1, 0 } } };
    test_element< 3, geode::Triangle3D >( triangle3D, "Triangle3D" );
    const std::array< geode::Point3D, 4 > tetrahedron{
        geode::Point3D{ { 0, 0, 0 } }, geode::Point3D{ { 1, 0, 0 } },
        geode::Point3D{ { 0, 1, 0 } }, geode::Point3D{ { 0, 0, 1 } }
    };
    test_element< 3, geode::Tetrahedron >( tetrahedron, "Tetrahedron" );
}

OPENGEODE_TEST( "finite-points" )
