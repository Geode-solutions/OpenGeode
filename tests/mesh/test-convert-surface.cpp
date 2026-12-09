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

#include <geode/tests/common.hpp>

#include <absl/algorithm/container.h>

#include <geode/basic/assert.hpp>
#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/variable_attribute.hpp>

#include <geode/geometry/point.hpp>
#include <geode/geometry/vector.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/grid_coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/builder/regular_grid_surface_builder.hpp>
#include <geode/mesh/builder/surface_mesh_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/light_regular_grid.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/core/polygonal_surface.hpp>
#include <geode/mesh/core/regular_grid_surface.hpp>
#include <geode/mesh/core/triangulated_surface.hpp>
#include <geode/mesh/io/polygonal_surface_output.hpp>
#include <geode/mesh/io/regular_grid_input.hpp>
#include <geode/mesh/io/triangulated_surface_input.hpp>
#include <geode/mesh/io/triangulated_surface_output.hpp>

#include <geode/mesh/helpers/convert_surface_mesh.hpp>
#include <geode/mesh/helpers/internal/grid_coordinate_reference_systems.hpp>

#include "crs-conversion-checks.hpp"
#include "grid-crs-checks.hpp"

void convert_surface_dimension()
{
    const auto surface2d_filename =
        absl::StrCat( geode::DATA_PATH, "3patches.og_tsf2d" );
    const auto surface2d = geode::load_one(
        geode::load_triangulated_surface< 2 >( surface2d_filename ),
        surface2d_filename );
    const auto surface3d =
        geode::convert_triangulated_surface2d_into_3d( *surface2d, 2, 0. );
    geode::OpenGeodeMeshException::test(
        surface2d->nb_vertices() == surface3d->nb_vertices(),
        "Number of vertices in TriangulatedSurface3D is not "
        "correct" );
    geode::OpenGeodeMeshException::test(
        surface2d->nb_polygons() == surface3d->nb_polygons(),
        "Number of polygons in TriangulatedSurface3D is not "
        "correct" );

    const auto surface_mesh3d =
        geode::convert_surface_mesh2d_into_3d( *surface2d, 2, 0. );
    geode::OpenGeodeMeshException::test(
        surface2d->nb_vertices() == surface_mesh3d->nb_vertices(),
        "Number of vertices in SurfaceMesh3D is not "
        "correct" );
    geode::OpenGeodeMeshException::test(
        surface2d->nb_polygons() == surface_mesh3d->nb_polygons(),
        "Number of polygons in SurfaceMesh3D is not "
        "correct" );

    const auto converted_surface2d =
        geode::convert_triangulated_surface3d_into_2d( *surface3d, 2 );
    geode::OpenGeodeMeshException::test(
        surface2d->nb_vertices() == converted_surface2d->nb_vertices(),
        "Number of vertices in re-converted TriangulatedSurface2D "
        "is not correct" );
    geode::OpenGeodeMeshException::test(
        surface2d->nb_polygons() == converted_surface2d->nb_polygons(),
        "Number of polygons in re-converted TriangulatedSurface2D "
        "is not correct" );
}

void convert_grid_to_surface()
{
    geode::LightRegularGrid2D grid{ geode::Point2D{ { 1, 2 } }, { 5, 6 },
        { 1, 1 } };
    const auto converted_grid2d =
        geode::convert_grid_into_triangulated_surface( grid );
    const std::array< geode::index_t, 4 > cells_to_densify{ 5, 11, 12, 13 };
    const auto converted_grid2d_densified =
        geode::convert_grid_into_densified_triangulated_surface(
            grid, cells_to_densify );
    geode::OpenGeodeMeshException::test(
        converted_grid2d->nb_polygons() == grid.nb_cells() * 2,
        "Number of polygons in TriangulatedSurface2D from grid is not "
        "correct." );
    geode::OpenGeodeMeshException::test(
        converted_grid2d_densified->nb_polygons()
            == grid.nb_cells() * 2 + 2 * cells_to_densify.size(),
        "Number of polygons in TriangulatedSurface2D from grid is not "
        "correct." );

    geode::Logger::debug( "Triangulated surface from created RegularGrid" );
    auto mesh_grid = geode::RegularGrid2D::create();
    auto builder = geode::RegularGridBuilder2D::create( *mesh_grid );
    builder->initialize_grid( geode::Point2D{ { 1, 1.5 } }, { 5, 5 }, 5 );
    const auto tri_surf_from_mesh_grid_1 =
        geode::convert_surface_mesh_into_triangulated_surface( *mesh_grid );
    const auto tri_surf_from_mesh_grid_2 =
        geode::convert_grid_into_triangulated_surface( *mesh_grid );

    geode::Logger::debug( "Triangulated surface from old RegularGrid" );
    const auto old_regular_grid_filename =
        absl::StrCat( geode::DATA_PATH, "old_regular_grid.og_rgd2d" );
    const auto old_regular_grid = geode::load_one(
        geode::load_regular_grid< 2 >( old_regular_grid_filename ),
        old_regular_grid_filename );
    const auto old_regular_grid_surface =
        geode::convert_grid_into_triangulated_surface( *old_regular_grid );
    geode::AttributeProperties attribute_properties;
    attribute_properties.assignable = false;
    attribute_properties.interpolable = true;
    attribute_properties.transferable = true;
    geode::AttributeValues< geode::Point2D > attribute_values;
    attribute_values.default_value = geode::Point2D{};
    attribute_values.no_value = geode::Point2D{};
    auto test_attribute_id =
        old_regular_grid_surface->vertex_attribute_manager()
            .create_attribute< geode::VariableAttribute, geode::Point2D >(
                "test", attribute_values, attribute_properties );
    auto test_attribute =
        old_regular_grid_surface->vertex_attribute_manager()
            .find_attribute< geode::VariableAttribute, geode::Point2D >(
                test_attribute_id );
    const auto old_regular_grid_surface2 =
        geode::convert_surface_mesh_into_triangulated_surface(
            *old_regular_grid )
            .value();
    old_regular_grid_surface2->vertex_attribute_manager()
        .create_attribute< geode::VariableAttribute, geode::Point2D >(
            "test", test_attribute_id, attribute_values, attribute_properties );
    auto test_attribute2 =
        old_regular_grid_surface2->vertex_attribute_manager()
            .find_attribute< geode::VariableAttribute, geode::Point2D >(
                test_attribute_id );
}

void triangulate_surface()
{
    auto surface = geode::PolygonalSurface3D::create();
    auto builder = geode::SurfaceMeshBuilder3D::create( *surface );

    for( const auto i : geode::Range{ 10 } )
    {
        builder->create_point(
            geode::Point3D{ { i * 0.5, i * 0.5, i * 0.5 } } );
    }
    builder->create_point( geode::Point3D{ { 10, 0, 10 } } );
    std::vector< geode::index_t > polygon( surface->nb_vertices() );
    absl::c_iota( polygon, 0 );
    builder->create_polygon( polygon );
    geode::triangulate_surface_mesh( *surface, *builder );
    geode::save_polygonal_surface( *surface, "triangulated_surface.og_psf3d" );
    geode::OpenGeodeMeshException::test( surface->nb_polygons() == 9,
        "Number of polygons in TriangulatedSurface3D is not correct: ",
        surface->nb_polygons() );
}

void triangulate_surface_keeps_polygon_attributes()
{
    auto surface = geode::PolygonalSurface2D::create();
    auto builder = geode::SurfaceMeshBuilder2D::create( *surface );
    builder->create_point( geode::Point2D{ { 0, 0 } } );
    builder->create_point( geode::Point2D{ { 1, 0 } } );
    builder->create_point( geode::Point2D{ { 1, 1 } } );
    builder->create_point( geode::Point2D{ { 0, 1 } } );
    builder->create_point( geode::Point2D{ { 2, 0 } } );
    builder->create_polygon( { 0, 1, 2, 3 } );
    builder->create_polygon( { 1, 4, 2 } );
    builder->compute_polygon_adjacencies();
    geode::AttributeValues< int > values;
    values.default_value = -1;
    values.no_value = -1;
    geode::AttributeProperties properties;
    properties.assignable = true;
    properties.transferable = true;
    const auto attribute_id =
        surface->polygon_attribute_manager()
            .create_attribute< geode::VariableAttribute, int >(
                "id", values, properties );
    auto attribute =
        surface->polygon_attribute_manager()
            .find_attribute< geode::VariableAttribute, int >( attribute_id );
    attribute->set_value( 0, 42 );
    attribute->set_value( 1, 7 );
    geode::triangulate_surface_mesh( *surface, *builder );
    geode::OpenGeodeMeshException::test( surface->nb_polygons() == 3,
        "Wrong number of polygons after triangulation" );
    geode::index_t nb_42{ 0 };
    geode::index_t nb_7{ 0 };
    for( const auto p : geode::Range{ surface->nb_polygons() } )
    {
        const auto value = attribute->value( p );
        if( value == 42 )
        {
            nb_42++;
        }
        else if( value == 7 )
        {
            nb_7++;
        }
    }
    geode::OpenGeodeMeshException::test( nb_42 == 2 && nb_7 == 1,
        "Polygon attribute not propagated to triangles: ", nb_42,
        " triangles with 42 and ", nb_7, " with 7" );
}

template < geode::index_t dimension >
void check_crs_interpolable_flags( const geode::AttributeManager& attributes,
    const geode::CoordinateReferenceSystemManager< dimension >& manager,
    bool is_main )
{
    for( const auto& name : manager.coordinate_reference_system_names() )
    {
        const auto& crs = dynamic_cast<
            const geode::AttributeCoordinateReferenceSystem< dimension >& >(
            manager.find_coordinate_reference_system( name ) );
        const auto expected =
            !is_main
            || name != manager.active_coordinate_reference_system_name();
        geode::OpenGeodeMeshException::test(
            attributes.find_generic_attribute( crs.attribute_id() )
                    ->properties()
                    .interpolable
                == expected,
            "[Test] Wrong interpolable flag of ", dimension, "D CRS ", name );
    }
}

void convert_surface_keeps_crss()
{
    auto surface = geode::PolygonalSurface2D::create();
    auto builder = geode::SurfaceMeshBuilder2D::create( *surface );
    builder->create_point( geode::Point2D{ { 0, 0 } } );
    builder->create_point( geode::Point2D{ { 1, 0 } } );
    builder->create_point( geode::Point2D{ { 1, 1 } } );
    builder->create_point( geode::Point2D{ { 0, 1 } } );
    builder->create_polygon( { 0, 1, 2 } );
    builder->create_polygon( { 0, 2, 3 } );
    builder->compute_polygon_adjacencies();
    auto main_builder =
        builder->main_coordinate_reference_system_manager_builder();
    main_builder.register_coordinate_reference_system( "shifted",
        std::make_shared< geode::AttributeCoordinateReferenceSystem2D >(
            surface->vertex_attribute_manager(), "shifted" ) );
    auto builder3d = builder->coordinate_reference_system_manager_builder3D();
    builder3d.register_coordinate_reference_system( "elevation",
        std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
            surface->vertex_attribute_manager(), "elevation" ) );
    builder3d.set_active_coordinate_reference_system( "elevation" );
    for( const auto v : geode::Range{ surface->nb_vertices() } )
    {
        const auto& point = surface->point( v );
        main_builder.coordinate_reference_system( "shifted" )
            .set_point( v, point + geode::Point2D{ { 10, 10 } } );
        builder3d.coordinate_reference_system( "elevation" )
            .set_point( v, geode::Point3D{ { point.value( 0 ), point.value( 1 ),
                               static_cast< double >( v ) } } );
    }
    const auto triangulated =
        geode::convert_surface_mesh_into_triangulated_surface( *surface );
    geode::OpenGeodeMeshException::test(
        triangulated.has_value(), "[Test] Surface should be triangulated" );
    const auto& result = *triangulated.value();
    const auto& main = result.main_coordinate_reference_system_manager();
    const auto& manager3d = result.coordinate_reference_system_manager3D();
    geode::OpenGeodeMeshException::test(
        main.nb_coordinate_reference_systems() == 2
            && main.coordinate_reference_system_exists( "shifted" )
            && main.active_coordinate_reference_system_name() == "points",
        "[Test] Conversion should keep every 2D CRS" );
    geode::OpenGeodeMeshException::test(
        manager3d.nb_coordinate_reference_systems() == 1
            && manager3d.active_coordinate_reference_system_name()
                   == "elevation",
        "[Test] Conversion should keep the 3D CRS of a 2D surface" );
    for( const auto v : geode::Range{ surface->nb_vertices() } )
    {
        geode::OpenGeodeMeshException::test(
            result.point( v ) == surface->point( v )
                && main.find_coordinate_reference_system( "shifted" ).point( v )
                       == surface->main_coordinate_reference_system_manager()
                           .find_coordinate_reference_system( "shifted" )
                           .point( v )
                && manager3d.active_coordinate_reference_system().point( v )
                       == surface->coordinate_reference_system_manager3D()
                           .active_coordinate_reference_system()
                           .point( v ),
            "[Test] Wrong CRS values on vertex ", v, " after conversion" );
    }
    check_crs_interpolable_flags(
        result.vertex_attribute_manager(), main, true );
    check_crs_interpolable_flags(
        result.vertex_attribute_manager(), manager3d, false );
}

template < typename Surface >
std::unique_ptr< Surface > create_surface_with_crss()
{
    auto surface = Surface::create();
    auto builder =
        geode::SurfaceMeshBuilder< Surface::dim >::create( *surface );
    for( const auto vertex :
        geode::Range{ crs_conversion_checks::NB_VERTICES } )
    {
        builder->create_point(
            crs_conversion_checks::source_point< Surface::dim >( vertex ) );
    }
    builder->create_polygon( { 0, 1, 2 } );
    builder->create_polygon( { 0, 2, 3 } );
    builder->compute_polygon_adjacencies();
    crs_conversion_checks::add_crss( *surface, *builder );
    return surface;
}

void convert_surface_dimension_keeps_crss()
{
    constexpr auto axis_coordinate = crs_conversion_checks::ADDED_COORDINATE;
    const auto triangulated2d =
        create_surface_with_crss< geode::TriangulatedSurface2D >();
    const auto polygonal2d =
        create_surface_with_crss< geode::PolygonalSurface2D >();
    const auto triangulated3d =
        create_surface_with_crss< geode::TriangulatedSurface3D >();
    const auto polygonal3d =
        create_surface_with_crss< geode::PolygonalSurface3D >();
    const auto converted_triangulated3d =
        geode::convert_triangulated_surface2d_into_3d(
            *triangulated2d, 2, axis_coordinate );
    crs_conversion_checks::check_converted(
        *converted_triangulated3d, "TriangulatedSurface2D into 3D" );
    crs_conversion_checks::check_converted(
        *geode::convert_polygonal_surface2d_into_3d(
            *polygonal2d, 2, axis_coordinate ),
        "PolygonalSurface2D into 3D" );
    crs_conversion_checks::check_converted(
        *geode::convert_surface_mesh2d_into_3d(
            *polygonal2d, 2, axis_coordinate ),
        "SurfaceMesh2D into 3D" );
    crs_conversion_checks::check_converted(
        *geode::convert_triangulated_surface3d_into_2d( *triangulated3d, 2 ),
        "TriangulatedSurface3D into 2D" );
    crs_conversion_checks::check_converted(
        *geode::convert_polygonal_surface3d_into_2d( *polygonal3d, 2 ),
        "PolygonalSurface3D into 2D" );
    crs_conversion_checks::check_converted(
        *geode::convert_surface_mesh3d_into_2d( *polygonal3d, 2 ),
        "SurfaceMesh3D into 2D" );

    const auto filename = "converted_crss.og_tsf3d";
    geode::save_triangulated_surface( *converted_triangulated3d, filename );
    crs_conversion_checks::check_converted(
        *geode::load_one(
            geode::load_triangulated_surface< 3 >( filename ), filename ),
        "Reloaded TriangulatedSurface2D into 3D" );
}

void densify_grid_cells_validation()
{
    geode::LightRegularGrid2D grid{ geode::Point2D{ { 0, 0 } }, { 3, 3 },
        { 1, 1 } };
    const std::array< geode::index_t, 1 > single{ 4 };
    const auto reference =
        geode::convert_grid_into_densified_triangulated_surface( grid, single );
    const std::array< geode::index_t, 2 > duplicated{ 4, 4 };
    const auto densified =
        geode::convert_grid_into_densified_triangulated_surface(
            grid, duplicated );
    geode::OpenGeodeMeshException::test(
        densified->nb_vertices() == reference->nb_vertices()
            && densified->nb_polygons() == reference->nb_polygons(),
        "Duplicated cells to densify should be densified once" );
    const std::array< geode::index_t, 1 > out_of_range{ grid.nb_cells() };
    bool has_thrown{ false };
    try
    {
        const auto result =
            geode::convert_grid_into_densified_triangulated_surface(
                grid, out_of_range );
    }
    catch( const geode::OpenGeodeException& )
    {
        has_thrown = true;
    }
    geode::OpenGeodeMeshException::test(
        has_thrown, "Out of range cell to densify should throw" );
}

void convert_grids_keep_crss()
{
    const std::array< geode::index_t, 2 > cells_to_densify{ 0, 4 };
    geode::LightRegularGrid2D light_grid{ geode::Point2D{ { 1, 2 } }, { 3, 2 },
        { 1., 2. } };
    grid_crs_checks::add_rotated_crs( light_grid );
    grid_crs_checks::check_light_grid_crss( light_grid,
        *geode::convert_grid_into_triangulated_surface( light_grid ),
        "LightRegularGrid into TriangulatedSurface" );
    grid_crs_checks::check_light_grid_crss( light_grid,
        *geode::convert_grid_into_densified_triangulated_surface(
            light_grid, cells_to_densify ),
        "LightRegularGrid into densified TriangulatedSurface" );
    grid_crs_checks::check_light_grid_crss( light_grid,
        *geode::convert_grid_into_polygonal_surface( light_grid ),
        "LightRegularGrid into PolygonalSurface" );

    auto grid = geode::RegularGrid2D::create();
    auto builder = geode::RegularGridBuilder2D::create( *grid );
    builder->initialize_grid( geode::Point2D{ { 1, 2 } }, { 3, 2 }, 1.5 );
    grid_crs_checks::add_attribute_crss( *grid, *builder );
    grid_crs_checks::check_regular_grid_crss(
        *geode::convert_grid_into_triangulated_surface( *grid ),
        "RegularGrid into TriangulatedSurface" );
    grid_crs_checks::check_regular_grid_crss(
        *geode::convert_grid_into_densified_triangulated_surface(
            *grid, cells_to_densify ),
        "RegularGrid into densified TriangulatedSurface" );
    grid_crs_checks::check_regular_grid_crss(
        *geode::convert_grid_into_polygonal_surface( *grid ),
        "RegularGrid into PolygonalSurface" );
    grid_crs_checks::check_regular_grid_crss(
        *geode::convert_surface_mesh_into_triangulated_surface( *grid ).value(),
        "RegularGrid surface into TriangulatedSurface" );
}

void convert_surface_keeps_other_active_crs()
{
    auto surface = geode::PolygonalSurface2D::create();
    auto builder = geode::SurfaceMeshBuilder2D::create( *surface );
    for( const auto vertex :
        geode::Range{ crs_conversion_checks::NB_VERTICES } )
    {
        builder->create_point(
            crs_conversion_checks::source_point< 2 >( vertex ) );
    }
    builder->create_polygon( { 0, 1, 2 } );
    builder->create_polygon( { 0, 2, 3 } );
    builder->compute_polygon_adjacencies();
    auto main_builder =
        builder->main_coordinate_reference_system_manager_builder();
    main_builder.register_coordinate_reference_system( "shifted",
        std::make_shared< geode::AttributeCoordinateReferenceSystem2D >(
            surface->vertex_attribute_manager(), "shifted" ) );
    for( const auto vertex : geode::Range{ surface->nb_vertices() } )
    {
        main_builder.coordinate_reference_system( "shifted" )
            .set_point(
                vertex, crs_conversion_checks::shifted_point< 2 >( vertex ) );
    }
    main_builder.set_active_coordinate_reference_system( "shifted" );
    const auto triangulated =
        geode::convert_surface_mesh_into_triangulated_surface( *surface );
    geode::OpenGeodeMeshException::test(
        triangulated.has_value(), "[Test] Surface should be triangulated" );
    const auto& result = *triangulated.value();
    const auto& main = result.main_coordinate_reference_system_manager();
    geode::OpenGeodeMeshException::test(
        main.nb_coordinate_reference_systems() == 2
            && main.active_coordinate_reference_system_name() == "shifted"
            && main.coordinate_reference_system_exists( "points" ),
        "[Test] Conversion should keep both CRSs and the source active CRS" );
    for( const auto vertex : geode::Range{ surface->nb_vertices() } )
    {
        geode::OpenGeodeMeshException::test(
            result.point( vertex )
                    == crs_conversion_checks::shifted_point< 2 >( vertex )
                && main.find_coordinate_reference_system( "points" )
                           .point( vertex )
                       == crs_conversion_checks::source_point< 2 >( vertex ),
            "[Test] Wrong CRS values on vertex ", vertex,
            " after conversion with another active CRS" );
    }
    crs_conversion_checks::check_flags( result.vertex_attribute_manager(), main,
        true, "conversion with another active CRS" );
}

void convert_light_grid_keeps_other_active_crs()
{
    const std::array< geode::index_t, 2 > cells_to_densify{ 0, 4 };
    geode::LightRegularGrid2D light_grid{ geode::Point2D{ { 1, 2 } }, { 3, 2 },
        { 1., 2. } };
    grid_crs_checks::add_rotated_crs( light_grid );
    const auto points_system = light_grid.grid_coordinate_system();
    geode::GridCoordinateReferenceSystemManagerBuilder2D{ light_grid }
        .set_active_coordinate_reference_system( "rotated" );
    grid_crs_checks::check_light_grid_crss_rotated_active( light_grid,
        points_system,
        *geode::convert_grid_into_triangulated_surface( light_grid ),
        "LightRegularGrid with active rotated CRS into TriangulatedSurface" );
    grid_crs_checks::check_light_grid_crss_rotated_active( light_grid,
        points_system,
        *geode::convert_grid_into_densified_triangulated_surface(
            light_grid, cells_to_densify ),
        "LightRegularGrid with active rotated CRS into densified "
        "TriangulatedSurface" );
    grid_crs_checks::check_light_grid_crss_rotated_active( light_grid,
        points_system,
        *geode::convert_grid_into_polygonal_surface( light_grid ),
        "LightRegularGrid with active rotated CRS into PolygonalSurface" );
}

void grid_crs_copy_deletes_attributes()
{
    geode::LightRegularGrid2D light_grid{ geode::Point2D{ { 1, 2 } }, { 3, 2 },
        { 1., 2. } };
    auto point_set = geode::PointSet2D::create();
    auto builder = geode::PointSetBuilder2D::create( *point_set );
    builder->create_vertices( light_grid.nb_grid_vertices() );
    auto& attributes = point_set->vertex_attribute_manager();
    builder->main_coordinate_reference_system_manager_builder()
        .register_coordinate_reference_system( "stale",
            std::make_shared< geode::AttributeCoordinateReferenceSystem2D >(
                attributes, "stale" ) );
    std::vector< geode::index_t > new_to_old( light_grid.nb_grid_vertices() );
    absl::c_iota( new_to_old, 0 );
    geode::internal::copy_grid_coordinate_reference_systems(
        light_grid, *point_set, *builder, new_to_old );
    geode::OpenGeodeMeshException::test(
        !point_set->main_coordinate_reference_system_manager()
                .coordinate_reference_system_exists( "stale" )
            && !attributes.attribute_ids_matching_name( "stale" ).has_value(),
        "[Test] Grid CRS copy should delete the target CRSs absent from the "
        "grid with their attributes" );
}

void test()
{
    geode::OpenGeodeMeshLibrary::initialize();
    geode::Logger::set_level( geode::Logger::LEVEL::debug );
    convert_surface_dimension();
    convert_grid_to_surface();
    triangulate_surface();
    triangulate_surface_keeps_polygon_attributes();
    convert_surface_keeps_crss();
    convert_surface_dimension_keeps_crss();
    densify_grid_cells_validation();
    convert_grids_keep_crss();
    convert_surface_keeps_other_active_crs();
    convert_light_grid_keeps_other_active_crs();
    grid_crs_copy_deletes_attributes();
}

OPENGEODE_TEST( "convert-surface" )