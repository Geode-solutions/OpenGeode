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

#include <geode/basic/range.hpp>

#include <geode/geometry/basic_objects/triangle.hpp>
#include <geode/geometry/common.hpp>
#include <geode/geometry/point.hpp>
#include <geode/geometry/vector.hpp>

namespace geode
{
    namespace internal
    {
        /*
         * Orthogonal axes in the plane of a triangle: its longest edge, from
         * its origin to its end, and its height, from this edge to the apex.
         * Computing with two edges is not accurate enough: they are nearly
         * parallel in a long flat triangle, and the rounding of their dot and
         * cross products exceeds the height.
         * To avoid divisions, the height and the abscissas along the edge are
         * scaled by the squared length of the edge.
         */
        template < index_t dimension >
        struct TriangleFrame
        {
            // The height over the longest edge is below GLOBAL_EPSILON
            [[nodiscard]] bool is_degenerated() const
            {
                return !( height.length2() > GLOBAL_EPSILON * GLOBAL_EPSILON
                                                 * edge_length2
                                                 * edge_length2 );
            }

            local_index_t origin{ 0 };
            local_index_t end{ 1 };
            local_index_t apex{ 2 };
            Vector< dimension > edge;
            double edge_length2{ 0 };
            double apex_abscissa{ 0 };
            Vector< dimension > height;
        };

        template < index_t dimension >
        [[nodiscard]] TriangleFrame< dimension > triangle_frame(
            const Triangle< dimension >& triangle )
        {
            const auto& vertices = triangle.vertices();
            TriangleFrame< dimension > frame;
            for( const auto vertex : LRange{ 3 } )
            {
                const local_index_t next = vertex == 2 ? 0 : vertex + 1;
                const Vector< dimension > edge{ vertices[vertex],
                    vertices[next] };
                const auto length2 = edge.length2();
                if( length2 > frame.edge_length2 )
                {
                    frame.origin = vertex;
                    frame.end = next;
                    frame.edge = edge;
                    frame.edge_length2 = length2;
                }
            }
            frame.apex = frame.end == 2 ? 0 : frame.end + 1;
            const Vector< dimension > origin_to_apex{ vertices[frame.origin],
                vertices[frame.apex] };
            frame.apex_abscissa = origin_to_apex.dot( frame.edge );
            frame.height = origin_to_apex * frame.edge_length2
                           - frame.edge * frame.apex_abscissa;
            return frame;
        }
    } // namespace internal
} // namespace geode
