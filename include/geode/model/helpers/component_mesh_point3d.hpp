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

#include <string_view>

#include <geode/model/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Corner );
    FORWARD_DECLARATION_DIMENSION_CLASS( Line );
    FORWARD_DECLARATION_DIMENSION_CLASS( Surface );
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    ALIAS_1D( Corner );
    ALIAS_2D( Corner );
    ALIAS_1D( Line );
    ALIAS_2D( Line );
    ALIAS_2D( Surface );
    ALIAS_3D( Point );
} // namespace geode

namespace geode
{
    /*!
     * Default name of the 3D CRS created on the component meshes of models of
     * dimension < 3 (e.g. by convert_curve_into_wire) to store the 3D
     * position of their vertices.
     */
    inline constexpr std::string_view COMPONENT_MESH_3D_CRS_NAME{
        "position_3D"
    };

    /*!
     * Return the 3D point of a component mesh vertex, read in the active 3D
     * CRS of the mesh (coordinate_reference_system_manager3D). One overload
     * per component of a Wire (Corner1D, Line1D) or of a Section (Corner2D,
     * Line2D, Surface2D).
     * @param[in] component The Corner, Line or Surface whose mesh holds the
     * vertex (named corner, line or surface depending on the overload).
     * @param[in] vertex Vertex index in the component mesh.
     * @exception OpenGeodeException if the mesh has no active 3D CRS or if
     * the vertex is out of range.
     */
    [[nodiscard]] Point3D opengeode_model_api component_mesh_vertex_point3d(
        const Corner1D& corner, index_t vertex );

    [[nodiscard]] Point3D opengeode_model_api component_mesh_vertex_point3d(
        const Line1D& line, index_t vertex );

    [[nodiscard]] Point3D opengeode_model_api component_mesh_vertex_point3d(
        const Corner2D& corner, index_t vertex );

    [[nodiscard]] Point3D opengeode_model_api component_mesh_vertex_point3d(
        const Line2D& line, index_t vertex );

    [[nodiscard]] Point3D opengeode_model_api component_mesh_vertex_point3d(
        const Surface2D& surface, index_t vertex );
} // namespace geode
