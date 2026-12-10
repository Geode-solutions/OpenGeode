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

#include <array>
#include <memory>
#include <string_view>

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/range.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>

/*
 * Checks shared by the tests of the conversions between a 2D and a 3D mesh:
 * a source mesh of dimension D has 4 vertices (see source_point), a second
 * CRS "shifted" in its main manager and an active CRS "other" in the manager
 * of the other dimension. A conversion uses axis 2 (coordinate 5 when a
 * coordinate is added).
 */
namespace crs_conversion_checks
{
    static constexpr geode::index_t NB_VERTICES{ 4 };
    static constexpr double ADDED_COORDINATE{ 5 };

    template < geode::index_t dimension, typename Mesh >
    const geode::CoordinateReferenceSystemManager< dimension >& crs_manager(
        const Mesh& mesh )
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

    template < geode::index_t dimension, typename Builder >
    geode::CoordinateReferenceSystemManagerBuilder< dimension >
        crs_manager_builder( Builder& builder )
    {
        if constexpr( dimension == 2 )
        {
            return builder.coordinate_reference_system_manager_builder2D();
        }
        else
        {
            return builder.coordinate_reference_system_manager_builder3D();
        }
    }

    template < geode::index_t dimension >
    geode::Point< dimension > source_point( geode::index_t vertex )
    {
        static constexpr std::array< std::array< double, 2 >, NB_VERTICES >
            COORDINATES{ { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } } };
        geode::Point< dimension > point;
        point.set_value( 0, COORDINATES[vertex][0] );
        point.set_value( 1, COORDINATES[vertex][1] );
        if constexpr( dimension == 3 )
        {
            point.set_value( 2, 7 );
        }
        return point;
    }

    template < geode::index_t dimension >
    geode::Point< dimension > shifted_point( geode::index_t vertex )
    {
        auto point = source_point< dimension >( vertex );
        for( const auto axis : geode::LRange{ dimension } )
        {
            point.set_value( axis, point.value( axis ) + 10 );
        }
        return point;
    }

    template < geode::index_t dimension >
    geode::Point< dimension > other_point( geode::index_t vertex )
    {
        geode::Point< dimension > point;
        for( const auto axis : geode::LRange{ dimension } )
        {
            point.set_value( axis, 100. * ( axis + 1 ) + vertex );
        }
        return point;
    }

    /*
     * Point of a vertex in the target main CRS after a conversion of
     * dimension.
     */
    template < geode::index_t dimension >
    geode::Point< dimension > converted_point( geode::index_t vertex )
    {
        geode::Point< dimension > point;
        const auto source = source_point< 2 >( vertex );
        point.set_value( 0, source.value( 0 ) );
        point.set_value( 1, source.value( 1 ) );
        if constexpr( dimension == 3 )
        {
            point.set_value( 2, ADDED_COORDINATE );
        }
        return point;
    }

    /*
     * Add the CRSs "shifted" and "other" to a mesh whose vertices were
     * created with source_point.
     */
    template < typename Mesh, typename Builder >
    void add_crss( Mesh& mesh, Builder& builder )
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
        auto other_builder = crs_manager_builder< other_dimension >( builder );
        other_builder.register_coordinate_reference_system( "other",
            std::make_shared<
                geode::AttributeCoordinateReferenceSystem< other_dimension > >(
                mesh.vertex_attribute_manager(), "other" ) );
        other_builder.set_active_coordinate_reference_system( "other" );
        for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
        {
            main_builder.coordinate_reference_system( "shifted" )
                .set_point( vertex, shifted_point< dimension >( vertex ) );
            other_builder.coordinate_reference_system( "other" ).set_point(
                vertex, other_point< other_dimension >( vertex ) );
        }
    }

    template < geode::index_t dimension >
    void check_flags( const geode::AttributeManager& attributes,
        const geode::CoordinateReferenceSystemManager< dimension >& manager,
        bool is_main,
        std::string_view context )
    {
        for( const auto& name : manager.coordinate_reference_system_names() )
        {
            const auto& crs = dynamic_cast<
                const geode::AttributeCoordinateReferenceSystem< dimension >& >(
                manager.find_coordinate_reference_system( name ) );
            const auto properties =
                attributes.find_generic_attribute( crs.attribute_id() )
                    ->properties();
            const auto expected =
                !is_main
                || name != manager.active_coordinate_reference_system_name();
            geode::OpenGeodeMeshException::test(
                properties.interpolable == expected && !properties.transferable,
                "[Test] ", context, ": wrong flags of ", dimension, "D CRS ",
                name );
        }
    }

    /*
     * Check a mesh converted from a mesh of the other dimension built with
     * add_crss: the target main CRS "points" holds the projected points, the
     * CRS "other" of the source is in the target main manager, and the source
     * main manager ("points" and "shifted") is in the target manager of the
     * source dimension, stored in an attribute of unique name.
     */
    template < typename Mesh >
    void check_converted( const Mesh& result, std::string_view context )
    {
        static constexpr auto dimension = Mesh::dim;
        static constexpr geode::index_t source_dimension =
            dimension == 2 ? 3 : 2;
        const auto& main = result.main_coordinate_reference_system_manager();
        const auto& source_manager = crs_manager< source_dimension >( result );
        geode::OpenGeodeMeshException::test(
            result.nb_vertices() == NB_VERTICES
                && main.nb_coordinate_reference_systems() == 2
                && main.active_coordinate_reference_system_name() == "points"
                && main.coordinate_reference_system_exists( "other" ),
            "[Test] ", context, ": wrong CRSs in the target main manager" );
        geode::OpenGeodeMeshException::test(
            source_manager.nb_coordinate_reference_systems() == 2
                && source_manager.active_coordinate_reference_system_name()
                       == "points"
                && source_manager.coordinate_reference_system_exists(
                    "shifted" ),
            "[Test] ", context,
            ": wrong CRSs in the target manager of the source dimension" );
        geode::OpenGeodeMeshException::test(
            result.coordinate_reference_system_manager1D()
                    .nb_coordinate_reference_systems()
                == 0,
            "[Test] ", context, ": no 1D CRS expected" );
        const auto& attributes = result.vertex_attribute_manager();
        const auto points_ids =
            attributes.attribute_ids_matching_name( "points" );
        const auto& source_points =
            dynamic_cast< const geode::AttributeCoordinateReferenceSystem<
                source_dimension >& >(
                source_manager.find_coordinate_reference_system( "points" ) );
        geode::OpenGeodeMeshException::test(
            points_ids.has_value() && points_ids->size() == 1
                && source_points.attribute_name() != "points",
            "[Test] ", context,
            ": the copied CRS \"points\" should have an attribute of unique "
            "name" );
        for( const auto vertex : geode::Range{ NB_VERTICES } )
        {
            geode::OpenGeodeMeshException::test(
                result.point( vertex ) == converted_point< dimension >( vertex )
                    && main.find_coordinate_reference_system( "other" ).point(
                           vertex )
                           == other_point< dimension >( vertex )
                    && source_points.point( vertex )
                           == source_point< source_dimension >( vertex )
                    && source_manager
                               .find_coordinate_reference_system( "shifted" )
                               .point( vertex )
                           == shifted_point< source_dimension >( vertex ),
                "[Test] ", context, ": wrong CRS values on vertex ", vertex );
        }
        check_flags( attributes, main, true, context );
        check_flags( attributes, source_manager, false, context );
    }
} // namespace crs_conversion_checks
