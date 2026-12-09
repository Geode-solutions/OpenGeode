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

#include <geode/geometry/coordinate_system.hpp>
#include <geode/geometry/point.hpp>
#include <geode/geometry/vector.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/grid_coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/grid.hpp>
#include <geode/mesh/core/grid_coordinate_reference_system.hpp>
#include <geode/mesh/core/light_regular_grid.hpp>

#include "crs-conversion-checks.hpp"

/*
 * Checks shared by the tests of the conversions of grids into meshes:
 * a LightRegularGrid gets a second grid CRS "rotated", a RegularGrid gets a
 * CRS "shifted" in its main manager and an active CRS "mapped" in the
 * manager of the other dimension (2D or 3D). Every CRS is an affine function
 * of the grid points, so that the values of the vertices created at cell or
 * facet barycenters are known.
 */
namespace grid_crs_checks
{
    template < geode::index_t dimension >
    geode::CoordinateSystem< dimension > rotated_coordinate_system()
    {
        geode::Point< dimension > origin;
        std::array< geode::Vector< dimension >, dimension > directions;
        for( const auto axis : geode::LRange{ dimension } )
        {
            origin.set_value( axis, 100. * ( axis + 1 ) );
        }
        directions[0].set_value( 1, 1 );
        directions[1].set_value( 0, -2 );
        if constexpr( dimension == 3 )
        {
            directions[2].set_value( 2, 3 );
        }
        return { std::move( directions ), std::move( origin ) };
    }

    template < geode::index_t dimension >
    void add_rotated_crs( geode::LightRegularGrid< dimension >& grid )
    {
        geode::GridCoordinateReferenceSystemManagerBuilder< dimension >{ grid }
            .register_coordinate_reference_system( "rotated",
                std::make_shared<
                    geode::GridCoordinateReferenceSystem< dimension > >(
                    rotated_coordinate_system< dimension >() ) );
    }

    /*
     * Check a mesh converted from a LightRegularGrid with add_rotated_crs:
     * its main manager has its points and "rotated", whose values are the
     * vertex coordinates in the rotated coordinate system.
     */
    template < typename Mesh >
    void check_light_grid_crss( const geode::Grid< Mesh::dim >& grid,
        const Mesh& mesh,
        std::string_view context )
    {
        static constexpr auto dimension = Mesh::dim;
        const auto& main = mesh.main_coordinate_reference_system_manager();
        geode::OpenGeodeMeshException::test(
            main.nb_coordinate_reference_systems() == 2
                && main.active_coordinate_reference_system_name() == "points"
                && main.coordinate_reference_system_exists( "rotated" ),
            "[Test] ", context, ": wrong CRSs in the main manager" );
        geode::OpenGeodeMeshException::test(
            mesh.coordinate_reference_system_manager1D()
                        .nb_coordinate_reference_systems()
                    + mesh.coordinate_reference_system_manager2D()
                        .nb_coordinate_reference_systems()
                    + mesh.coordinate_reference_system_manager3D()
                        .nb_coordinate_reference_systems()
                == 2,
            "[Test] ", context, ": no CRS expected in the other managers" );
        const auto rotated = rotated_coordinate_system< dimension >();
        const auto& crs = main.find_coordinate_reference_system( "rotated" );
        for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
        {
            const auto grid_coordinates =
                grid.grid_coordinate_system().coordinates(
                    mesh.point( vertex ) );
            geode::OpenGeodeMeshException::test(
                crs.point( vertex ).inexact_equal(
                    rotated.global_coordinates( grid_coordinates ) ),
                "[Test] ", context, ": wrong rotated point on vertex ",
                vertex );
        }
        crs_conversion_checks::check_flags(
            mesh.vertex_attribute_manager(), main, true, context );
    }

    /*
     * Check a mesh converted from a LightRegularGrid with add_rotated_crs
     * whose active grid CRS is "rotated": the mesh main active CRS is
     * "rotated" (the mesh points), and "points" has the vertex coordinates
     * in the given coordinate system of the grid CRS "points".
     */
    template < typename Mesh >
    void check_light_grid_crss_rotated_active(
        const geode::Grid< Mesh::dim >& grid,
        const geode::CoordinateSystem< Mesh::dim >& points_system,
        const Mesh& mesh,
        std::string_view context )
    {
        static constexpr auto dimension = Mesh::dim;
        const auto& main = mesh.main_coordinate_reference_system_manager();
        geode::OpenGeodeMeshException::test(
            main.nb_coordinate_reference_systems() == 2
                && main.active_coordinate_reference_system_name() == "rotated"
                && main.coordinate_reference_system_exists( "points" ),
            "[Test] ", context,
            ": the grid active CRS should be the main active CRS" );
        const auto rotated = rotated_coordinate_system< dimension >();
        const auto& points = main.find_coordinate_reference_system( "points" );
        for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
        {
            const auto grid_coordinates =
                grid.grid_coordinate_system().coordinates(
                    mesh.point( vertex ) );
            geode::OpenGeodeMeshException::test(
                mesh.point( vertex ).inexact_equal(
                    rotated.global_coordinates( grid_coordinates ) )
                    && points.point( vertex ).inexact_equal(
                        points_system.global_coordinates( grid_coordinates ) ),
                "[Test] ", context, ": wrong CRS values on vertex ", vertex );
        }
        crs_conversion_checks::check_flags(
            mesh.vertex_attribute_manager(), main, true, context );
    }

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

    /*
     * Add the CRSs "shifted" and "mapped" to a RegularGrid.
     */
    template < typename Grid, typename Builder >
    void add_attribute_crss( const Grid& grid, Builder& builder )
    {
        static constexpr auto dimension = Grid::dim;
        static constexpr geode::index_t other_dimension =
            dimension == 2 ? 3 : 2;
        auto main_builder =
            builder.main_coordinate_reference_system_manager_builder();
        main_builder.register_coordinate_reference_system( "shifted",
            std::make_shared<
                geode::AttributeCoordinateReferenceSystem< dimension > >(
                grid.vertex_attribute_manager(), "shifted" ) );
        auto other_builder =
            crs_conversion_checks::crs_manager_builder< other_dimension >(
                builder );
        other_builder.register_coordinate_reference_system( "mapped",
            std::make_shared<
                geode::AttributeCoordinateReferenceSystem< other_dimension > >(
                grid.vertex_attribute_manager(), "mapped" ) );
        other_builder.set_active_coordinate_reference_system( "mapped" );
        for( const auto vertex : geode::Range{ grid.nb_vertices() } )
        {
            const auto& point = grid.point( vertex );
            main_builder.coordinate_reference_system( "shifted" )
                .set_point( vertex, shifted_point( point ) );
            other_builder.coordinate_reference_system( "mapped" )
                .set_point( vertex, mapped_point( point ) );
        }
    }

    /*
     * Check a mesh converted from a RegularGrid with add_attribute_crss.
     */
    template < typename Mesh >
    void check_regular_grid_crss( const Mesh& mesh, std::string_view context )
    {
        static constexpr auto dimension = Mesh::dim;
        static constexpr geode::index_t other_dimension =
            dimension == 2 ? 3 : 2;
        const auto& main = mesh.main_coordinate_reference_system_manager();
        const auto& other =
            crs_conversion_checks::crs_manager< other_dimension >( mesh );
        geode::OpenGeodeMeshException::test(
            main.nb_coordinate_reference_systems() == 2
                && main.active_coordinate_reference_system_name() == "points"
                && main.coordinate_reference_system_exists( "shifted" ),
            "[Test] ", context, ": wrong CRSs in the main manager" );
        geode::OpenGeodeMeshException::test(
            other.nb_coordinate_reference_systems() == 1
                && other.active_coordinate_reference_system_name() == "mapped",
            "[Test] ", context, ": wrong CRSs in the other manager" );
        for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
        {
            const auto& point = mesh.point( vertex );
            geode::OpenGeodeMeshException::test(
                main.find_coordinate_reference_system( "shifted" )
                        .point( vertex )
                        .inexact_equal( shifted_point( point ) )
                    && other.active_coordinate_reference_system()
                        .point( vertex )
                        .inexact_equal( mapped_point( point ) ),
                "[Test] ", context, ": wrong CRS values on vertex ", vertex );
        }
        crs_conversion_checks::check_flags(
            mesh.vertex_attribute_manager(), main, true, context );
        crs_conversion_checks::check_flags(
            mesh.vertex_attribute_manager(), other, false, context );
    }
} // namespace grid_crs_checks
