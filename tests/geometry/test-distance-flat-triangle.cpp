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
#include <string>

#include <absl/strings/str_cat.h>

#include <geode/basic/range.hpp>

#include <geode/geometry/basic_objects/infinite_line.hpp>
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
 * Distances to long triangles with a small height. The triangles and the
 * queries are built from their closest points, which are then known up to the
 * rounding of the coordinates: the errors should stay at this level, far below
 * GLOBAL_EPSILON.
 */
namespace
{
    constexpr geode::index_t NB_TRIALS{ 2000 };

    struct Query
    {
        std::array< double, 2 > closest{ 0, 0 };
        // From the closest point, in the plane of the triangle
        std::array< double, 2 > displacement{ 0, 0 };
        double offset{ 0 };
    };

    /*
     * Query whose closest point is the barycenter, inside the triangle, inside
     * and close to an edge, on an edge or on a vertex
     */
    template < geode::index_t dimension >
    Query random_flat_query(
        const FlatTriangle< dimension >& flat, geode::index_t trial )
    {
        Query query;
        const auto corner_id =
            static_cast< geode::local_index_t >( random_int( 0, 2 ) );
        const auto next = ( corner_id + 1 ) % 3;
        const auto previous = ( corner_id + 2 ) % 3;
        std::array< double, 3 > lambdas{ 0, 0, 0 };
        switch( trial % 5 )
        {
            case 0:
                query.closest = flat.inside( { 1. / 3., 1. / 3., 1. / 3. } );
                break;
            case 1:
                query.closest = flat.inside( random_lambdas( 0 ) );
                break;
            case 2:
                lambdas[previous] = log_uniform( -9, -1 );
                lambdas[corner_id] =
                    uniform( 0, 1 ) * ( 1 - lambdas[previous] );
                lambdas[next] = 1 - lambdas[previous] - lambdas[corner_id];
                query.closest = flat.inside( lambdas );
                break;
            case 3: {
                lambdas[corner_id] = uniform( 0, 1 );
                lambdas[next] = 1 - lambdas[corner_id];
                query.closest = flat.inside( lambdas );
                const auto normal = flat.outward( corner_id );
                const auto distance = log_uniform( -9, 1 );
                query.displacement = { distance * normal[0],
                    distance * normal[1] };
                break;
            }
            default: {
                query.closest = flat.corner( corner_id );
                const auto normal0 = flat.outward( corner_id );
                const auto normal1 = flat.outward( previous );
                const auto distance0 = log_uniform( -9, 1 );
                const auto distance1 = log_uniform( -9, 1 );
                query.displacement = { distance0 * normal0[0]
                                           + distance1 * normal1[0],
                    distance0 * normal0[1] + distance1 * normal1[1] };
                break;
            }
        }
        if constexpr( dimension == 3 )
        {
            if( trial / 5 % 3 != 0 )
            {
                query.offset =
                    ( trial % 2 == 0 ? 1 : -1 ) * log_uniform( -9, 1 );
            }
        }
        return query;
    }

    template < geode::index_t dimension >
    void test_point_flat_triangle_distance( double length, double height )
    {
        for( const auto trial : geode::Range{ NB_TRIALS } )
        {
            const FlatTriangle< dimension > flat{ length, height, trial };
            const auto triangle = flat.triangle();
            const auto query = random_flat_query( flat, trial );
            const auto point =
                flat.point( { query.closest[0] + query.displacement[0],
                                query.closest[1] + query.displacement[1] },
                    query.offset );
            const auto displacement =
                std::hypot( query.displacement[0], query.displacement[1] );
            const auto expected_distance =
                std::hypot( displacement, query.offset );
            const auto rounding = flat.rounding();
            const auto context = absl::StrCat(
                " with query ", hex( point ), "and triangle ", flat.string() );
            // A point of the triangle at the smallest distance is the closest
            const auto check_output =
                [&flat, expected_distance, rounding, &context]( double distance,
                    const geode::Point< dimension >& closest,
                    const std::string& function ) {
                    const auto outside = flat.distance_outside( closest );
                    check( outside <= rounding,
                        absl::StrCat( "Closest point out of the triangle for ",
                            function ),
                        outside, context );
                    check(
                        std::fabs( distance - expected_distance ) <= rounding,
                        absl::StrCat( "Wrong distance for ", function ),
                        distance, " instead of ", expected_distance, context );
                };
            const auto [distance, closest] =
                geode::point_triangle_distance( point, triangle );
            check_output( distance, closest,
                absl::StrCat( "point_triangle_distance ", dimension, "D" ) );
            check( std::fabs( geode::point_point_distance( point, closest )
                              - distance )
                       <= rounding,
                "Distance not matching the closest point", distance, context );
            if constexpr( dimension == 3 )
            {
                const auto [signed_distance, signed_closest] =
                    geode::point_triangle_signed_distance( point, triangle );
                check_output( std::fabs( signed_distance ), signed_closest,
                    "point_triangle_signed_distance" );
                if( displacement == 0 && std::fabs( query.offset ) > rounding )
                {
                    check(
                        signed_distance * query.offset * flat.orientation() > 0,
                        "Wrong sign for point_triangle_signed_distance",
                        signed_distance, context );
                }
            }
        }
    }

    void test_crossing_flat_triangle( double length, double height )
    {
        const auto max_exponent = std::log10( length );
        for( const auto trial : geode::Range{ NB_TRIALS } )
        {
            const FlatTriangle< 3 > flat{ length, height, trial };
            const auto triangle = flat.triangle();
            const auto crossing = flat.inside( random_lambdas( 0.1 ) );
            const auto expected = flat.point( crossing );
            const auto direction = random_crossing_direction();
            const auto point_at = [&flat, &crossing, &direction](
                                      double abscissa ) {
                return flat.point( { crossing[0] + direction[0] * abscissa,
                                       crossing[1] + direction[1] * abscissa },
                    direction[2] * abscissa );
            };
            const auto start = point_at( -log_uniform( -1, max_exponent ) );
            const auto end = point_at( log_uniform( -1, max_exponent ) );
            // The coordinates of the crossing objects are rounded as well, and
            // moved along the triangle by their slope
            const auto tolerance = 10 * flat.rounding();
            const auto context = absl::StrCat( " with points ", hex( start ),
                "- ", hex( end ), "and triangle ", flat.string() );
            const auto check_crossing = [&expected, &tolerance, &context](
                                            const auto& output,
                                            const std::string& function ) {
                const auto& [distance, closest0, closest1] = output;
                check( distance <= tolerance
                           && geode::point_point_distance( closest0, expected )
                                  <= tolerance
                           && geode::point_point_distance( closest1, expected )
                                  <= tolerance,
                    absl::StrCat( "Wrong crossing for ", function ),
                    "distance ", distance, ", closest point errors ",
                    geode::point_point_distance( closest0, expected ), " and ",
                    geode::point_point_distance( closest1, expected ),
                    context );
            };
            const geode::Segment3D segment{ start, end };
            check_crossing( geode::line_triangle_distance(
                                geode::InfiniteLine3D{ segment }, triangle ),
                "line_triangle_distance" );
            check_crossing(
                geode::segment_triangle_distance( segment, triangle ),
                "segment_triangle_distance" );

            // Only the edge of the other triangle crosses this one
            const auto apex = flat.point( { crossing[0], 2 * length }, length );
            const geode::Triangle3D other{ start, end, apex };
            const auto distance = std::get< 0 >(
                geode::triangle_triangle_distance( triangle, other ) );
            check( distance <= tolerance,
                "Wrong crossing for triangle_triangle_distance", "distance ",
                distance, context );
        }
    }

    /*
     * The segment starts above the triangle and goes away from it
     */
    void test_segment_above_flat_triangle( double length, double height )
    {
        for( const auto trial : geode::Range{ NB_TRIALS } )
        {
            const FlatTriangle< 3 > flat{ length, height, trial };
            const auto closest = flat.inside( random_lambdas( 0.1 ) );
            const auto offset = log_uniform( -6, 1 );
            const auto direction = random_crossing_direction();
            const auto abscissa = uniform( 0.1, 10 );
            const auto start = flat.point( closest, offset );
            const auto end =
                flat.point( { closest[0] + direction[0] * abscissa,
                                closest[1] + direction[1] * abscissa },
                    offset + direction[2] * abscissa );
            const auto [distance, on_segment, on_triangle] =
                geode::segment_triangle_distance(
                    geode::Segment3D{ start, end }, flat.triangle() );
            const auto tolerance = 10 * flat.rounding();
            check( std::fabs( distance - offset ) <= tolerance
                       && geode::point_point_distance( on_segment, start )
                              <= tolerance
                       && flat.distance_outside( on_triangle ) <= tolerance,
                "Wrong segment_triangle_distance above the triangle",
                "distance ", distance, " instead of ", offset, " with points ",
                hex( start ), "- ", hex( end ), "and triangle ",
                flat.string() );
        }
    }

    void test_closest_point_in_axis_aligned_plane()
    {
        for( const auto trial : geode::Range{ NB_TRIALS } )
        {
            const auto axis =
                static_cast< geode::local_index_t >( random_int( 0, 2 ) );
            const auto plane = trial % 4 == 0 ? 0 : uniform( -10, 10 );
            auto vertices = random_triangle< 3 >( trial % 3 );
            for( auto& vertex : vertices )
            {
                vertex.set_value( axis, plane );
            }
            const geode::Triangle3D triangle{ vertices[0], vertices[1],
                vertices[2] };
            if( triangle.is_degenerated() )
            {
                continue;
            }
            const auto point = random_query( vertices, trial );
            const auto context = absl::StrCat( " with query ", hex( point ),
                "and triangle ", hex( vertices[0] ), "- ", hex( vertices[1] ),
                "- ", hex( vertices[2] ) );
            const auto closest = std::get< 1 >(
                geode::point_triangle_distance( point, triangle ) );
            check( closest.value( axis ) == plane,
                "Closest point out of the plane of the triangle",
                closest.value( axis ), " instead of ", plane, context );
        }
    }

    /*
     * The triangle crosses the first axis, its other coordinates are at least
     * 2: the ones of the crossing point should be rounded likewise
     */
    void test_closest_point_rounding()
    {
        for( const auto trial : geode::Range{ NB_TRIALS } )
        {
            const auto angle = uniform( 0, 2 * M_PI );
            std::array< geode::Point3D, 3 > vertices;
            bool far_from_axes{ true };
            for( const auto vertex : geode::LRange{ 3 } )
            {
                const auto vertex_angle =
                    angle + vertex * 2 * M_PI / 3 + uniform( -0.3, 0.3 );
                const auto radius = uniform( 5, 8 );
                vertices[vertex] = geode::Point3D{ { uniform( -5, 5 ),
                    radius * std::cos( vertex_angle ),
                    radius * std::sin( vertex_angle ) } };
                for( const auto axis : geode::LRange{ 1, 3 } )
                {
                    far_from_axes =
                        far_from_axes
                        && std::fabs( vertices[vertex].value( axis ) ) >= 2;
                }
            }
            if( !far_from_axes )
            {
                continue;
            }
            const geode::Triangle3D triangle{ vertices[0], vertices[1],
                vertices[2] };
            const geode::Point3D start{ { -20, 0, 0 } };
            const geode::Point3D end{ { 20, 0, 0 } };
            const auto intersection = geode::segment_triangle_intersection(
                geode::Segment3D{ start, end }, triangle );
            const auto context =
                absl::StrCat( " with triangle ", hex( vertices[0] ), "- ",
                    hex( vertices[1] ), "- ", hex( vertices[2] ) );
            check( intersection.has_intersection(), "No crossing of the axis",
                "trial ", trial, context );
            if( !intersection.has_intersection() )
            {
                continue;
            }
            const auto& on_triangle = intersection.correctness->second.second;
            for( const auto axis : geode::LRange{ 1, 3 } )
            {
                const auto value = on_triangle.value( axis );
                check( ( 1 + value ) - 1 == value,
                    "Crossing point below the rounding of the triangle", value,
                    context );
            }
        }
    }
} // namespace

void test()
{
    // Exact predicates need the library initialization
    geode::OpenGeodeGeometryLibrary::initialize();
    test_closest_point_in_axis_aligned_plane();
    test_closest_point_rounding();
    for( const auto length : { 1e2, 1e3, 1e4, 1e5 } )
    {
        for( const auto height : { 2 * geode::GLOBAL_EPSILON,
                 10 * geode::GLOBAL_EPSILON, 100 * geode::GLOBAL_EPSILON,
                 1000 * geode::GLOBAL_EPSILON, 1e-3 * length, length / 2 } )
        {
            current_mode =
                absl::StrCat( " (length ", length, ", height ", height, ")" );
            test_point_flat_triangle_distance< 2 >( length, height );
            test_point_flat_triangle_distance< 3 >( length, height );
            test_crossing_flat_triangle( length, height );
            test_segment_above_flat_triangle( length, height );
        }
    }
    report_issues( "Flat triangle distance" );
}

OPENGEODE_TEST( "distance-flat-triangle" )
