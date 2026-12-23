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

#include <cmath>

#include <geode/basic/range.hpp>

#include <geode/geometry/point.hpp>

namespace geode
{
    namespace detail
    {
        /*!
         * Return true if no coordinate of the point is NaN or infinite
         */
        template < index_t dimension >
        [[nodiscard]] bool is_point_finite( const Point< dimension >& point )
        {
            for( const auto axis : LRange{ dimension } )
            {
                if( !std::isfinite( point.value( axis ) ) )
                {
                    return false;
                }
            }
            return true;
        }

        /*!
         * Return true if all the points are finite. The points can be reference
         * wrappers, as the vertices() of a Triangle or a Tetrahedron.
         */
        template < index_t dimension, typename Points >
        [[nodiscard]] bool are_points_finite( const Points& points )
        {
            for( const Point< dimension >& point : points )
            {
                if( !is_point_finite( point ) )
                {
                    return false;
                }
            }
            return true;
        }
    } // namespace detail
} // namespace geode
