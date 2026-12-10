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
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    ALIAS_3D( EdgedCurve );
    ALIAS_3D( Point );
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
     * 3D position is stored in the 3D CRS COMPONENT_MESH_3D_CRS_NAME (set
     * active) of the mesh. The curve vertex attributes are copied onto the
     * Corner and Line meshes (double attributes are interpolated on the
     * vertices inserted by the abscissa overload), except the Point3D
     * attributes storing the curve's 3D CRSs (its coordinates), which are not
     * carried: the 3D position is only in the COMPONENT_MESH_3D_CRS_NAME CRS.
     * Every carried double attribute is flagged interpolable on the Wire
     * meshes.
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

    /*!
     * Same as convert_curve_into_wire( curve, corner_vertices ), but the
     * abscissa of each curve vertex is given (e.g. the measured depth of a
     * well trajectory) instead of the cumulated 3D length.
     * @param[in] vertex_abscissas Abscissa of each curve vertex, indexed by
     * curve vertex, strictly increasing along the chain from its end holding
     * the lowest vertex index.
     * @exception OpenGeodeException if the curve is not a linear chain, if
     * vertex_abscissas does not hold one value per curve vertex or if its
     * values do not strictly increase along the chain.
     */
    [[nodiscard]] Wire opengeode_model_api convert_curve_into_wire(
        const EdgedCurve3D& curve,
        absl::Span< const index_t > corner_vertices,
        absl::Span< const double > vertex_abscissas );

    /*!
     * Same as convert_curve_into_wire( curve, corner_abscissas ), but the
     * abscissa of each curve vertex is given (e.g. the measured depth of a
     * well trajectory) instead of the cumulated 3D length. An inserted vertex
     * is linearly interpolated in abscissa between the two curve vertices
     * around it: its 3D position and its double attributes.
     * @param[in] corner_abscissas Abscissas where a Corner is created (any
     * order, duplicates and chain ends are ignored).
     * @param[in] vertex_abscissas Abscissa of each curve vertex, indexed by
     * curve vertex, strictly increasing along the chain from its end holding
     * the lowest vertex index.
     * @exception OpenGeodeException if the curve is not a linear chain, if
     * vertex_abscissas does not hold one value per curve vertex, if its
     * values do not strictly increase along the chain or if a Corner
     * abscissa is outside [first vertex abscissa, last vertex abscissa].
     */
    [[nodiscard]] Wire opengeode_model_api convert_curve_into_wire(
        const EdgedCurve3D& curve,
        absl::Span< const double > corner_abscissas,
        absl::Span< const double > vertex_abscissas );

    /*!
     * Return the 3D point of a Wire at the given abscissa (native 1D
     * coordinate), linearly interpolated in abscissa in the active 3D CRS of
     * the Line (or Corner) holding it (see component_mesh_vertex_point3d),
     * created under COMPONENT_MESH_3D_CRS_NAME by convert_curve_into_wire.
     * @exception OpenGeodeException if the abscissa is outside the Wire or if
     * the component holding it has no active 3D CRS.
     */
    [[nodiscard]] Point3D opengeode_model_api wire_trajectory_point(
        const Wire& wire, double abscissa );
} // namespace geode
