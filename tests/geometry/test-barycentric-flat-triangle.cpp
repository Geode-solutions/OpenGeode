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

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <string>

#include <absl/strings/str_cat.h>

#include <geode/basic/range.hpp>

#include <geode/geometry/barycentric_coordinates.hpp>
#include <geode/geometry/basic_objects/triangle.hpp>
#include <geode/geometry/distance.hpp>
#include <geode/geometry/point.hpp>

#include <geode/tests/common.hpp>

#include "brute-force.hpp"
#include "flat-triangle.hpp"
#include "random-geometry.hpp"

/*
 * Barycentric coordinates in long triangles with a small height. The rounding
 * of the coordinates of the vertices is not negligible compared to the height:
 * the barycentric coordinates have the corresponding error, but they should
 * give back the point.
 */
namespace
{
    constexpr geode::index_t NB_TRIALS{ 2000 };

    /*
     * Barycentric coordinates of a point of the plane, given in the frame of
     * the triangle, in the order of the corners
     */
    template < geode::index_t dimension >
    std::array< double, 3 > corner_lambdas(
        const FlatTriangle< dimension >& flat,
        const std::array< double, 2 >& coordinates )
    {
        const auto& end = flat.corner( 1 );
        const auto& apex = flat.corner( 2 );
        const auto lambda2 = coordinates[1] / apex[1];
        const auto lambda1 = ( coordinates[0] - lambda2 * apex[0] ) / end[0];
        return { 1 - lambda1 - lambda2, lambda1, lambda2 };
    }

    template < geode::index_t dimension >
    void check_lambdas( const std::array< double, 3 >& lambdas,
        const FlatTriangle< dimension >& flat,
        const std::array< double, 2 >& coordinates,
        double length,
        double height,
        const std::string& function,
        const std::string& context )
    {
        const auto triangle = flat.triangle();
        const auto& vertices = triangle.vertices();
        const auto expected = corner_lambdas( flat, coordinates );
        const geode::Point< dimension >& origin = vertices[0];
        auto rebuilt = origin;
        double max_error{ 0 };
        for( const auto vertex : geode::LRange{ 3 } )
        {
            const geode::Point< dimension >& point = vertices[vertex];
            rebuilt += ( point - origin ) * lambdas[vertex];
            for( const auto corner_id : geode::LRange{ 3 } )
            {
                if( point == flat.point( flat.corner( corner_id ) ) )
                {
                    max_error = std::max( max_error,
                        std::fabs( lambdas[vertex] - expected[corner_id] ) );
                }
            }
        }
        // Rounding of the directions of the edges, amplified by the smallest
        // angle used between them
        const auto tolerance = length * std::numeric_limits< double >::epsilon()
                               / geode::GLOBAL_ANGULAR_EPSILON;
        const auto gap =
            geode::point_point_distance( rebuilt, flat.point( coordinates ) );
        check( gap <= tolerance,
            absl::StrCat( "Point not given back by ", function ), "gap ", gap,
            context );
        check( max_error <= 4 * flat.rounding() / height + tolerance / length,
            absl::StrCat( "Wrong coordinates for ", function ), "error ",
            max_error, context );
        check( std::fabs( lambdas[0] + lambdas[1] + lambdas[2] - 1 )
                   <= 16 * std::numeric_limits< double >::epsilon(),
            absl::StrCat( "Wrong sum of coordinates for ", function ),
            context );
    }

    template < geode::index_t dimension >
    void test_triangle_barycentric_coordinates( double length, double height )
    {
        for( const auto trial : geode::Range{ NB_TRIALS } )
        {
            const FlatTriangle< dimension > flat{ length, height, trial };
            // Inside, on an edge, on a vertex or around the triangle
            std::array< double, 2 > coordinates;
            const auto corner_id =
                static_cast< geode::local_index_t >( random_int( 0, 2 ) );
            switch( trial % 5 )
            {
                case 0:
                    coordinates = { uniform( -0.5, 1.5 ) * length,
                        uniform( -1, 2 ) * height };
                    break;
                case 1:
                    coordinates = flat.corner( corner_id );
                    break;
                case 2: {
                    std::array< double, 3 > lambdas{ 0, 0, 0 };
                    lambdas[corner_id] = uniform( 0, 1 );
                    lambdas[( corner_id + 1 ) % 3] = 1 - lambdas[corner_id];
                    coordinates = flat.inside( lambdas );
                    break;
                }
                default:
                    coordinates = flat.inside( random_lambdas( 0 ) );
                    break;
            }
            // The points out of the plane are projected on it
            const auto offset = dimension == 3 && trial / 5 % 2 == 1
                                    ? uniform( -1, 1 ) * height
                                    : 0;
            const auto point = flat.point( coordinates, offset );
            const auto triangle = flat.triangle();
            const auto context = absl::StrCat(
                " with query ", hex( point ), "and triangle ", flat.string() );
            check_lambdas(
                geode::triangle_barycentric_coordinates( point, triangle ),
                flat, coordinates, length, height,
                absl::StrCat(
                    "triangle_barycentric_coordinates ", dimension, "D" ),
                context );
            check_lambdas(
                geode::safe_triangle_barycentric_coordinates( point, triangle ),
                flat, coordinates, length, height,
                absl::StrCat(
                    "safe_triangle_barycentric_coordinates ", dimension, "D" ),
                context );
        }
    }
} // namespace

void test()
{
    for( const auto length : { 1e2, 1e3, 1e4, 1e5 } )
    {
        for( const auto height : { 2 * geode::GLOBAL_EPSILON,
                 10 * geode::GLOBAL_EPSILON, 100 * geode::GLOBAL_EPSILON,
                 1000 * geode::GLOBAL_EPSILON, 1e-3 * length, length / 2 } )
        {
            current_mode =
                absl::StrCat( " (length ", length, ", height ", height, ")" );
            test_triangle_barycentric_coordinates< 2 >( length, height );
            test_triangle_barycentric_coordinates< 3 >( length, height );
        }
    }
    report_issues( "Flat triangle barycentric coordinates" );
}

OPENGEODE_TEST( "barycentric-flat-triangle" )
