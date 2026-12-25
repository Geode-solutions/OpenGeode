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

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <string>

#include <absl/strings/str_cat.h>

#include <geode/basic/range.hpp>

#include <geode/geometry/basic_objects/triangle.hpp>
#include <geode/geometry/point.hpp>
#include <geode/geometry/vector.hpp>

#include "brute-force.hpp"
#include "random-geometry.hpp"

/*
 * Random long triangles with a small height, built in a known frame
 */
namespace
{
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

        /*
         * Unit direction of the length, of the height or out of the plane
         */
        [[nodiscard]] const geode::Vector< dimension >& axis(
            geode::local_index_t axis_id ) const
        {
            return axes_[axis_id];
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

    inline std::array< double, 3 > random_lambdas( double min )
    {
        const auto first = uniform( min, 1 - 2 * min );
        const auto second = uniform( min, 1 - min - first );
        return { first, second, 1 - first - second };
    }

    /*
     * Direction going through the plane of the triangle, away from tangency
     */
    inline std::array< double, 3 > random_crossing_direction()
    {
        const auto along = uniform( -1, 1 );
        const auto across = uniform( -1, 1 );
        const auto offset = uniform( 0.2, 1 );
        const auto norm = std::hypot( along, across, offset );
        return { along / norm, across / norm, offset / norm };
    }
} // namespace
