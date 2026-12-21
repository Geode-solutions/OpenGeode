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

#include <geode/model/common.hpp>
#include <geode/model/representation/core/mapping.hpp>

namespace geode
{
    class BRep;
    class Section;
} // namespace geode

namespace geode
{
    /*!
     * Return (Section, ModelCopyMapping): the Corners, Lines and Surfaces of
     * the BRep with their relationships and unique vertices, projected by
     * removing the coordinate axis_to_remove (0, 1 or 2); the Blocks are not
     * converted. The mapping goes from the BRep uuids to the Section ones
     *
     * Each component mesh is converted like a mesh (see
     * convert_surface_mesh3d_into_2d): it keeps every coordinate reference
     * system (CRS), the 3D ones in its 3D CRS manager.
     */
    [[nodiscard]] std::tuple< Section, ModelCopyMapping >
        opengeode_model_api convert_brep_into_section(
            const BRep& brep, local_index_t axis_to_remove );

    /*!
     * Return (BRep, ModelCopyMapping): the Corners, Lines and Surfaces of the
     * Section with their relationships and unique vertices, embedded in 3D by
     * inserting the coordinate axis_to_add (0, 1 or 2) set to axis_coordinate
     * for all points. The mapping goes from the Section uuids to the BRep ones
     *
     * Each component mesh is converted like a mesh (see
     * convert_surface_mesh2d_into_3d): it keeps every coordinate reference
     * system (CRS), the 2D ones in its 2D CRS manager.
     */
    [[nodiscard]] std::tuple< BRep, ModelCopyMapping >
        opengeode_model_api convert_section_into_brep( const Section& section,
            local_index_t axis_to_add,
            double axis_coordinate );

    /*!
     * Options of extrude_section_to_brep: the axis along which the Section is
     * extruded and the two coordinates, on this axis, of the extrusion ends
     */
    struct SectionExtruderOptions
    {
        /*!
         * Build options with no axis to extrude (it must be set), and min and
         * max coordinates 0
         */
        SectionExtruderOptions() = default;
        /*!
         * Axis (0, 1 or 2) along which the Section is extruded; it must be set
         */
        local_index_t axis_to_extrude{ NO_LID };
        /*!
         * Coordinate on the extrusion axis of the first end of the extrusion
         */
        double min_coordinate{ 0. };
        /*!
         * Coordinate on the extrusion axis of the second end of the extrusion
         */
        double max_coordinate{ 0. };
    };

    /*!
     * Return a BRep obtained by extruding the Section along
     * options.axis_to_extrude between options.min_coordinate and
     * options.max_coordinate: the Section is copied at both ends and each
     * Corner, Line and Surface is swept into a Line, a Surface and a Block
     * (hybrid solid mesh)
     *
     * The component meshes of the BRep only have their points (the active CRS
     * of their main CRS manager): the other coordinate reference systems of the
     * Section have no meaningful value on the extruded vertices and are
     * dropped.
     * @exception OpenGeodeException if a Surface has a polygon other than a
     * triangle or a quadrangle (data error)
     */
    [[nodiscard]] BRep opengeode_model_api extrude_section_to_brep(
        const Section& section, const SectionExtruderOptions& options );
} // namespace geode