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

#include <absl/types/span.h>

#include <geode/model/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( EdgedCurve );
    ALIAS_3D( EdgedCurve );
    class Wire;
} // namespace geode

namespace geode
{
    /*!
     * Convert a 3D trajectory into a Wire.
     * The curve must be a single linear chain (connected, no branching). The
     * abscissa starts at 0 on the chain end holding the lowest vertex index
     * and is the cumulated 3D length along the chain.
     * Corners are created at both chain ends and at the given curve vertices;
     * one Line is created between each pair of consecutive Corners.
     * The native coordinate of each Corner/Line vertex is its abscissa, and its
     * 3D position is stored in the 3D CRS "trajectory" (set active) of the
     * mesh. The curve vertex attributes are copied onto the Corner and Line
     * meshes (double attributes are interpolated on the vertices inserted by
     * the abscissa overload).
     * @param[in] curve The trajectory.
     * @param[in] corner_vertices Curve vertices where a Corner is created
     * (any order, duplicates and chain ends are ignored).
     * @exception OpenGeodeException if the curve is not a linear chain.
     */
    [[nodiscard]] Wire opengeode_model_api convert_curve_into_wire(
        const EdgedCurve3D& curve,
        absl::Span< const index_t > corner_vertices );

    /*!
     * Same as above, but the Corners are placed at the given abscissas,
     * inserting a vertex when no curve vertex lies within GLOBAL_EPSILON.
     * The attributes of inserted vertices are linearly interpolated for
     * double attributes (the other types take their default value, unless the
     * attribute is flagged interpolable).
     * @param[in] corner_abscissas Abscissas where a Corner is created (any
     * order, duplicates and chain ends are ignored).
     * @exception OpenGeodeException if the curve is not a linear chain or if
     * an abscissa is outside [0, chain length].
     */
    [[nodiscard]] Wire opengeode_model_api convert_curve_into_wire(
        const EdgedCurve3D& curve,
        absl::Span< const double > corner_abscissas );
} // namespace geode
