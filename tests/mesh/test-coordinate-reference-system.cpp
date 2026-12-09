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

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/variable_attribute.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/geode/geode_triangulated_surface_builder.hpp>
#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/geode/geode_triangulated_surface.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/helpers/internal/copy.hpp>
#include <geode/mesh/io/triangulated_surface_input.hpp>
#include <geode/mesh/io/triangulated_surface_output.hpp>

#include <geode/tests/common.hpp>

void test_names_stability()
{
    geode::CoordinateReferenceSystemManager3D crs_manager;
    geode::CoordinateReferenceSystemManagerBuilder3D crs_manager_builder{
        crs_manager
    };
    geode::AttributeManager att_manager;
    att_manager.resize( 1 );
    crs_manager_builder.register_coordinate_reference_system(
        "a", std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
                 att_manager, "a" ) );
    const auto names = crs_manager.coordinate_reference_system_names();
    for( const auto i : geode::Range{ 100 } )
    {
        const auto name = absl::StrCat( "crs_", i );
        crs_manager_builder.register_coordinate_reference_system( name,
            std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
                att_manager, name ) );
    }
    geode::OpenGeodeMeshException::test( names.size() == 1 && names[0] == "a",
        "[Test] CRS names should stay valid after other insertions" );
    geode::OpenGeodeMeshException::test(
        crs_manager.coordinate_reference_system_names().size() == 101,
        "[Test] Wrong number of CRS names" );
}

void test_deleted_active_crs()
{
    geode::CoordinateReferenceSystemManager3D crs_manager;
    geode::CoordinateReferenceSystemManagerBuilder3D crs_manager_builder{
        crs_manager
    };
    geode::AttributeManager att_manager;
    att_manager.resize( 1 );
    crs_manager_builder.register_coordinate_reference_system( "active",
        std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
            att_manager, "active" ) );
    crs_manager_builder.set_active_coordinate_reference_system( "active" );
    crs_manager_builder.delete_coordinate_reference_system( "active" );
    bool thrown{ false };
    try
    {
        const auto& crs = crs_manager.active_coordinate_reference_system();
        geode_unused( crs );
    }
    catch( const geode::OpenGeodeException& )
    {
        thrown = true;
    }
    geode::OpenGeodeMeshException::test(
        thrown, "[Test] Accessing a deleted active CRS should throw" );
}

void test_attribute_crs_not_transferable()
{
    geode::AttributeManager manager;
    manager.resize( 3 );
    geode::AttributeValues< geode::Point3D > values;
    values.default_value = geode::Point3D{};
    values.no_value = geode::Point3D{};
    const auto id =
        manager.create_attribute< geode::VariableAttribute, geode::Point3D >(
            "external", values, geode::AttributeProperties{} );
    geode::OpenGeodeMeshException::test(
        manager.find_generic_attribute( id )->properties().transferable,
        "[Test] External attribute should be transferable before CRS "
        "creation" );
    const geode::AttributeCoordinateReferenceSystem3D crs_by_uuid{ manager,
        id };
    geode::OpenGeodeMeshException::test(
        !manager.find_generic_attribute( id )->properties().transferable,
        "[Test] CRS attribute built from uuid should not be transferable" );
    const geode::AttributeCoordinateReferenceSystem3D crs_by_name{ manager,
        "by_name" };
    geode::OpenGeodeMeshException::test(
        !manager.find_generic_attribute( crs_by_name.attribute_id() )
            ->properties()
            .transferable,
        "[Test] CRS attribute built from name should not be transferable" );
}

template < geode::index_t dimension >
bool is_interpolable( const geode::AttributeManager& manager,
    const geode::CoordinateReferenceSystemManager< dimension >& crs_manager,
    std::string_view name )
{
    const auto& crs = dynamic_cast<
        const geode::AttributeCoordinateReferenceSystem< dimension >& >(
        crs_manager.find_coordinate_reference_system( name ) );
    return manager.find_generic_attribute( crs.attribute_id() )
        ->properties()
        .interpolable;
}

template < geode::index_t dimension >
void check_manager_interpolable_flags( const geode::AttributeManager& manager,
    const geode::CoordinateReferenceSystemManager< dimension >& crs_manager,
    bool is_main,
    std::string_view context )
{
    for( const auto& name : crs_manager.coordinate_reference_system_names() )
    {
        const auto* crs = dynamic_cast<
            const geode::AttributeCoordinateReferenceSystem< dimension >* >(
            &crs_manager.find_coordinate_reference_system( name ) );
        if( crs == nullptr )
        {
            continue;
        }
        const auto properties =
            manager.find_generic_attribute( crs->attribute_id() )->properties();
        const auto expected =
            !is_main
            || name != crs_manager.active_coordinate_reference_system_name();
        geode::OpenGeodeMeshException::test(
            properties.interpolable == expected, "[Test] ", context, ": ",
            dimension, "D CRS \"", name, "\" should ", expected ? "" : "not ",
            "be interpolable" );
        geode::OpenGeodeMeshException::test( !properties.transferable,
            "[Test] ", context, ": ", dimension, "D CRS \"", name,
            "\" should not be transferable" );
    }
}

template < typename Mesh >
void check_interpolable_flags( const Mesh& mesh, std::string_view context )
{
    const auto& manager = mesh.vertex_attribute_manager();
    check_manager_interpolable_flags( manager,
        mesh.coordinate_reference_system_manager1D(), Mesh::dim == 1, context );
    check_manager_interpolable_flags( manager,
        mesh.coordinate_reference_system_manager2D(), Mesh::dim == 2, context );
    check_manager_interpolable_flags( manager,
        mesh.coordinate_reference_system_manager3D(), Mesh::dim == 3, context );
}

std::unique_ptr< geode::TriangulatedSurface3D > create_surface_with_extra_crss()
{
    auto surface = geode::TriangulatedSurface3D::create(
        geode::OpenGeodeTriangulatedSurface3D::impl_name_static() );
    auto builder = geode::TriangulatedSurfaceBuilder3D::create( *surface );
    builder->create_point( geode::Point3D{ { 0, 0, 0 } } );
    builder->create_point( geode::Point3D{ { 1, 0, 0 } } );
    builder->create_point( geode::Point3D{ { 0, 1, 0 } } );
    builder->create_triangle( { 0, 1, 2 } );
    check_interpolable_flags( *surface, "after create" );
    auto crs_builder3d =
        builder->main_coordinate_reference_system_manager_builder();
    crs_builder3d.register_coordinate_reference_system( "shifted",
        std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
            surface->vertex_attribute_manager(), "shifted" ) );
    check_interpolable_flags( *surface, "after register" );
    auto& shifted = crs_builder3d.coordinate_reference_system( "shifted" );
    for( const auto vertex : geode::Range{ surface->nb_vertices() } )
    {
        shifted.set_point( vertex,
            surface->point( vertex ) + geode::Point3D{ { 10, 10, 10 } } );
    }
    auto crs_builder2d =
        builder->coordinate_reference_system_manager_builder2D();
    crs_builder2d.register_coordinate_reference_system(
        "map", std::make_shared< geode::AttributeCoordinateReferenceSystem2D >(
                   surface->vertex_attribute_manager(), "map" ) );
    crs_builder2d.set_active_coordinate_reference_system( "map" );
    auto& map = crs_builder2d.coordinate_reference_system( "map" );
    for( const auto vertex : geode::Range{ surface->nb_vertices() } )
    {
        const auto& point = surface->point( vertex );
        map.set_point(
            vertex, geode::Point2D{ { point.value( 0 ), point.value( 1 ) } } );
    }
    check_interpolable_flags( *surface, "after other dimension register" );
    return surface;
}

void test_interpolable_flags_follow_active_crs()
{
    const auto surface = create_surface_with_extra_crss();
    const auto& manager3d = surface->main_coordinate_reference_system_manager();
    const auto& attributes = surface->vertex_attribute_manager();
    geode::OpenGeodeMeshException::test(
        !is_interpolable( attributes, manager3d, "points" )
            && is_interpolable( attributes, manager3d, "shifted" ),
        "[Test] Only the main active CRS should not be interpolable" );
    geode::OpenGeodeMeshException::test(
        is_interpolable( attributes,
            surface->coordinate_reference_system_manager2D(), "map" ),
        "[Test] Active CRS of another dimension should be interpolable" );
    auto builder = geode::TriangulatedSurfaceBuilder3D::create( *surface );
    auto crs_builder3d =
        builder->main_coordinate_reference_system_manager_builder();
    crs_builder3d.set_active_coordinate_reference_system( "shifted" );
    check_interpolable_flags( *surface, "after switching active" );
    geode::OpenGeodeMeshException::test(
        is_interpolable( attributes, manager3d, "points" )
            && !is_interpolable( attributes, manager3d, "shifted" ),
        "[Test] Flags should follow the new active CRS" );
    crs_builder3d.set_active_coordinate_reference_system( "points" );
    check_interpolable_flags( *surface, "after switching back active" );

    const geode::Point3D new_point{ { 0.25, 0.25, 0 } };
    const auto vertex = builder->create_point( new_point );
    surface->vertex_attribute_manager().interpolate_attribute_value(
        { { 1, 2 }, { 0.5, 0.5 } }, vertex );
    geode::OpenGeodeMeshException::test( surface->point( vertex ) == new_point,
        "[Test] Interpolation should not change the main active CRS" );
    geode::OpenGeodeMeshException::test(
        manager3d.find_coordinate_reference_system( "shifted" ).point( vertex )
            == geode::Point3D{ { 10.5, 10.5, 10 } },
        "[Test] Interpolation should fill the other CRSs" );
    geode::OpenGeodeMeshException::test(
        surface->coordinate_reference_system_manager2D()
                .active_coordinate_reference_system()
                .point( vertex )
            == geode::Point2D{ { 0.5, 0.5 } },
        "[Test] Interpolation should fill the CRSs of other dimensions" );
}

void test_interpolable_flags_2d_mesh_with_3d_crs()
{
    auto surface = geode::TriangulatedSurface2D::create(
        geode::OpenGeodeTriangulatedSurface2D::impl_name_static() );
    auto builder = geode::TriangulatedSurfaceBuilder2D::create( *surface );
    builder->create_point( geode::Point2D{ { 0, 0 } } );
    builder->create_point( geode::Point2D{ { 1, 0 } } );
    builder->create_point( geode::Point2D{ { 0, 1 } } );
    builder->create_triangle( { 0, 1, 2 } );
    auto crs_builder3d =
        builder->coordinate_reference_system_manager_builder3D();
    crs_builder3d.register_coordinate_reference_system( "elevation",
        std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
            surface->vertex_attribute_manager(), "elevation" ) );
    crs_builder3d.set_active_coordinate_reference_system( "elevation" );
    builder->main_coordinate_reference_system_manager_builder()
        .register_coordinate_reference_system( "local",
            std::make_shared< geode::AttributeCoordinateReferenceSystem2D >(
                surface->vertex_attribute_manager(), "local" ) );
    check_interpolable_flags( *surface, "2D mesh with a 3D CRS" );
    geode::OpenGeodeMeshException::test(
        is_interpolable( surface->vertex_attribute_manager(),
            surface->coordinate_reference_system_manager3D(), "elevation" ),
        "[Test] Active 3D CRS of a 2D mesh should be interpolable" );
    geode::OpenGeodeMeshException::test(
        !is_interpolable( surface->vertex_attribute_manager(),
            surface->main_coordinate_reference_system_manager(), "points" ),
        "[Test] Active 2D CRS of a 2D mesh should not be interpolable" );

    const auto clone = surface->clone();
    geode::OpenGeodeMeshException::test(
        clone->coordinate_reference_system_manager3D()
                .active_coordinate_reference_system_name()
            == "elevation",
        "[Test] Clone should keep the active 3D CRS" );
    check_interpolable_flags( *clone, "after clone" );
}

void test_interpolable_flags_on_reload()
{
    const auto old_filename =
        absl::StrCat( geode::DATA_PATH, "3patches.og_tsf2d" );
    check_interpolable_flags(
        *geode::load_one( geode::load_triangulated_surface< 2 >( old_filename ),
            old_filename ),
        "after loading an existing file" );
    const auto legacy_filename =
        absl::StrCat( geode::DATA_PATH, "backward_io/v17/v17.og_tsf3d" );
    check_interpolable_flags(
        *geode::load_one(
            geode::load_triangulated_surface< 3 >( legacy_filename ),
            legacy_filename ),
        "after loading a legacy file" );

    const auto surface = create_surface_with_extra_crss();
    auto& attributes = surface->vertex_attribute_manager();
    for( const auto& id : attributes.attribute_ids() )
    {
        auto properties = attributes.find_generic_attribute( id )->properties();
        properties.interpolable = false;
        attributes.set_attribute_properties( id, properties );
    }
    const auto filename =
        absl::StrCat( "interpolable_flags.", surface->native_extension() );
    geode::save_triangulated_surface( *surface, filename );
    check_interpolable_flags(
        *geode::load_one(
            geode::load_triangulated_surface< 3 >( filename ), filename ),
        "after reloading a file with non-interpolable CRSs" );
}

void test_copy_crss_with_mapping()
{
    const auto surface = create_surface_with_extra_crss();
    const auto& shifted = surface->main_coordinate_reference_system_manager()
                              .find_coordinate_reference_system( "shifted" );
    const auto& map = surface->coordinate_reference_system_manager2D()
                          .active_coordinate_reference_system();
    auto point_set = geode::PointSet3D::create();
    auto builder = geode::PointSetBuilder3D::create( *point_set );
    for( const auto vertex : geode::Range{ 4 } )
    {
        builder->create_point( geode::Point3D{ { 100. + vertex, 0, 0 } } );
    }
    const std::array< geode::index_t, 4 > new_to_old{ 2, geode::NO_ID, 0, 1 };
    geode::internal::copy_coordinate_reference_systems(
        *surface, *point_set, *builder, new_to_old );
    const auto& main = point_set->main_coordinate_reference_system_manager();
    const auto& manager2d = point_set->coordinate_reference_system_manager2D();
    geode::OpenGeodeMeshException::test(
        main.nb_coordinate_reference_systems() == 2
            && main.active_coordinate_reference_system_name() == "points"
            && manager2d.nb_coordinate_reference_systems() == 1
            && manager2d.active_coordinate_reference_system_name() == "map",
        "[Test] Mapped copy should keep every CRS and the active ones" );
    for( const auto vertex : geode::Range{ 4 } )
    {
        geode::OpenGeodeMeshException::test(
            point_set->point( vertex )
                == geode::Point3D{ { 100. + vertex, 0, 0 } },
            "[Test] Mapped copy should not change the main active CRS" );
        const auto old_vertex = new_to_old[vertex];
        const auto expected_shifted = old_vertex == geode::NO_ID
                                          ? geode::Point3D{}
                                          : shifted.point( old_vertex );
        const auto expected_map = old_vertex == geode::NO_ID
                                      ? geode::Point2D{}
                                      : map.point( old_vertex );
        geode::OpenGeodeMeshException::test(
            main.find_coordinate_reference_system( "shifted" ).point( vertex )
                    == expected_shifted
                && manager2d.active_coordinate_reference_system().point(
                       vertex )
                       == expected_map,
            "[Test] Wrong mapped CRS values on vertex ", vertex );
    }
    check_interpolable_flags( *point_set, "after mapped copy" );

    const std::array< geode::index_t, 1 > wrong_size{ 0 };
    bool has_thrown{ false };
    try
    {
        geode::internal::copy_coordinate_reference_systems(
            *surface, *point_set, *builder, wrong_size );
    }
    catch( const geode::OpenGeodeException& )
    {
        has_thrown = true;
    }
    geode::OpenGeodeMeshException::test(
        has_thrown, "[Test] Mapping of a wrong size should throw" );
}

void test_copy_crss_with_mapping_other_active_name()
{
    const auto surface = create_surface_with_extra_crss();
    geode::TriangulatedSurfaceBuilder3D::create( *surface )
        ->main_coordinate_reference_system_manager_builder()
        .set_active_coordinate_reference_system( "shifted" );
    const auto& source_main =
        surface->main_coordinate_reference_system_manager();
    auto point_set = geode::PointSet3D::create();
    auto builder = geode::PointSetBuilder3D::create( *point_set );
    for( const auto vertex : geode::Range{ surface->nb_vertices() } )
    {
        builder->create_point( surface->point( vertex ) );
    }
    const std::array< geode::index_t, 3 > new_to_old{ 0, 1, 2 };
    geode::internal::copy_coordinate_reference_systems(
        *surface, *point_set, *builder, new_to_old );
    const auto& main = point_set->main_coordinate_reference_system_manager();
    geode::OpenGeodeMeshException::test(
        main.nb_coordinate_reference_systems() == 2
            && main.active_coordinate_reference_system_name() == "shifted"
            && main.coordinate_reference_system_exists( "points" ),
        "[Test] Mapped copy should keep both CRSs and make the source active "
        "CRS active" );
    for( const auto vertex : geode::Range{ surface->nb_vertices() } )
    {
        geode::OpenGeodeMeshException::test(
            point_set->point( vertex ) == surface->point( vertex )
                && main.find_coordinate_reference_system( "points" )
                           .point( vertex )
                       == source_main
                           .find_coordinate_reference_system( "points" )
                           .point( vertex ),
            "[Test] Wrong values on vertex ", vertex,
            " after mapped copy with another active CRS name" );
    }
    check_interpolable_flags( *point_set, "after mapped copy" );

    // Target active CRS absent from the source: it keeps its values
    auto other_set = geode::PointSet3D::create();
    auto other_builder = geode::PointSetBuilder3D::create( *other_set );
    for( const auto vertex : geode::Range{ surface->nb_vertices() } )
    {
        other_builder->create_point(
            geode::Point3D{ { 100. + vertex, 0, 0 } } );
    }
    auto other_main =
        other_builder->main_coordinate_reference_system_manager_builder();
    other_main.register_coordinate_reference_system( "local",
        std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
            other_set->vertex_attribute_manager(), "local" ) );
    other_main.set_active_coordinate_reference_system( "local" );
    for( const auto vertex : geode::Range{ surface->nb_vertices() } )
    {
        other_builder->set_point( vertex, surface->point( vertex ) );
    }
    geode::internal::copy_coordinate_reference_systems(
        *surface, *other_set, *other_builder, new_to_old );
    const auto& other = other_set->main_coordinate_reference_system_manager();
    geode::OpenGeodeMeshException::test(
        other.nb_coordinate_reference_systems() == 3
            && other.active_coordinate_reference_system_name() == "shifted"
            && other.coordinate_reference_system_exists( "local" )
            && other.coordinate_reference_system_exists( "points" ),
        "[Test] Mapped copy should keep the target active CRS absent from "
        "the source" );
    for( const auto vertex : geode::Range{ surface->nb_vertices() } )
    {
        geode::OpenGeodeMeshException::test(
            other_set->point( vertex ) == surface->point( vertex )
                && other.find_coordinate_reference_system( "local" ).point(
                       vertex )
                       == surface->point( vertex )
                && other.find_coordinate_reference_system( "points" )
                           .point( vertex )
                       == source_main
                           .find_coordinate_reference_system( "points" )
                           .point( vertex ),
            "[Test] Wrong values on vertex ", vertex,
            " after mapped copy without the target active CRS" );
    }
    check_interpolable_flags( *other_set, "after mapped copy without the "
                                          "target active CRS" );
}

void test_copy_crss_deletes_attributes()
{
    const auto surface = create_surface_with_extra_crss();
    auto point_set = geode::PointSet3D::create();
    auto builder = geode::PointSetBuilder3D::create( *point_set );
    for( const auto vertex : geode::Range{ surface->nb_vertices() } )
    {
        builder->create_point( surface->point( vertex ) );
    }
    auto& attributes = point_set->vertex_attribute_manager();
    builder->main_coordinate_reference_system_manager_builder()
        .register_coordinate_reference_system( "stale",
            std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
                attributes, "stale" ) );
    builder->coordinate_reference_system_manager_builder1D()
        .register_coordinate_reference_system( "stale1d",
            std::make_shared< geode::AttributeCoordinateReferenceSystem1D >(
                attributes, "stale1d" ) );
    geode::internal::copy_coordinate_reference_systems(
        *surface, *point_set, *builder );
    geode::OpenGeodeMeshException::test(
        !point_set->main_coordinate_reference_system_manager()
                .coordinate_reference_system_exists( "stale" )
            && point_set->coordinate_reference_system_manager1D()
                       .nb_coordinate_reference_systems()
                   == 0,
        "[Test] Copy should delete the target CRSs absent from the source" );
    geode::OpenGeodeMeshException::test(
        !attributes.attribute_ids_matching_name( "stale" ).has_value()
            && !attributes.attribute_ids_matching_name( "stale1d" ).has_value(),
        "[Test] Copy should delete the attributes of the deleted CRSs" );
}

void test_copy_crss_unique_attribute_name()
{
    const auto surface = create_surface_with_extra_crss();
    auto point_set = geode::PointSet2D::create();
    auto builder = geode::PointSetBuilder2D::create( *point_set );
    for( const auto vertex : geode::Range{ surface->nb_vertices() } )
    {
        const auto& point = surface->point( vertex );
        builder->create_point(
            geode::Point2D{ { point.value( 0 ), point.value( 1 ) } } );
    }
    geode::internal::copy_coordinate_reference_systems(
        *surface, *point_set, *builder );
    const auto& attributes = point_set->vertex_attribute_manager();
    const auto& manager3d = point_set->coordinate_reference_system_manager3D();
    geode::OpenGeodeMeshException::test(
        manager3d.coordinate_reference_system_exists( "points" )
            && point_set->main_coordinate_reference_system_manager()
                       .active_coordinate_reference_system_name()
                   == "points",
        "[Test] Copy into another dimension should keep both \"points\" "
        "CRSs" );
    const auto points_ids = attributes.attribute_ids_matching_name( "points" );
    geode::OpenGeodeMeshException::test(
        points_ids.has_value() && points_ids->size() == 1,
        "[Test] Copy should not create a second attribute named "
        "\"points\"" );
    const auto& points3d =
        dynamic_cast< const geode::AttributeCoordinateReferenceSystem3D& >(
            manager3d.find_coordinate_reference_system( "points" ) );
    geode::OpenGeodeMeshException::test(
        points3d.attribute_name() != "points"
            && attributes
                       .attribute_ids_matching_name( points3d.attribute_name() )
                       ->size()
                   == 1,
        "[Test] Copied CRS should be stored in an attribute of unique "
        "name" );
    for( const auto vertex : geode::Range{ surface->nb_vertices() } )
    {
        geode::OpenGeodeMeshException::test(
            points3d.point( vertex ) == surface->point( vertex ),
            "[Test] Wrong copied 3D CRS value on vertex ", vertex );
    }
    check_interpolable_flags( *point_set, "after copy into 2D" );
}

void test()
{
    geode::OpenGeodeMeshLibrary::initialize();
    geode::CoordinateReferenceSystemManager3D crs_manager;
    geode::CoordinateReferenceSystemManagerBuilder3D crs_manager_builder{
        crs_manager
    };
    geode::AttributeManager att_manager;
    att_manager.resize( 42 );
    const auto crs_name = "test";
    crs_manager_builder.register_coordinate_reference_system( crs_name,
        std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
            att_manager, crs_name ) );
    geode::OpenGeodeMeshException::test(
        crs_manager.nb_coordinate_reference_systems() == 1,
        "Wrong number of CRS" );
    geode::OpenGeodeMeshException::test(
        crs_manager.coordinate_reference_system_exists( crs_name ),
        "CRS should exist" );
    geode::OpenGeodeMeshException::test(
        !crs_manager.coordinate_reference_system_exists( "not a good test" ),
        "CRS should not exist" );
    auto& crs = crs_manager_builder.coordinate_reference_system( crs_name );
    const geode::Point3D test_point{ { 12, 12, 12 } };
    crs.set_point( 0, test_point );
    crs_manager_builder.set_active_coordinate_reference_system( crs_name );
    const auto& const_crs = crs_manager.active_coordinate_reference_system();
    geode::OpenGeodeMeshException::test(
        const_crs.point( 0 ) == test_point, "Wrong CRS point value" );
    geode::OpenGeodeMeshException::test(
        const_crs.point( 1 ) != test_point, "Wrong CRS point value" );

    const auto crs_name2 = "test2";
    crs_manager_builder.register_coordinate_reference_system( crs_name2,
        std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
            att_manager, "another crs" ) );
    geode::OpenGeodeMeshException::test(
        crs_manager.nb_coordinate_reference_systems() == 2,
        "Wrong number of CRS" );

    test_names_stability();
    test_deleted_active_crs();
    test_attribute_crs_not_transferable();
    test_interpolable_flags_follow_active_crs();
    test_interpolable_flags_2d_mesh_with_3d_crs();
    test_interpolable_flags_on_reload();
    test_copy_crss_with_mapping();
    test_copy_crss_with_mapping_other_active_name();
    test_copy_crss_deletes_attributes();
    test_copy_crss_unique_attribute_name();
}

OPENGEODE_TEST( "coordinate-reference-manager" )
