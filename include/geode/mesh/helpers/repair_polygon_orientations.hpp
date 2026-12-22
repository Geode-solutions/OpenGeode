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

#include <geode/mesh/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( SurfaceMesh );
    FORWARD_DECLARATION_DIMENSION_CLASS( SurfaceMeshBuilder );
} // namespace geode

namespace geode
{
    /*!
     * Reverse the badly oriented polygons: in 2D, the polygons whose
     * orientation is negative, the polygon adjacencies being used to orient
     * the polygons with a null area; in 3D, the polygons whose orientation is
     * not consistent with their adjacent polygons
     *
     * In 2D, the null area polygons that cannot be oriented from an oriented
     * adjacent polygon are left unchanged. In 3D, the first polygon of each
     * connected set of adjacent polygons keeps its orientation.
     * @exception OpenGeodeException in 2D if all the polygons have a null
     * area, in 3D if the surface is a Mobius strip
     */
    template < index_t dimension >
    void repair_polygon_orientations( const SurfaceMesh< dimension >& mesh,
        SurfaceMeshBuilder< dimension >& builder );

    template < index_t dimension >
    void repair_polygons_orientations( const SurfaceMesh< dimension >& mesh,
        SurfaceMeshBuilder< dimension >& builder,
        absl::Span< const index_t > polygons_to_reorient );
} // namespace geode
