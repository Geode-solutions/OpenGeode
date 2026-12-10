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

#include <memory>
#include <string_view>

#include <geode/basic/range.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/builder/solid_mesh_builder.hpp>
#include <geode/mesh/builder/surface_mesh_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/core/solid_mesh.hpp>
#include <geode/mesh/core/surface_mesh.hpp>

#include <geode/model/mixin/core/block.hpp>
#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/surface.hpp>

#include "../mesh/crs-conversion-checks.hpp"

/*
 * CRSs added to every component mesh of a model, as functions of the
 * component mesh points, so that the vertices shared by several components
 * have the same values: a CRS "shifted" in the main manager, an active CRS
 * "mapped" in the manager of the other dimension (2D or 3D), and a CRS
 * "extra" in the main manager of the first component of each type only.
 */
namespace model_crs_checks
{
    template < geode::index_t dimension >
    geode::Point< dimension > shifted_point(
        const geode::Point< dimension >& point )
    {
        auto shifted = point;
        for( const auto axis : geode::LRange{ dimension } )
        {
            shifted.set_value( axis, point.value( axis ) + 10 );
        }
        return shifted;
    }

    inline geode::Point3D mapped_point( const geode::Point2D& point )
    {
        return geode::Point3D{ { point.value( 0 ), point.value( 1 ),
            point.value( 0 ) + point.value( 1 ) } };
    }

    inline geode::Point2D mapped_point( const geode::Point3D& point )
    {
        return geode::Point2D{ { point.value( 0 ) + point.value( 2 ),
            point.value( 1 ) } };
    }

    template < typename Mesh, typename Builder >
    void add_component_crss( const Mesh& mesh, Builder& builder, bool extra )
    {
        static constexpr auto dimension = Mesh::dim;
        static constexpr geode::index_t other_dimension =
            dimension == 2 ? 3 : 2;
        auto main_builder =
            builder.main_coordinate_reference_system_manager_builder();
        main_builder.register_coordinate_reference_system( "shifted",
            std::make_shared<
                geode::AttributeCoordinateReferenceSystem< dimension > >(
                mesh.vertex_attribute_manager(), "shifted" ) );
        if( extra )
        {
            main_builder.register_coordinate_reference_system( "extra",
                std::make_shared<
                    geode::AttributeCoordinateReferenceSystem< dimension > >(
                    mesh.vertex_attribute_manager(), "extra" ) );
        }
        auto other_builder =
            crs_conversion_checks::crs_manager_builder< other_dimension >(
                builder );
        other_builder.register_coordinate_reference_system( "mapped",
            std::make_shared<
                geode::AttributeCoordinateReferenceSystem< other_dimension > >(
                mesh.vertex_attribute_manager(), "mapped" ) );
        other_builder.set_active_coordinate_reference_system( "mapped" );
        for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
        {
            const auto& point = mesh.point( vertex );
            main_builder.coordinate_reference_system( "shifted" )
                .set_point( vertex, shifted_point( point ) );
            other_builder.coordinate_reference_system( "mapped" )
                .set_point( vertex, mapped_point( point ) );
        }
    }

    /*!
     * Add the CRSs to every Corner, Line, Surface and Block mesh of a model.
     */
    template < typename Model, typename ModelBuilder >
    void add_model_crss( const Model& model, ModelBuilder& builder )
    {
        bool first{ true };
        for( const auto& corner : model.corners() )
        {
            add_component_crss(
                corner.mesh(), *builder.corner_mesh_builder( corner ), first );
            first = false;
        }
        first = true;
        for( const auto& line : model.lines() )
        {
            add_component_crss(
                line.mesh(), *builder.line_mesh_builder( line ), first );
            first = false;
        }
        first = true;
        for( const auto& surface : model.surfaces() )
        {
            add_component_crss( surface.mesh(),
                *builder.surface_mesh_builder( surface ), first );
            first = false;
        }
        if constexpr( Model::dim == 3 )
        {
            first = true;
            for( const auto& block : model.blocks() )
            {
                add_component_crss(
                    block.mesh(), *builder.block_mesh_builder( block ), first );
                first = false;
            }
        }
    }

    /*!
     * Set the active CRS of the main manager of every Corner, Line and
     * Surface (and Block) mesh of a model.
     */
    template < typename Model, typename ModelBuilder >
    void set_model_main_active_crs(
        const Model& model, ModelBuilder& builder, std::string_view name )
    {
        for( const auto& corner : model.corners() )
        {
            builder.corner_mesh_builder( corner )
                ->main_coordinate_reference_system_manager_builder()
                .set_active_coordinate_reference_system( name );
        }
        for( const auto& line : model.lines() )
        {
            builder.line_mesh_builder( line )
                ->main_coordinate_reference_system_manager_builder()
                .set_active_coordinate_reference_system( name );
        }
        for( const auto& surface : model.surfaces() )
        {
            builder.surface_mesh_builder( surface )
                ->main_coordinate_reference_system_manager_builder()
                .set_active_coordinate_reference_system( name );
        }
        if constexpr( Model::dim == 3 )
        {
            for( const auto& block : model.blocks() )
            {
                builder.block_mesh_builder( block )
                    ->main_coordinate_reference_system_manager_builder()
                    .set_active_coordinate_reference_system( name );
            }
        }
    }

    /*!
     * Check a mesh converted from a model built with add_model_crss whose
     * component meshes have "shifted" as main active CRS: "shifted" is the
     * main active CRS (the mesh points) and "points" keeps its values.
     */
    template < typename Mesh >
    void check_mesh_crss_shifted_active(
        const Mesh& mesh, std::string_view context )
    {
        static constexpr auto dimension = Mesh::dim;
        static constexpr geode::index_t other_dimension =
            dimension == 2 ? 3 : 2;
        const auto& main = mesh.main_coordinate_reference_system_manager();
        const auto& other =
            crs_conversion_checks::crs_manager< other_dimension >( mesh );
        geode::OpenGeodeModelException::test(
            main.nb_coordinate_reference_systems() == 2
                && main.active_coordinate_reference_system_name() == "shifted"
                && main.coordinate_reference_system_exists( "points" ),
            "[Test] ", context, ": wrong CRSs in the main manager" );
        geode::OpenGeodeModelException::test(
            other.nb_coordinate_reference_systems() == 1
                && other.active_coordinate_reference_system_name() == "mapped",
            "[Test] ", context, ": wrong CRSs in the other manager" );
        const auto& points = main.find_coordinate_reference_system( "points" );
        for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
        {
            const auto& point = points.point( vertex );
            geode::OpenGeodeModelException::test(
                mesh.point( vertex ) == shifted_point( point )
                    && other.active_coordinate_reference_system().point(
                           vertex )
                           == mapped_point( point ),
                "[Test] ", context, ": wrong CRS values on vertex ", vertex );
        }
        crs_conversion_checks::check_flags(
            mesh.vertex_attribute_manager(), main, true, context );
        crs_conversion_checks::check_flags(
            mesh.vertex_attribute_manager(), other, false, context );
    }

    /*!
     * Check a mesh converted from a model built with add_model_crss: the
     * CRSs common to every component ("shifted" and "mapped") are kept with
     * the active CRS of each manager, "extra" is dropped.
     */
    template < typename Mesh >
    void check_mesh_crss( const Mesh& mesh, std::string_view context )
    {
        static constexpr auto dimension = Mesh::dim;
        static constexpr geode::index_t other_dimension =
            dimension == 2 ? 3 : 2;
        const auto& main = mesh.main_coordinate_reference_system_manager();
        const auto& other =
            crs_conversion_checks::crs_manager< other_dimension >( mesh );
        geode::OpenGeodeModelException::test(
            main.nb_coordinate_reference_systems() == 2
                && main.active_coordinate_reference_system_name() == "points"
                && main.coordinate_reference_system_exists( "shifted" ),
            "[Test] ", context, ": wrong CRSs in the main manager" );
        geode::OpenGeodeModelException::test(
            other.nb_coordinate_reference_systems() == 1
                && other.active_coordinate_reference_system_name() == "mapped",
            "[Test] ", context, ": wrong CRSs in the other manager" );
        geode::OpenGeodeModelException::test(
            mesh.coordinate_reference_system_manager1D()
                    .nb_coordinate_reference_systems()
                == 0,
            "[Test] ", context, ": no 1D CRS expected" );
        for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
        {
            const auto& point = mesh.point( vertex );
            geode::OpenGeodeModelException::test(
                main.find_coordinate_reference_system( "shifted" )
                            .point( vertex )
                        == shifted_point( point )
                    && other.active_coordinate_reference_system().point(
                           vertex )
                           == mapped_point( point ),
                "[Test] ", context, ": wrong CRS values on vertex ", vertex );
        }
        crs_conversion_checks::check_flags(
            mesh.vertex_attribute_manager(), main, true, context );
        crs_conversion_checks::check_flags(
            mesh.vertex_attribute_manager(), other, false, context );
    }

    /*!
     * Check a component mesh converted vertex by vertex from another one of
     * the other dimension: every source CRS is in the target manager of
     * the same dimension with the same values, except the target main
     * active CRS.
     */
    template < geode::index_t crs_dimension,
        typename MeshFrom,
        typename MeshTo >
    void check_converted_manager(
        const MeshFrom& from, const MeshTo& to, std::string_view context )
    {
        const auto& source =
            crs_conversion_checks::crs_manager< crs_dimension >( from );
        const auto& target =
            crs_conversion_checks::crs_manager< crs_dimension >( to );
        const auto is_main = crs_dimension == MeshTo::dim;
        for( const auto& name : source.coordinate_reference_system_names() )
        {
            if( is_main
                && name == target.active_coordinate_reference_system_name() )
            {
                continue;
            }
            geode::OpenGeodeModelException::test(
                target.coordinate_reference_system_exists( name ), "[Test] ",
                context, ": missing ", crs_dimension, "D CRS ", name );
            const auto& source_crs =
                source.find_coordinate_reference_system( name );
            const auto& target_crs =
                target.find_coordinate_reference_system( name );
            for( const auto vertex : geode::Range{ to.nb_vertices() } )
            {
                geode::OpenGeodeModelException::test(
                    target_crs.point( vertex ) == source_crs.point( vertex ),
                    "[Test] ", context, ": wrong values of ", crs_dimension,
                    "D CRS ", name, " on vertex ", vertex );
            }
        }
        crs_conversion_checks::check_flags(
            to.vertex_attribute_manager(), target, is_main, context );
    }

    template < typename MeshFrom, typename MeshTo >
    void check_converted_component(
        const MeshFrom& from, const MeshTo& to, std::string_view context )
    {
        geode::OpenGeodeModelException::test(
            from.nb_vertices() == to.nb_vertices(), "[Test] ", context,
            ": wrong number of vertices" );
        check_converted_manager< 2 >( from, to, context );
        check_converted_manager< 3 >( from, to, context );
    }

    /*!
     * Check that a mesh only has the active CRS of its main manager.
     */
    template < typename Mesh >
    void check_only_main_active_crs(
        const Mesh& mesh, std::string_view context )
    {
        geode::OpenGeodeModelException::test(
            mesh.main_coordinate_reference_system_manager()
                        .nb_coordinate_reference_systems()
                    == 1
                && mesh.coordinate_reference_system_manager1D()
                               .nb_coordinate_reference_systems()
                           + mesh.coordinate_reference_system_manager2D()
                               .nb_coordinate_reference_systems()
                           + mesh.coordinate_reference_system_manager3D()
                               .nb_coordinate_reference_systems()
                       == 1,
            "[Test] ", context, ": only the main active CRS expected" );
    }
} // namespace model_crs_checks
