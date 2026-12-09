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

#include <geode/mesh/helpers/internal/copy.hpp>

#include <optional>
#include <string>
#include <vector>

#include <absl/algorithm/container.h>
#include <absl/strings/str_cat.h>

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/types.hpp>
#include <geode/basic/uuid.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/internal/points_impl.hpp>

namespace
{
    bool attribute_name_exists( const geode::AttributeManager& manager,
        std::string_view attribute_name )
    {
        return manager.attribute_ids_matching_name( attribute_name )
            .has_value();
    }

    template < geode::index_t dimension >
    std::shared_ptr< geode::CoordinateReferenceSystem< dimension > >
        create_crs_copy( std::string_view crs_name,
            const geode::AttributeCoordinateReferenceSystem< dimension >&
                attribute_crs,
            geode::AttributeManager& vertex_attribute_manager )
    {
        auto attribute_id = attribute_crs.attribute_id();
        if( !vertex_attribute_manager.attribute_exists( attribute_id ) )
        {
            attribute_id =
                geode::internal::PointsImpl< dimension >{
                    vertex_attribute_manager,
                    geode::internal::coordinate_reference_system_attribute_name<
                        dimension >( crs_name, attribute_crs.attribute_name(),
                        vertex_attribute_manager )
                }
                    .attribute_id();
        }
        return attribute_crs.clone( vertex_attribute_manager, attribute_id );
    }

    template < geode::index_t dimension >
    void register_crs_copy( std::string_view name,
        const geode::CoordinateReferenceSystem< dimension >& crs,
        geode::CoordinateReferenceSystemManagerBuilder< dimension >& builder,
        geode::AttributeManager& vertex_attribute_manager )
    {
        const auto* attribute_crs = dynamic_cast<
            const geode::AttributeCoordinateReferenceSystem< dimension >* >(
            &crs );
        if( attribute_crs == nullptr )
        {
            geode::Logger::warning(
                "[copy_coordinate_reference_system_manager] CRS \"", name,
                "\" of type ", crs.type_name().get(),
                " is not an AttributeCoordinateReferenceSystem: it is not "
                "copied" );
            return;
        }
        builder.register_coordinate_reference_system( name,
            create_crs_copy( name, *attribute_crs, vertex_attribute_manager ) );
    }
    template < geode::index_t dimension >
    std::optional< geode::uuid > crs_attribute_id(
        const geode::CoordinateReferenceSystem< dimension >& crs )
    {
        const auto* attribute_crs = dynamic_cast<
            const geode::AttributeCoordinateReferenceSystem< dimension >* >(
            &crs );
        if( attribute_crs == nullptr )
        {
            return std::nullopt;
        }
        return attribute_crs->attribute_id();
    }
} // namespace

namespace geode
{
    namespace internal
    {
        template < index_t dimension >
        std::string coordinate_reference_system_attribute_name(
            std::string_view crs_name,
            std::string_view attribute_name,
            const AttributeManager& vertex_attribute_manager )
        {
            if( !attribute_name_exists(
                    vertex_attribute_manager, attribute_name ) )
            {
                return to_string( attribute_name );
            }
            const auto base_name =
                absl::StrCat( crs_name, "_", dimension, "D" );
            auto unique_name = base_name;
            for( index_t suffix = 1;
                attribute_name_exists( vertex_attribute_manager, unique_name );
                suffix++ )
            {
                unique_name = absl::StrCat( base_name, "_", suffix );
            }
            return unique_name;
        }

        template < index_t dimension >
        void delete_coordinate_reference_system_and_attribute(
            const CoordinateReferenceSystemManager< dimension >& manager,
            CoordinateReferenceSystemManagerBuilder< dimension >& builder,
            AttributeManager& vertex_attribute_manager,
            std::string_view name )
        {
            const auto attribute_id = crs_attribute_id(
                manager.find_coordinate_reference_system( name ) );
            builder.delete_coordinate_reference_system( name );
            if( !attribute_id
                || !vertex_attribute_manager.attribute_exists(
                    attribute_id.value() ) )
            {
                return;
            }
            for( const auto& other :
                manager.coordinate_reference_system_names() )
            {
                if( crs_attribute_id(
                        manager.find_coordinate_reference_system( other ) )
                    == attribute_id )
                {
                    return;
                }
            }
            vertex_attribute_manager.delete_attribute( attribute_id.value() );
        }

        template < index_t dimension >
        void register_coordinate_reference_system_copies(
            const CoordinateReferenceSystemManager< dimension >& from,
            const CoordinateReferenceSystemManager< dimension >& to,
            CoordinateReferenceSystemManagerBuilder< dimension >& builder,
            AttributeManager& to_vertex_attribute_manager,
            absl::Span< const std::string > copied_crs_names,
            std::string_view kept_crs_name,
            std::string_view active_crs_name )
        {
            for( const auto& name : to.coordinate_reference_system_names() )
            {
                if( name != kept_crs_name
                    && absl::c_find( copied_crs_names, name )
                           == copied_crs_names.end() )
                {
                    delete_coordinate_reference_system_and_attribute(
                        to, builder, to_vertex_attribute_manager, name );
                }
            }
            for( const auto& name : copied_crs_names )
            {
                if( is_skipped_coordinate_reference_system(
                        name, kept_crs_name, active_crs_name ) )
                {
                    if( name != from.active_coordinate_reference_system_name() )
                    {
                        Logger::warning(
                            "[copy_coordinate_reference_system_manager] CRS "
                            "\"",
                            name,
                            "\" has the name of the target active CRS: it is "
                            "not copied" );
                    }
                    continue;
                }
                if( !to.coordinate_reference_system_exists( name ) )
                {
                    register_crs_copy( name,
                        from.find_coordinate_reference_system( name ), builder,
                        to_vertex_attribute_manager );
                }
            }
            if( !active_crs_name.empty()
                && to.coordinate_reference_system_exists( active_crs_name ) )
            {
                builder.set_active_coordinate_reference_system(
                    active_crs_name );
            }
        }

        template < index_t dimension >
        void copy_coordinate_reference_system_manager(
            const CoordinateReferenceSystemManager< dimension >& from,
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
                "[copy_coordinate_reference_system_manager] The vertex "
                "mapping size (",
                new_to_old.size(),
                ") differs from the number of vertices of the target (",
                to_vertex_attribute_manager.nb_elements(), ")" );
            const auto names = from.coordinate_reference_system_names();
            register_coordinate_reference_system_copies( from, to, builder,
                to_vertex_attribute_manager, names, kept_crs_name,
                active_crs_name );
            for( const auto& name : names )
            {
                if( is_skipped_coordinate_reference_system(
                        name, kept_crs_name, active_crs_name )
                    || !to.coordinate_reference_system_exists( name ) )
                {
                    continue;
                }
                const auto& crs = from.find_coordinate_reference_system( name );
                auto& crs_copy = builder.coordinate_reference_system( name );
                for( const auto vertex : Indices{ new_to_old } )
                {
                    const auto old_vertex = new_to_old[vertex];
                    if( old_vertex != NO_ID )
                    {
                        crs_copy.set_point( vertex, crs.point( old_vertex ) );
                    }
                }
            }
        }

        void copy_attributes(
            const AttributeManager& manager_in, AttributeManager& manager_out )
        {
            // Identity old2new array: a GenericMapping would build two hash
            // maps of nb_elements entries for an element-to-element copy
            std::vector< index_t > old2new( manager_in.nb_elements() );
            absl::c_iota( old2new, 0 );
            manager_out.import( manager_in, old2new );
        }

        template opengeode_mesh_api std::string
            coordinate_reference_system_attribute_name< 1 >(
                std::string_view, std::string_view, const AttributeManager& );
        template opengeode_mesh_api std::string
            coordinate_reference_system_attribute_name< 2 >(
                std::string_view, std::string_view, const AttributeManager& );
        template opengeode_mesh_api std::string
            coordinate_reference_system_attribute_name< 3 >(
                std::string_view, std::string_view, const AttributeManager& );
        template opengeode_mesh_api void
            copy_coordinate_reference_system_manager< 1 >(
                const CoordinateReferenceSystemManager< 1 >&,
                const CoordinateReferenceSystemManager< 1 >&,
                CoordinateReferenceSystemManagerBuilder< 1 >,
                AttributeManager&,
                absl::Span< const index_t >,
                std::string_view,
                std::string_view );
        template opengeode_mesh_api void
            copy_coordinate_reference_system_manager< 2 >(
                const CoordinateReferenceSystemManager< 2 >&,
                const CoordinateReferenceSystemManager< 2 >&,
                CoordinateReferenceSystemManagerBuilder< 2 >,
                AttributeManager&,
                absl::Span< const index_t >,
                std::string_view,
                std::string_view );
        template opengeode_mesh_api void
            copy_coordinate_reference_system_manager< 3 >(
                const CoordinateReferenceSystemManager< 3 >&,
                const CoordinateReferenceSystemManager< 3 >&,
                CoordinateReferenceSystemManagerBuilder< 3 >,
                AttributeManager&,
                absl::Span< const index_t >,
                std::string_view,
                std::string_view );
        template opengeode_mesh_api void
            register_coordinate_reference_system_copies< 1 >(
                const CoordinateReferenceSystemManager< 1 >&,
                const CoordinateReferenceSystemManager< 1 >&,
                CoordinateReferenceSystemManagerBuilder< 1 >&,
                AttributeManager&,
                absl::Span< const std::string >,
                std::string_view,
                std::string_view );
        template opengeode_mesh_api void
            register_coordinate_reference_system_copies< 2 >(
                const CoordinateReferenceSystemManager< 2 >&,
                const CoordinateReferenceSystemManager< 2 >&,
                CoordinateReferenceSystemManagerBuilder< 2 >&,
                AttributeManager&,
                absl::Span< const std::string >,
                std::string_view,
                std::string_view );
        template opengeode_mesh_api void
            register_coordinate_reference_system_copies< 3 >(
                const CoordinateReferenceSystemManager< 3 >&,
                const CoordinateReferenceSystemManager< 3 >&,
                CoordinateReferenceSystemManagerBuilder< 3 >&,
                AttributeManager&,
                absl::Span< const std::string >,
                std::string_view,
                std::string_view );
        template opengeode_mesh_api void
            delete_coordinate_reference_system_and_attribute< 1 >(
                const CoordinateReferenceSystemManager< 1 >&,
                CoordinateReferenceSystemManagerBuilder< 1 >&,
                AttributeManager&,
                std::string_view );
        template opengeode_mesh_api void
            delete_coordinate_reference_system_and_attribute< 2 >(
                const CoordinateReferenceSystemManager< 2 >&,
                CoordinateReferenceSystemManagerBuilder< 2 >&,
                AttributeManager&,
                std::string_view );
        template opengeode_mesh_api void
            delete_coordinate_reference_system_and_attribute< 3 >(
                const CoordinateReferenceSystemManager< 3 >&,
                CoordinateReferenceSystemManagerBuilder< 3 >&,
                AttributeManager&,
                std::string_view );
    } // namespace internal
} // namespace geode
