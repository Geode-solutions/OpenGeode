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

#include <geode/geometry/basic_objects/infinite_line.hpp>
#include <geode/geometry/basic_objects/segment.hpp>
#include <geode/geometry/basic_objects/triangle.hpp>
#include <geode/geometry/common.hpp>
#include <geode/geometry/distance.hpp>
#include <geode/geometry/point.hpp>
#include <geode/geometry/vector.hpp>

#include <geode/tests/common.hpp>

#include "brute-force.hpp"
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

    /*
     * Triangle with vertices (0, 0), (length, 0) and (apex, height) in a
     * random orthonormal frame
     */
    template < geode::index_t dimension >
    class FlatTriangle
    {
    public:
        using Coordinates = std::array< double, 2 >;

        FlatTriangle( double length, double height, geode::index_t trial )
            : length_{ length },
              origin_{ random_point< dimension >( length ) },
              axes_( random_axes() ),
              corners_{ { { 0, 0 }, { length, 0 },
                  { length * random_apex( trial ), height } } }
        {
            const geode::local_index_t first = trial % 3;
            const auto reversed = trial / 3 % 2 == 1;
            for( const auto vertex : geode::LRange{ 3 } )
            {
                const auto shift = reversed ? 3 - vertex : vertex;
                vertices_[vertex] = point( corners_[( first + shift ) % 3] );
            }
            orientation_ = reversed ? -1 : 1;
        }

        [[nodiscard]] geode::Triangle< dimension > triangle() const
        {
            return { vertices_[0], vertices_[1], vertices_[2] };
        }

        [[nodiscard]] geode::Point< dimension > point(
            const Coordinates& coordinates, double offset = 0 ) const
        {
            auto result =
                origin_ + axes_[0] * coordinates[0] + axes_[1] * coordinates[1];
            if constexpr( dimension == 3 )
            {
                result = result + axes_[2] * offset;
            }
            return result;
        }

        [[nodiscard]] const Coordinates& corner(
            geode::local_index_t corner_id ) const
        {
            return corners_[corner_id];
        }

        [[nodiscard]] Coordinates inside(
            const std::array< double, 3 >& lambdas ) const
        {
            Coordinates result{ 0, 0 };
            for( const auto corner_id : geode::LRange{ 3 } )
            {
                for( const auto axis : geode::LRange{ 2 } )
                {
                    result[axis] +=
                        lambdas[corner_id] * corners_[corner_id][axis];
                }
            }
            return result;
        }

        /*
         * Unit outward normal, in the plane of the triangle, of the edge from
         * the given corner to the next one
         */
        [[nodiscard]] Coordinates outward(
            geode::local_index_t corner_id ) const
        {
            const auto& start = corners_[corner_id];
            const auto& end = corners_[( corner_id + 1 ) % 3];
            const auto along = end[0] - start[0];
            const auto across = end[1] - start[1];
            const auto edge_length = std::hypot( along, across );
            return { across / edge_length, -along / edge_length };
        }

        /*
         * How far the point is from the triangle: largest distance out of its
         * edges or out of its plane
         */
        [[nodiscard]] double distance_outside(
            const geode::Point< dimension >& tested ) const
        {
            const geode::Vector< dimension > from_origin{ origin_, tested };
            const auto along = from_origin.dot( axes_[0] );
            const auto across = from_origin.dot( axes_[1] );
            double result{ 0 };
            if constexpr( dimension == 3 )
            {
                result = std::fabs( from_origin.dot( axes_[2] ) );
            }
            for( const auto corner_id : geode::LRange{ 3 } )
            {
                const auto normal = outward( corner_id );
                result = std::max( result,
                    ( along - corners_[corner_id][0] ) * normal[0]
                        + ( across - corners_[corner_id][1] ) * normal[1] );
            }
            return result;
        }

        /*
         * Rounding error of the coordinates
         */
        [[nodiscard]] double rounding() const
        {
            return 32 * std::numeric_limits< double >::epsilon() * length_;
        }

        [[nodiscard]] double orientation() const
        {
            return orientation_;
        }

        [[nodiscard]] std::string string() const
        {
            return absl::StrCat( hex( vertices_[0] ), "- ", hex( vertices_[1] ),
                "- ", hex( vertices_[2] ) );
        }

    private:
        static double random_apex( geode::index_t trial )
        {
            return trial % 4 == 0 ? log_uniform( -9, -2 )
                                  : uniform( 0.05, 0.95 );
        }

        static std::array< geode::Vector< dimension >, dimension > random_axes()
        {
            const auto first = random_direction< dimension >();
            if constexpr( dimension == 2 )
            {
                return { first, geode::Vector2D{
                                    { -first.value( 1 ), first.value( 0 ) } } };
            }
            else
            {
                const auto others = plane_axes( first );
                return { first, others[0], others[1] };
            }
        }

    private:
        double length_;
        geode::Point< dimension > origin_;
        std::array< geode::Vector< dimension >, dimension > axes_;
        std::array< Coordinates, 3 > corners_;
        std::array< geode::Point< dimension >, 3 > vertices_;
        double orientation_{ 1 };
    };

    std::array< double, 3 > random_lambdas( double min )
    {
        const auto first = uniform( min, 1 - 2 * min );
        const auto second = uniform( min, 1 - min - first );
        return { first, second, 1 - first - second };
    }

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

    /*
     * Direction going through the plane of the triangle, away from tangency
     */
    std::array< double, 3 > random_crossing_direction()
    {
        const auto along = uniform( -1, 1 );
        const auto across = uniform( -1, 1 );
        const auto offset = uniform( 0.2, 1 );
        const auto norm = std::hypot( along, across, offset );
        return { along / norm, across / norm, offset / norm };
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
} // namespace

void test()
{
    // Exact predicates need the library initialization
    geode::OpenGeodeGeometryLibrary::initialize();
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
