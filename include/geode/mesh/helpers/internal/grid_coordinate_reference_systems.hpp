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
#include <string_view>

#include <absl/types/span.h>

#include <geode/mesh/common.hpp>
#include <geode/mesh/core/grid.hpp>
#include <geode/mesh/core/grid_coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/light_regular_grid.hpp>
#include <geode/mesh/core/regular_grid_solid.hpp>
#include <geode/mesh/core/regular_grid_surface.hpp>
#include <geode/mesh/helpers/internal/copy.hpp>

namespace geode
{
    namespace internal
    {
        /*!
         * Register in a CRS manager of a mesh built from the vertices of a
         * LightRegularGrid one CRS per grid CRS, and compute the points of
         * the mesh vertices in each of them.
         * A grid CRS is a coordinate system (origin and directions of the
         * grid in this reference system): the point of the grid vertex of
         * indices (i, j[, k]) in a grid CRS is the point of coordinates
         * (i, j[, k]) in its coordinate system.
         * Each grid CRS gives a CRS of the same name, stored in a new vertex
         * attribute named after it (see
         * coordinate_reference_system_attribute_name), or overwrites the
         * values of an existing CRS of this name. A target CRS absent from
         * the grid is deleted with its attribute (see
         * delete_coordinate_reference_system_and_attribute).
         * @param[in] grid The source grid.
         * @param[in] to The CRS manager of the target mesh, of the grid
         * dimension.
         * @param[in] builder The builder of the target CRS manager.
         * @param[in] to_vertex_attribute_manager The vertex attribute manager
         * of the target mesh, storing the CRS points.
         * @param[in] new_to_old For each target vertex, the grid vertex index
         * (see Grid::vertex_index) whose points are computed, or NO_ID. Its
         * size is the number of vertices of the target mesh (already
         * created). A vertex mapped to NO_ID is not written: it keeps its
         * value, the attribute default value (the origin) for a CRS
         * registered here, and can be filled by interpolation since the
         * registered non-active CRSs are interpolable.
         * @param[in] kept_crs_name Name of the target CRS whose values the
         * caller computed (e.g. the target main active CRS "points" holding
         * the grid points), or empty: never deleted. A grid CRS of this name
         * is skipped when active_crs_name is empty or equal to
         * kept_crs_name, and otherwise overwrites it with its own values
         * (see copy_coordinate_reference_system_manager).
         * @param[in] active_crs_name Name of the CRS becoming the active CRS
         * of the target manager if it is in the target after the copy, or
         * empty to leave it unchanged.
         */
        template < index_t dimension >
        void copy_light_regular_grid_coordinate_reference_systems(
            const LightRegularGrid< dimension >& grid,
            const CoordinateReferenceSystemManager< dimension >& to,
            CoordinateReferenceSystemManagerBuilder< dimension > builder,
            AttributeManager& to_vertex_attribute_manager,
            absl::Span< const index_t > new_to_old,
            std::string_view kept_crs_name,
            std::string_view active_crs_name );

        /*!
         * Copy the CRSs of a grid into a mesh of the same dimension built
         * from the grid vertices, following a vertex mapping (new_to_old:
         * for each target vertex, a grid vertex index or NO_ID, see
         * copy_coordinate_reference_systems). The active CRS of the target
         * main CRS manager is never touched: the caller computes its points
         * (the grid points).
         * - A RegularGrid is a mesh: its CRSs are copied like those of any
         * mesh (see copy_coordinate_reference_systems).
         * - A LightRegularGrid has grid CRSs (coordinate systems): one CRS per
         * grid CRS is registered in the target main CRS manager (see
         * copy_light_regular_grid_coordinate_reference_systems). The active
         * grid CRS S (whose coordinate system gives the grid points) plays
         * the source main active CRS of copy_coordinate_reference_systems:
         * named like the target main active CRS T, it is not copied and T
         * stays active; otherwise S is registered and becomes the target
         * main active CRS, and a non-active grid CRS named like T writes its
         * own values into T.
         */
        template < typename MeshTo, typename BuilderTo >
        void copy_grid_coordinate_reference_systems(
            const Grid< MeshTo::dim >& grid,
            const MeshTo& to,
            BuilderTo& builder,
            absl::Span< const index_t > new_to_old )
        {
            static constexpr auto dimension = MeshTo::dim;
            if( const auto* mesh_grid =
                    dynamic_cast< const RegularGrid< dimension >* >( &grid ) )
            {
                copy_coordinate_reference_systems(
                    *mesh_grid, to, builder, new_to_old );
                return;
            }
            if( const auto* light_grid =
                    dynamic_cast< const LightRegularGrid< dimension >* >(
                        &grid ) )
            {
                const auto& main =
                    to.main_coordinate_reference_system_manager();
                const std::string main_active_name{
                    main.active_coordinate_reference_system_name()
                };
                copy_light_regular_grid_coordinate_reference_systems(
                    *light_grid, main,
                    builder.main_coordinate_reference_system_manager_builder(),
                    to.vertex_attribute_manager(), new_to_old, main_active_name,
                    light_grid->grid_coordinate_reference_system_manager()
                        .active_coordinate_reference_system_name() );
            }
        }
    } // namespace internal
} // namespace geode
