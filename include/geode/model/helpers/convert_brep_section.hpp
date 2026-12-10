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
     * Convert a BRep into a Section by removing an axis from its Corner, Line
     * and Surface meshes (Blocks are not converted). Each component mesh is
     * converted like a mesh (see convert_surface_mesh3d_into_2d): it keeps
     * every coordinate reference system (CRS), the 3D ones in its 3D CRS
     * manager.
     */
    [[nodiscard]] std::tuple< Section, ModelCopyMapping >
        opengeode_model_api convert_brep_into_section(
            const BRep& brep, local_index_t axis_to_remove );

    /*!
     * Convert a Section into a BRep by adding an axis of given coordinate to
     * its Corner, Line and Surface meshes. Each component mesh is converted
     * like a mesh (see convert_surface_mesh2d_into_3d): it keeps every
     * coordinate reference system (CRS), the 2D ones in its 2D CRS manager.
     */
    [[nodiscard]] std::tuple< BRep, ModelCopyMapping >
        opengeode_model_api convert_section_into_brep( const Section& section,
            local_index_t axis_to_add,
            double axis_coordinate );

    struct SectionExtruderOptions
    {
        SectionExtruderOptions() = default;
        local_index_t axis_to_extrude{ NO_LID };
        double min_coordinate{ 0. };
        double max_coordinate{ 0. };
    };

    /*!
     * Extrude a Section into a BRep along an axis, between two coordinates.
     * The component meshes of the BRep only have their points (the active
     * CRS of their main CRS manager): the other coordinate reference
     * systems of the Section have no meaningful value on the extruded
     * vertices and are dropped.
     */
    [[nodiscard]] BRep opengeode_model_api extrude_section_to_brep(
        const Section& section, const SectionExtruderOptions& options );
} // namespace geode