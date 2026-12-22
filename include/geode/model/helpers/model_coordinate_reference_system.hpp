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

#include <string>
#include <utility>

#include <absl/container/fixed_array.h>

#include <geode/mesh/core/coordinate_reference_system.hpp>

#include <geode/model/common.hpp>

namespace geode
{
    class BRep;
    class Section;
} // namespace geode

namespace geode
{
    /*!
     * Return the list of (CRSType, name) of the coordinate reference systems
     * shared by all the component meshes of the BRep that have vertices; empty
     * if none has vertices
     */
    [[nodiscard]] absl::FixedArray< std::pair< CRSType, std::string > >
        opengeode_model_api brep_coordinate_reference_systems(
            const BRep& brep );

    /*!
     * Return the list of (CRSType, name) of the coordinate reference systems
     * shared by all the component meshes of the Section that have vertices;
     * empty if none has vertices
     */
    [[nodiscard]] absl::FixedArray< std::pair< CRSType, std::string > >
        opengeode_model_api section_coordinate_reference_systems(
            const Section& section );

    /*!
     * Return the list of (CRSType, name) of the active coordinate reference
     * systems of the component meshes of the BRep that have vertices, without
     * duplicates: a single entry means a consistent model
     */
    [[nodiscard]] absl::FixedArray< std::pair< CRSType, std::string > >
        opengeode_model_api brep_active_coordinate_reference_systems(
            const BRep& brep );

    /*!
     * Return the list of (CRSType, name) of the active coordinate reference
     * systems of the component meshes of the Section that have vertices,
     * without duplicates: a single entry means a consistent model
     */
    [[nodiscard]] absl::FixedArray< std::pair< CRSType, std::string > >
        opengeode_model_api section_active_coordinate_reference_systems(
            const Section& section );
} // namespace geode