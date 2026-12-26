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
#include <cmath>
#include <limits>

#include <absl/strings/str_cat.h>

#include <geode/basic/range.hpp>

#include <geode/geometry/basic_objects/segment.hpp>
#include <geode/geometry/basic_objects/triangle.hpp>
#include <geode/geometry/common.hpp>
#include <geode/geometry/distance.hpp>
#include <geode/geometry/intersection.hpp>
#include <geode/geometry/point.hpp>
#include <geode/geometry/vector.hpp>

#include <geode/tests/common.hpp>

#include "brute-force.hpp"
#include "flat-triangle.hpp"
#include "random-geometry.hpp"

/*
 * Normal of long triangles with a small height, and intersections relying on
 * it: a small tilt along the longest edge moves the plane of the triangle by
 * more than GLOBAL_EPSILON at its end.
 */
namespace
{
    constexpr geode::index_t NB_TRIALS{ 2000 };

    /*
     * Tilt of the normal along the triangle: rounding of the directions of the
     * edges, amplified by the smallest angle used between them
     */
    double normal_tolerance( double length )
    {
        return length * std::numeric_limits< double >::epsilon()
               / geode::GLOBAL_ANGULAR_EPSILON;
    }

    void test_normal( double length, double height )
    {
        const auto tolerance = normal_tolerance( length );
        for( const auto trial : geode::Range{ NB_TRIALS } )
        {
            const FlatTriangle< 3 > flat{ length, height, trial };
            const auto triangle = flat.triangle();
            const auto normal = triangle.normal();
            check( normal.has_value(), "Missing normal", flat.string() );
            if( !normal )
            {
                continue;
            }
            const auto& vertices = triangle.vertices();
            for( const auto vertex : geode::LRange{ 3 } )
            {
                const geode::Vector3D edge{ vertices[vertex],
                    vertices[vertex == 2 ? 0 : vertex + 1] };
                const auto gap = std::fabs( normal->dot( edge ) );
                check( gap <= tolerance,
                    "Normal not orthogonal to the triangle", "gap ", gap,
                    " with triangle ", flat.string() );
            }
            const geode::Vector3D expected{ flat.point( { 0, 0 } ),
                flat.point( { 0, 0 }, flat.orientation() ) };
            check( normal->dot( expected ) > 0, "Wrong side of the normal",
                flat.string() );
            check( std::fabs( normal->length() - 1 )
                       <= 4 * std::numeric_limits< double >::epsilon(),
                "Normal without unit length", normal->length(),
                " with triangle ", flat.string() );
        }
    }

    void test_segment_intersection( double length, double height )
    {
        // The normal error is amplified by the slope of the segment
        const auto tolerance = 10 * normal_tolerance( length );
        const auto max_exponent = std::log10( length );
        for( const auto trial : geode::Range{ NB_TRIALS } )
        {
            const FlatTriangle< 3 > flat{ length, height, trial };
            const auto crossing = flat.inside( random_lambdas( 0.1 ) );
            const auto direction = random_crossing_direction();
            const auto point_at = [&flat, &crossing, &direction](
                                      double abscissa ) {
                return flat.point( { crossing[0] + direction[0] * abscissa,
                                       crossing[1] + direction[1] * abscissa },
                    direction[2] * abscissa );
            };
            const auto start = point_at( -log_uniform( -1, max_exponent ) );
            const auto end = point_at( log_uniform( -1, max_exponent ) );
            const auto intersection = geode::segment_triangle_intersection(
                geode::Segment3D{ start, end }, flat.triangle() );
            const auto context = absl::StrCat( " with points ", hex( start ),
                "- ", hex( end ), "and triangle ", flat.string() );
            check( intersection.has_intersection(),
                "Missed segment_triangle_intersection", context );
            if( !intersection.has_intersection() )
            {
                continue;
            }
            const auto error = geode::point_point_distance(
                intersection.result.value(), flat.point( crossing ) );
            check( error <= tolerance, "Wrong segment_triangle_intersection",
                "error ", error, context );
        }
    }
} // namespace

void test()
{
    // Exact predicates need the library initialization
    geode::OpenGeodeGeometryLibrary::initialize();
    for( const auto length : { 1e2, 1e3, 1e4, 1e5 } )
    {
        for( const auto height :
            { 1.01 * geode::GLOBAL_EPSILON, 2 * geode::GLOBAL_EPSILON,
                10 * geode::GLOBAL_EPSILON, 100 * geode::GLOBAL_EPSILON,
                1000 * geode::GLOBAL_EPSILON, 1e-3 * length, length / 2 } )
        {
            current_mode =
                absl::StrCat( " (length ", length, ", height ", height, ")" );
            test_normal( length, height );
            test_segment_intersection( length, height );
        }
    }
    report_issues( "Flat triangle normal" );
}

OPENGEODE_TEST( "normal-flat-triangle" )
