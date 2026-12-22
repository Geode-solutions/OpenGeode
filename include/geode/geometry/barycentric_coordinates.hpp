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

#include <geode/geometry/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    FORWARD_DECLARATION_DIMENSION_CLASS( Segment );
    FORWARD_DECLARATION_DIMENSION_CLASS( Triangle );
    ALIAS_3D( Point );

    class Tetrahedron;
} // namespace geode

namespace geode
{
    /*!
     * Return the barycentric coordinates of a point in a tetrahedron, one per
     * vertex
     * @return an array containing the parametric coordinates corresponding to
     * the tetrahedron vertices.
     * @exception OpenGeodeException if the tetrahedron volume is null
     */
    [[nodiscard]] std::array< double, 4 >
        opengeode_geometry_api tetrahedron_barycentric_coordinates(
            const Point3D& point, const Tetrahedron& tetrahedron );

    /*!
     * Compute the barycentric coordinates of a point with regards to a
     * tetrahedron.
     * If tetrahedron is degenerated (see Tetrahedron::is_degenerated),
     * computation fallbacks onto its largest facet.
     * @return an array containing the parametric coordinates corresponding to
     * the tetrahedron vertices.
     */
    [[nodiscard]] std::array< double, 4 >
        opengeode_geometry_api safe_tetrahedron_barycentric_coordinates(
            const Point3D& point, const Tetrahedron& tetrahedron ) noexcept;

    /*!
     * Return the barycentric coordinates of a point in a triangle, one per
     * vertex
     * @return an array containing the parametric coordinates corresponding to
     * the triangle vertices.
     * @exception OpenGeodeException if the triangle area is null
     */
    template < index_t dimension >
    [[nodiscard]] std::array< double, 3 > triangle_barycentric_coordinates(
        const Point< dimension >& point,
        const Triangle< dimension >& triangle );

    /*!
     * Compute barycentric coordinates of a point with regards to a triangle.
     * If triangle is degenerated (see Triangle::is_degenerated), computation
     * fallbacks onto its longest segment.
     * @return an array containing the parametric coordinates corresponding to
     * the triangle vertices.
     */
    template < index_t dimension >
    [[nodiscard]] std::array< double, 3 > safe_triangle_barycentric_coordinates(
        const Point< dimension >& point,
        const Triangle< dimension >& triangle ) noexcept;

    /*!
     * Return the barycentric coordinates of a point on a segment, one per
     * vertex
     * @return an array containing the parametric coordinates corresponding to
     * the segment vertices.
     * @exception OpenGeodeException if the segment is degenerated
     */
    template < index_t dimension >
    [[nodiscard]] std::array< double, 2 > segment_barycentric_coordinates(
        const Point< dimension >& point, const Segment< dimension >& segment );

    /*!
     * Compute barycentric coordinates of a point with regards to a segment.
     * If segment is degenerated, computation fallbacks onto its vertices.
     * @return an array containing the parametric coordinates corresponding to
     * the segment vertices.
     */
    template < index_t dimension >
    [[nodiscard]] std::array< double, 2 > safe_segment_barycentric_coordinates(
        const Point< dimension >& point,
        const Segment< dimension >& segment ) noexcept;

} // namespace geode
