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

#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include <absl/algorithm/container.h>
#include <absl/types/span.h>

#include <async++.h>

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/range.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/common.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>

namespace geode
{
    namespace internal
    {
        template < typename MeshFrom, typename Builder >
        void copy_points3d_into_2d( const MeshFrom& from,
            Builder& builder,
            local_index_t axis_to_remove )
        {
            OpenGeodeMeshException::check_exception( axis_to_remove < 3,
                nullptr, OpenGeodeException::TYPE::data,
                "[copy_points3d_into_2d] Invalid axis to remove." );
            builder.create_vertices( from.nb_vertices() );
            async::parallel_for(
                async::irange( index_t{ 0 }, from.nb_vertices() ),
                [&from, &builder, axis_to_remove]( index_t v ) {
                    const auto& pt_3d = from.point( v );
                    builder.set_point(
                        v, pt_3d.project_point( axis_to_remove ) );
                } );
        }

        template < typename MeshFrom, typename Builder >
        void copy_points2d_into_3d( const MeshFrom& from,
            Builder& builder,
            local_index_t axis_to_add,
            double axis_coordinate )
        {
            OpenGeodeMeshException::check_exception( axis_to_add < 3, nullptr,
                OpenGeodeException::TYPE::data,
                "[copy_points2d_into_3d] Invalid axis to add." );
            builder.create_vertices( from.nb_vertices() );
            for( const auto v : Range{ from.nb_vertices() } )
            {
                const auto& pt_2d = from.point( v );
                builder.set_point( v,
                    Point3D{
                        { axis_to_add == 0 ? axis_coordinate : pt_2d.value( 0 ),
                            axis_to_add == 1 ? axis_coordinate
                                             : pt_2d.value( axis_to_add / 2 ),
                            axis_to_add == 2 ? axis_coordinate
                                             : pt_2d.value( 1 ) } } );
            }
        }

        template < typename MeshFrom, typename Builder >
        void copy_points( const MeshFrom& from, Builder& builder )
        {
            builder.create_vertices( from.nb_vertices() );
            for( const auto v : Range{ from.nb_vertices() } )
            {
                builder.set_point( v, from.point( v ) );
            }
        }

        template < typename MeshFrom, typename Builder >
        void copy_meta_info( const MeshFrom& from, Builder& builder )
        {
            if( const auto name = from.name() )
            {
                builder.set_name( name.value() );
            }
        }

        void copy_attributes(
            const AttributeManager& manager_in, AttributeManager& manager_out );

        /*!
         * Name of a new vertex attribute storing a CRS: the given attribute
         * name if it is free in the vertex attribute manager, otherwise a
         * name derived from the CRS name and dimension (e.g. "points_3D" for
         * a 3D CRS "points" copied into a 2D mesh, whose own coordinates are
         * stored in "points", with a numeric suffix if needed), so that a
         * name lookup never finds two attributes.
         */
        template < index_t dimension >
        [[nodiscard]] std::string coordinate_reference_system_attribute_name(
            std::string_view crs_name,
            std::string_view attribute_name,
            const AttributeManager& vertex_attribute_manager );

        /*!
         * Make the CRSs of a CRS manager match some CRSs of the CRS manager
         * of the same dimension of another mesh, without copying any point:
         * each given CRS absent from the target is registered as in
         * copy_coordinate_reference_system_manager, and every target CRS
         * that is not given is deleted. Points are then written by the
         * caller, e.g. from several source meshes when merging meshes.
         * @param[in] from The CRS manager whose CRSs are registered.
         * @param[in] to The CRS manager of the target mesh.
         * @param[in] builder The builder of the target CRS manager.
         * @param[in] to_vertex_attribute_manager The vertex attribute manager
         * of the target mesh, storing the registered CRS points.
         * @param[in] copied_crs_names Names of the CRSs of from to register.
         * @param[in] kept_crs_name See
         * copy_coordinate_reference_system_manager.
         */
        template < index_t dimension >
        void register_coordinate_reference_system_copies(
            const CoordinateReferenceSystemManager< dimension >& from,
            const CoordinateReferenceSystemManager< dimension >& to,
            CoordinateReferenceSystemManagerBuilder< dimension >& builder,
            AttributeManager& to_vertex_attribute_manager,
            absl::Span< const std::string > copied_crs_names,
            std::string_view kept_crs_name );

        /*!
         * Copy every CRS of a CRS manager into the CRS manager of the same
         * dimension of another mesh, following a vertex mapping.
         * Each copied CRS keeps its name and its dynamic type (see
         * AttributeCoordinateReferenceSystem::clone). A CRS absent from the
         * target is registered in a new vertex attribute of the target (or
         * in the attribute of the same id if it exists), a CRS already in the
         * target is overwritten, and a target CRS absent from the source is
         * deleted. A CRS that is not an AttributeCoordinateReferenceSystem is
         * skipped with a warning.
         * The new vertex attribute keeps the attribute name of the source CRS,
         * unless the target already has an attribute of this name (e.g. the
         * "points" attribute of the target main CRS when copying the CRS
         * "points" of a mesh of another dimension): it is then named after
         * the CRS name and dimension (e.g. "points_3D", with a numeric suffix
         * if needed). The CRS name itself is unchanged.
         * @param[in] from The CRS manager to copy.
         * @param[in] to The CRS manager of the target mesh.
         * @param[in] builder The builder of the target CRS manager.
         * @param[in] to_vertex_attribute_manager The vertex attribute manager
         * of the target mesh, storing the copied CRS points.
         * @param[in] new_to_old For each target vertex, the source vertex
         * whose points are copied, or NO_ID. Its size is the number of
         * vertices of the target mesh (already created). A vertex mapped to
         * NO_ID is not written: it keeps its value, the attribute default
         * value (the origin) for a CRS registered here.
         * @param[in] kept_crs_name Name of a target CRS left untouched: not
         * deleted, not written, and the active CRS of the target manager is
         * not changed. A source CRS of this name is not copied (with a
         * warning unless it is the source active CRS). If empty, the active
         * CRS of the target manager becomes the active CRS of the source.
         */
        template < index_t dimension >
        void copy_coordinate_reference_system_manager(
            const CoordinateReferenceSystemManager< dimension >& from,
            const CoordinateReferenceSystemManager< dimension >& to,
            CoordinateReferenceSystemManagerBuilder< dimension > builder,
            AttributeManager& to_vertex_attribute_manager,
            absl::Span< const index_t > new_to_old,
            std::string_view kept_crs_name );

        /*!
         * Copy every CRS of the 1D, 2D and 3D CRS managers of a mesh into a
         * new mesh built from it, following a vertex mapping (see
         * copy_coordinate_reference_system_manager).
         * The active CRS of the target main CRS manager (dimension of the
         * target mesh) is never touched: the caller computes its points (e.g.
         * with copy_points or create_point). It stays active, and a source
         * CRS of the same name is not copied. Every other CRS of the target
         * main manager and every CRS of the other managers are copied, with
         * the active CRS of the source for the non-main managers.
         * Vertex attributes are not copied (see copy_attributes).
         * The interpolable flags of the CRSs follow the active CRS (see
         * CoordinateReferenceSystemManager).
         * @param[in] from The source mesh.
         * @param[in] to The target mesh, with its vertices already created.
         * @param[in] builder The builder of the target mesh.
         * @param[in] new_to_old For each target vertex, the source vertex it
         * comes from, or NO_ID for a new vertex without source: such a
         * vertex keeps its value (the origin for a CRS registered here) and
         * the caller fills it, e.g. by interpolation.
         */
        template < typename MeshFrom, typename MeshTo, typename BuilderTo >
        void copy_coordinate_reference_systems( const MeshFrom& from,
            const MeshTo& to,
            BuilderTo& builder,
            absl::Span< const index_t > new_to_old )
        {
            const std::string main_active_name{ to
                    .main_coordinate_reference_system_manager()
                    .active_coordinate_reference_system_name() };
            const auto kept_crs_name =
                [&main_active_name]( index_t dimension ) -> std::string_view {
                if( dimension == MeshTo::dim )
                {
                    return main_active_name;
                }
                return {};
            };
            auto& attributes = to.vertex_attribute_manager();
            copy_coordinate_reference_system_manager(
                from.coordinate_reference_system_manager1D(),
                to.coordinate_reference_system_manager1D(),
                builder.coordinate_reference_system_manager_builder1D(),
                attributes, new_to_old, kept_crs_name( 1 ) );
            copy_coordinate_reference_system_manager(
                from.coordinate_reference_system_manager2D(),
                to.coordinate_reference_system_manager2D(),
                builder.coordinate_reference_system_manager_builder2D(),
                attributes, new_to_old, kept_crs_name( 2 ) );
            copy_coordinate_reference_system_manager(
                from.coordinate_reference_system_manager3D(),
                to.coordinate_reference_system_manager3D(),
                builder.coordinate_reference_system_manager_builder3D(),
                attributes, new_to_old, kept_crs_name( 3 ) );
        }

        /*!
         * Copy the CRSs of a mesh into a new mesh with the same vertices
         * (identity vertex mapping, see the overload above).
         */
        template < typename MeshFrom, typename MeshTo, typename BuilderTo >
        void copy_coordinate_reference_systems(
            const MeshFrom& from, const MeshTo& to, BuilderTo& builder )
        {
            OpenGeodeMeshException::check_exception(
                from.nb_vertices() == to.nb_vertices(), nullptr,
                OpenGeodeException::TYPE::data,
                "[copy_coordinate_reference_systems] Meshes should have the "
                "same number of vertices" );
            std::vector< index_t > new_to_old( to.nb_vertices() );
            absl::c_iota( new_to_old, 0 );
            copy_coordinate_reference_systems( from, to, builder, new_to_old );
        }

        template < index_t dimension, typename Mesh >
        const CoordinateReferenceSystemManager< dimension >&
            coordinate_reference_system_manager( const Mesh& mesh )
        {
            if constexpr( dimension == 1 )
            {
                return mesh.coordinate_reference_system_manager1D();
            }
            else if constexpr( dimension == 2 )
            {
                return mesh.coordinate_reference_system_manager2D();
            }
            else
            {
                return mesh.coordinate_reference_system_manager3D();
            }
        }

        template < index_t dimension, typename Builder >
        CoordinateReferenceSystemManagerBuilder< dimension >
            coordinate_reference_system_manager_builder( Builder& builder )
        {
            if constexpr( dimension == 1 )
            {
                return builder.coordinate_reference_system_manager_builder1D();
            }
            else if constexpr( dimension == 2 )
            {
                return builder.coordinate_reference_system_manager_builder2D();
            }
            else
            {
                return builder.coordinate_reference_system_manager_builder3D();
            }
        }

        /*!
         * Source of a vertex of a mesh built from several meshes: index of
         * the source mesh and vertex in this mesh. A mesh index NO_ID means
         * that the vertex has no source.
         */
        struct MeshVertexOrigin
        {
            index_t mesh{ NO_ID };
            index_t vertex{ NO_ID };
        };

        /*!
         * Copy the CRSs of one dimension common to several source meshes
         * (see copy_common_coordinate_reference_systems).
         */
        template < index_t crs_dimension,
            typename MeshFrom,
            typename MeshTo,
            typename BuilderTo >
        void copy_common_coordinate_reference_system_manager(
            absl::Span< const std::reference_wrapper< const MeshFrom > > from,
            const MeshTo& to,
            BuilderTo& builder,
            absl::Span< const MeshVertexOrigin > new_to_old,
            std::string_view kept_crs_name )
        {
            const auto& first_manager =
                coordinate_reference_system_manager< crs_dimension >(
                    from.front().get() );
            std::vector< std::string > common_names;
            for( const auto& name :
                first_manager.coordinate_reference_system_names() )
            {
                if( name == kept_crs_name )
                {
                    continue;
                }
                if( absl::c_all_of( from, [&name]( const MeshFrom& mesh ) {
                        return coordinate_reference_system_manager<
                            crs_dimension >( mesh )
                            .coordinate_reference_system_exists( name );
                    } ) )
                {
                    common_names.push_back( name );
                }
            }
            const auto& manager =
                coordinate_reference_system_manager< crs_dimension >( to );
            auto manager_builder =
                coordinate_reference_system_manager_builder< crs_dimension >(
                    builder );
            register_coordinate_reference_system_copies( first_manager, manager,
                manager_builder, to.vertex_attribute_manager(), common_names,
                kept_crs_name );
            std::vector< const CoordinateReferenceSystem< crs_dimension >* >
                sources( from.size() );
            for( const auto& name : common_names )
            {
                if( !manager.coordinate_reference_system_exists( name ) )
                {
                    continue;
                }
                for( const auto m : Indices{ from } )
                {
                    sources[m] =
                        &coordinate_reference_system_manager< crs_dimension >(
                            from[m].get() )
                             .find_coordinate_reference_system( name );
                }
                auto& crs = manager_builder.coordinate_reference_system( name );
                for( const auto v : Indices{ new_to_old } )
                {
                    const auto& origin = new_to_old[v];
                    if( origin.mesh != NO_ID )
                    {
                        crs.set_point(
                            v, sources[origin.mesh]->point( origin.vertex ) );
                    }
                }
            }
        }

        /*!
         * Copy the CRSs common to several source meshes (same name, same
         * dimension) into a mesh built from these meshes, e.g. by merging
         * them. A target vertex takes the CRS values of its given source
         * vertex (e.g. its first source vertex). As in
         * copy_coordinate_reference_systems, the active CRS of the target
         * main CRS manager is never touched, and the active CRS of a non-main
         * manager is the one of the first source mesh if it is copied.
         * @param[in] from The source meshes. Nothing is copied if empty.
         * @param[in] to The target mesh, with its vertices already created.
         * @param[in] builder The builder of the target mesh.
         * @param[in] new_to_old For each target vertex, its source mesh index
         * in from and vertex in this mesh, or a mesh index NO_ID for a vertex
         * without source: such a vertex keeps its value (the origin for a CRS
         * registered here) and the caller fills it.
         */
        template < typename MeshFrom, typename MeshTo, typename BuilderTo >
        void copy_common_coordinate_reference_systems(
            absl::Span< const std::reference_wrapper< const MeshFrom > > from,
            const MeshTo& to,
            BuilderTo& builder,
            absl::Span< const MeshVertexOrigin > new_to_old )
        {
            if( from.empty() )
            {
                return;
            }
            OpenGeodeMeshException::check_exception(
                new_to_old.size() == to.nb_vertices(), nullptr,
                OpenGeodeException::TYPE::data,
                "[copy_common_coordinate_reference_systems] The vertex "
                "mapping size (",
                new_to_old.size(),
                ") differs from the number of vertices of the target (",
                to.nb_vertices(), ")" );
            const std::string main_active_name{ to
                    .main_coordinate_reference_system_manager()
                    .active_coordinate_reference_system_name() };
            const auto kept_crs_name =
                [&main_active_name]( index_t dimension ) -> std::string_view {
                if( dimension == MeshTo::dim )
                {
                    return main_active_name;
                }
                return {};
            };
            copy_common_coordinate_reference_system_manager< 1 >(
                from, to, builder, new_to_old, kept_crs_name( 1 ) );
            copy_common_coordinate_reference_system_manager< 2 >(
                from, to, builder, new_to_old, kept_crs_name( 2 ) );
            copy_common_coordinate_reference_system_manager< 3 >(
                from, to, builder, new_to_old, kept_crs_name( 3 ) );
        }
    } // namespace internal
} // namespace geode
