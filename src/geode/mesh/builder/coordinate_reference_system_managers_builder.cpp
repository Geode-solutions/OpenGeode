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

#include <geode/mesh/builder/coordinate_reference_system_managers_builder.hpp>

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/logger.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/coordinate_reference_system_managers.hpp>
#include <geode/mesh/core/internal/points_impl.hpp>

namespace
{
    template < geode::index_t dimension >
    std::shared_ptr< geode::CoordinateReferenceSystem< dimension > >
        create_crs_copy(
            const geode::AttributeCoordinateReferenceSystem< dimension >&
                attribute_crs,
            geode::AttributeManager& vertex_attribute_manager )
    {
        auto attribute_id = attribute_crs.attribute_id();
        if( !vertex_attribute_manager.attribute_exists( attribute_id ) )
        {
            attribute_id =
                geode::internal::PointsImpl< dimension >{
                    vertex_attribute_manager, attribute_crs.attribute_name()
                }
                    .attribute_id();
        }
        return attribute_crs.clone( vertex_attribute_manager, attribute_id );
    }

    template < geode::index_t dimension >
    void copy_crs_manager(
        const geode::CoordinateReferenceSystemManager< dimension >& from,
        const geode::CoordinateReferenceSystemManager< dimension >& to,
        geode::CoordinateReferenceSystemManagerBuilder< dimension > builder,
        geode::AttributeManager& vertex_attribute_manager )
    {
        for( const auto& name : to.coordinate_reference_system_names() )
        {
            if( !from.coordinate_reference_system_exists( name ) )
            {
                builder.delete_coordinate_reference_system( name );
            }
        }
        const auto nb_vertices = vertex_attribute_manager.nb_elements();
        for( const auto& name : from.coordinate_reference_system_names() )
        {
            const auto& crs = from.find_coordinate_reference_system( name );
            if( !to.coordinate_reference_system_exists( name ) )
            {
                const auto* attribute_crs = dynamic_cast< const geode::
                        AttributeCoordinateReferenceSystem< dimension >* >(
                    &crs );
                if( attribute_crs == nullptr )
                {
                    geode::Logger::warning(
                        "[CoordinateReferenceSystemManagersBuilder::copy_"
                        "coordinate_reference_systems] CRS \"",
                        name, "\" of type ", crs.type_name().get(),
                        " is not an AttributeCoordinateReferenceSystem: it "
                        "is not copied" );
                    continue;
                }
                builder.register_coordinate_reference_system(
                    name, create_crs_copy(
                              *attribute_crs, vertex_attribute_manager ) );
            }
            auto& crs_copy = builder.coordinate_reference_system( name );
            for( const auto vertex : geode::Range{ nb_vertices } )
            {
                crs_copy.set_point( vertex, crs.point( vertex ) );
            }
        }
        const auto active_name = from.active_coordinate_reference_system_name();
        if( !active_name.empty()
            && to.coordinate_reference_system_exists( active_name ) )
        {
            builder.set_active_coordinate_reference_system( active_name );
        }
    }
} // namespace

namespace geode
{
    template < index_t dimension >
    CoordinateReferenceSystemManagerBuilder1D
        CoordinateReferenceSystemManagersBuilder<
            dimension >::coordinate_reference_system_manager_builder1D()
    {
        return CoordinateReferenceSystemManagerBuilder1D{
            crs_managers_.coordinate_reference_system_manager1D(
                typename CoordinateReferenceSystemManagers<
                    dimension >::CRSManagersKey{} )
        };
    }

    template < index_t dimension >
    CoordinateReferenceSystemManagerBuilder2D
        CoordinateReferenceSystemManagersBuilder<
            dimension >::coordinate_reference_system_manager_builder2D()
    {
        return CoordinateReferenceSystemManagerBuilder2D{
            crs_managers_.coordinate_reference_system_manager2D(
                typename CoordinateReferenceSystemManagers<
                    dimension >::CRSManagersKey{} )
        };
    }

    template < index_t dimension >
    CoordinateReferenceSystemManagerBuilder3D
        CoordinateReferenceSystemManagersBuilder<
            dimension >::coordinate_reference_system_manager_builder3D()
    {
        return CoordinateReferenceSystemManagerBuilder3D{
            crs_managers_.coordinate_reference_system_manager3D(
                typename CoordinateReferenceSystemManagers<
                    dimension >::CRSManagersKey{} )
        };
    }

    template < index_t dimension >
    CoordinateReferenceSystemManagerBuilder< dimension >
        CoordinateReferenceSystemManagersBuilder<
            dimension >::main_coordinate_reference_system_manager_builder()
    {
        return CoordinateReferenceSystemManagerBuilder< dimension >{
            crs_managers_.main_coordinate_reference_system_manager(
                typename CoordinateReferenceSystemManagers<
                    dimension >::CRSManagersKey{} )
        };
    }

    template < index_t dimension >
    void CoordinateReferenceSystemManagersBuilder< dimension >::set_point(
        index_t vertex, Point< dimension > point )
    {
        crs_managers_.set_point( vertex, std::move( point ),
            typename CoordinateReferenceSystemManagers<
                dimension >::CRSManagersKey{} );
    }

    template < index_t dimension >
    void CoordinateReferenceSystemManagersBuilder< dimension >::
        copy_coordinate_reference_systems(
            const CoordinateReferenceSystemManagers< dimension >& crs_managers,
            AttributeManager& vertex_attribute_manager )
    {
        const auto& managers = std::as_const( crs_managers_ );
        copy_crs_manager( crs_managers.coordinate_reference_system_manager1D(),
            managers.coordinate_reference_system_manager1D(),
            coordinate_reference_system_manager_builder1D(),
            vertex_attribute_manager );
        copy_crs_manager( crs_managers.coordinate_reference_system_manager2D(),
            managers.coordinate_reference_system_manager2D(),
            coordinate_reference_system_manager_builder2D(),
            vertex_attribute_manager );
        copy_crs_manager( crs_managers.coordinate_reference_system_manager3D(),
            managers.coordinate_reference_system_manager3D(),
            coordinate_reference_system_manager_builder3D(),
            vertex_attribute_manager );
    }

    template class opengeode_mesh_api
        CoordinateReferenceSystemManagersBuilder< 1 >;
    template class opengeode_mesh_api
        CoordinateReferenceSystemManagersBuilder< 2 >;
    template class opengeode_mesh_api
        CoordinateReferenceSystemManagersBuilder< 3 >;
} // namespace geode
