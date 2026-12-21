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

#include <geode/basic/attribute.hpp>
#include <geode/basic/variable_attribute.hpp>

#include <geode/mesh/common.hpp>
#include <geode/mesh/core/grid.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Grid );
} // namespace geode

namespace geode
{
    /*!
     * Compute the exact euclidean distance, in the units of the grid, from
     * every cell of the grid to the nearest cell of grid_cell_ids, store it in
     * a new cell attribute named distance_map_name and return the attribute;
     * cells keep the maximum double value if grid_cell_ids is empty
     *
     * @param[in] grid Regular grid on which the euclidean distance map is
     * computed.
     * @param[in] grid_cell_ids Rasterization of every objects from which the
     * distance will be computed.
     * @param[in] distance_map_name Name of the attribute to store the map on
     * the grid.
     * @exception OpenGeodeException if the attribute named distance_map_name
     * cannot be accessed.
     * @return the created attribute. Its no_value is
     * std::numeric_limits< double >::max(): when grid_cell_ids is empty, every
     * cell keeps this value and has_value() is false.
     */
    template < index_t dimension >
    [[nodiscard]] std::shared_ptr< VariableAttribute< double > >
        euclidean_distance_transform( const Grid< dimension >& grid,
            absl::Span< const typename Grid< dimension >::CellIndices >
                grid_cell_ids,
            std::string_view distance_map_name );
} // namespace geode