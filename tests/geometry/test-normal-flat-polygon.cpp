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
#include <functional>
#include <limits>
#include <string>
#include <vector>

#include <absl/strings/str_cat.h>

#include <geode/basic/range.hpp>

#include <geode/geometry/basic_objects/polygon.hpp>
#include <geode/geometry/point.hpp>
#include <geode/geometry/vector.hpp>

#include <geode/tests/common.hpp>

#include "brute-force.hpp"
#include "flat-triangle.hpp"
#include "random-geometry.hpp"

/*
 * Normal of long polygons with a small height. The vertices are given in the
 * frame of the polygon, where the vector area is computed without cancellation.
 */
namespace
{
    constexpr geode::index_t NB_TRIALS{ 2000 };

    // Along the length, along the height and out of the plane
    using LocalPoint = std::array< double, 3 >;

    double random_abscissa( geode::index_t trial )
    {
        return trial % 4 == 0 ? log_uniform( -9, -2 ) : uniform( 0.05, 0.95 );
    }

    /*
     * Simple polygon, often concave: an edge of the given length and a chain
     * over it, from its end to its origin
     */
    std::vector< LocalPoint > random_local_polygon( double length,
        double height,
        double warping,
        geode::index_t nb_vertices,
        geode::index_t trial )
    {
        std::vector< double > abscissas( nb_vertices - 2 );
        for( auto& abscissa : abscissas )
        {
            abscissa = random_abscissa( trial );
        }
        std::sort( abscissas.begin(), abscissas.end(), std::greater<>{} );
        std::vector< LocalPoint > result{ { 0, 0, 0 }, { length, 0, 0 } };
        for( const auto abscissa : abscissas )
        {
            const auto ordinate =
                nb_vertices == 3 ? height : height * uniform( 0.2, 1 );
            result.push_back(
                { length * abscissa, ordinate, warping * uniform( -1, 1 ) } );
        }
        // Any first vertex, in both orientations
        std::rotate( result.begin(), result.begin() + trial % nb_vertices,
            result.end() );
        if( trial / nb_vertices % 2 == 1 )
        {
            std::reverse( result.begin(), result.end() );
        }
        return result;
    }

    /*
     * Twice the vector area
     */
    geode::Vector3D local_area( const std::vector< LocalPoint >& vertices )
    {
        geode::Vector3D result;
        for( const auto v : geode::Indices{ vertices } )
        {
            const auto next = v + 1 == vertices.size() ? 0 : v + 1;
            result += geode::Vector3D{ vertices[v] }.cross(
                geode::Vector3D{ vertices[next] } );
        }
        return result;
    }

    void test_polygon_normal( double length,
        double height,
        double warping,
        geode::index_t nb_vertices )
    {
        // Rounding of the vector area, amplified by the smallest ratio between
        // the area and the squared length for which it is used directly
        const auto tolerance = length * std::numeric_limits< double >::epsilon()
                               / geode::GLOBAL_ANGULAR_EPSILON;
        for( const auto trial : geode::Range{ NB_TRIALS } )
        {
            const FlatTriangle< 3 > frame{ length, height, trial };
            const auto local = random_local_polygon(
                length, height, warping, nb_vertices, trial );
            std::vector< geode::Point3D > points;
            std::string context{ " with polygon " };
            for( const auto& vertex : local )
            {
                points.push_back(
                    frame.point( { vertex[0], vertex[1] }, vertex[2] ) );
                absl::StrAppend( &context, hex( points.back() ), "- " );
            }
            const auto normal =
                geode::OwnerPolygon3D{ std::move( points ) }.normal();
            const auto area = local_area( local );
            if( !normal )
            {
                // The mean height has the same limit as the one of a triangle
                check( area.length() <= 1.01 * geode::GLOBAL_EPSILON * length,
                    "Missing polygon normal", context );
                continue;
            }
            const auto expected = area.normalize();
            // An error moves the plane of the polygon by its product with the
            // extent of the polygon in this direction
            const std::array< double, 3 > extents{ length, height + warping,
                height + warping };
            for( const auto axis : geode::LRange{ 3 } )
            {
                const auto gap = std::fabs( normal->dot( frame.axis( axis ) )
                                            - expected.value( axis ) )
                                 * extents[axis];
                check( gap <= tolerance, "Wrong polygon normal", "gap ", gap,
                    " along axis ", axis, context );
            }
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
            for( const auto nb_vertices : { 3, 4, 7 } )
            {
                for( const auto warping : { 0., height / 2 } )
                {
                    current_mode = absl::StrCat( " (length ", length,
                        ", height ", height, ", warping ", warping, ", ",
                        nb_vertices, " vertices)" );
                    test_polygon_normal( length, height, warping, nb_vertices );
                }
            }
        }
    }
    report_issues( "Flat polygon normal" );
}

OPENGEODE_TEST( "normal-flat-polygon" )
