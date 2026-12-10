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
    FORWARD_DECLARATION_DIMENSION_CLASS( SurfaceMesh );
    ALIAS_2D( SurfaceMesh );
    class Section;
} // namespace geode

namespace geode
{
    /*!
     * Convert a 2D surface mesh into a Section, keeping its native 2D
     * coordinates.
     * The surface must have at least one polygon, be connected (through its
     * vertices), have no isolated vertex and have manifold edges (each edge
     * shared by at most two polygons).
     * One Surface is created, holding a copy of the surface mesh (same mesh
     * type, e.g. triangulated, same vertex and polygon indices, attributes
     * and CRSs). The border edges (edges of one polygon) form closed loops.
     * Corners are created at the given vertices, at the border vertices
     * with more than two border edges (pinch points) and, on each loop
     * holding no Corner yet, at its lowest-index vertex. One Line is created
     * along the border between each pair of consecutive Corners. A Line
     * closing on a single Corner has this Corner as boundary once (its mesh
     * starts and ends on two vertices at the Corner position). Each Corner is
     * a boundary of its Lines, and each Line a boundary of the Surface.
     * One unique vertex is created per surface vertex.
     * The Surface mesh is a full copy of the surface, so it keeps its vertex
     * attributes; they are also copied onto the Corner and Line meshes, except
     * the Point attributes storing the surface's CRSs. The CRSs of the surface
     * (e.g. its 3D CRSs) are copied onto every component mesh with their names,
     * keeping the active CRS of each dimension: the 3D position of a Section
     * vertex is then read with component_mesh_vertex_point3d. A surface
     * prepared for a Section should name its 3D CRS COMPONENT_MESH_3D_CRS_NAME,
     * as convert_curve_into_wire does for Wires. No 3D CRS is created: a
     * surface without 3D CRS gives component meshes without 3D CRS.
     * @param[in] surface The 2D surface mesh.
     * @param[in] corner_vertices Surface vertices on the border where a Corner
     * is created (any order, duplicates ignored).
     * @exception OpenGeodeException if the surface does not meet the above
     * conditions, or if a corner vertex does not exist or is not on the
     * border.
     */
    [[nodiscard]] Section opengeode_model_api convert_surface_into_section(
        const SurfaceMesh2D& surface,
        absl::Span< const index_t > corner_vertices );
} // namespace geode
