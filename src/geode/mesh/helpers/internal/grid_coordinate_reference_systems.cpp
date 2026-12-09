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

#include <geode/mesh/helpers/internal/grid_coordinate_reference_systems.hpp>

#include <memory>

#include <geode/basic/attribute_manager.hpp>

#include <geode/geometry/coordinate_system.hpp>
#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/grid_coordinate_reference_system.hpp>
#include <geode/mesh/core/grid_coordinate_reference_system_manager.hpp>

namespace geode
{
    namespace internal
    {
        template < index_t dimension >
        void copy_light_regular_grid_coordinate_reference_systems(
            const LightRegularGrid< dimension >& grid,
            const CoordinateReferenceSystemManager< dimension >& to,
            CoordinateReferenceSystemManagerBuilder< dimension > builder,
            AttributeManager& to_vertex_attribute_manager,
            absl::Span< const index_t > new_to_old,
            std::string_view kept_crs_name,
            std::string_view active_crs_name )
        {
            OpenGeodeMeshException::check_exception(
                new_to_old.size() == to_vertex_attribute_manager.nb_elements(),
                nullptr, OpenGeodeException::TYPE::data,
                "[copy_light_regular_grid_coordinate_reference_systems] The "
                "vertex mapping size (",
                new_to_old.size(),
                ") differs from the number of vertices of the target (",
                to_vertex_attribute_manager.nb_elements(), ")" );
            const auto& grid_crss =
                grid.grid_coordinate_reference_system_manager();
            const auto names = grid_crss.coordinate_reference_system_names();
            for( const auto& name : to.coordinate_reference_system_names() )
            {
                if( name != kept_crs_name
                    && !grid_crss.coordinate_reference_system_exists( name ) )
                {
                    delete_coordinate_reference_system_and_attribute(
                        to, builder, to_vertex_attribute_manager, name );
                }
            }
            for( const auto& name : names )
            {
                if( is_skipped_coordinate_reference_system(
                        name, kept_crs_name, active_crs_name ) )
                {
                    continue;
                }
                if( !to.coordinate_reference_system_exists( name ) )
                {
                    builder.register_coordinate_reference_system( name,
                        std::make_shared<
                            AttributeCoordinateReferenceSystem< dimension > >(
                            to_vertex_attribute_manager,
                            coordinate_reference_system_attribute_name<
                                dimension >(
                                name, name, to_vertex_attribute_manager ) ) );
                }
                const auto& coordinate_system =
                    grid_crss.find_coordinate_reference_system( name )
                        .coordinate_system();
                auto& crs = builder.coordinate_reference_system( name );
                for( const auto vertex : Indices{ new_to_old } )
                {
                    const auto grid_vertex = new_to_old[vertex];
                    if( grid_vertex == NO_ID )
                    {
                        continue;
                    }
                    const auto indices = grid.vertex_indices( grid_vertex );
                    Point< dimension > grid_coordinates;
                    for( const auto axis : LRange{ dimension } )
                    {
                        grid_coordinates.set_value( axis, indices[axis] );
                    }
                    crs.set_point( vertex, coordinate_system.global_coordinates(
                                               grid_coordinates ) );
                }
            }
            if( !active_crs_name.empty()
                && to.coordinate_reference_system_exists( active_crs_name ) )
            {
                builder.set_active_coordinate_reference_system(
                    active_crs_name );
            }
        }

        template opengeode_mesh_api void
            copy_light_regular_grid_coordinate_reference_systems< 2 >(
                const LightRegularGrid< 2 >&,
                const CoordinateReferenceSystemManager< 2 >&,
                CoordinateReferenceSystemManagerBuilder< 2 >,
                AttributeManager&,
                absl::Span< const index_t >,
                std::string_view,
                std::string_view );
        template opengeode_mesh_api void
            copy_light_regular_grid_coordinate_reference_systems< 3 >(
                const LightRegularGrid< 3 >&,
                const CoordinateReferenceSystemManager< 3 >&,
                CoordinateReferenceSystemManagerBuilder< 3 >,
                AttributeManager&,
                absl::Span< const index_t >,
                std::string_view,
                std::string_view );
    } // namespace internal
} // namespace geode
