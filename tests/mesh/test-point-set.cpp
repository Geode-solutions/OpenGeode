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

#include <filesystem>
#include <fstream>

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/constant_attribute.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/variable_attribute.hpp>

#include <geode/geometry/bounding_box.hpp>
#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/geode/geode_point_set_builder.hpp>
#include <geode/mesh/core/geode/geode_point_set.hpp>
#include <geode/mesh/helpers/convert_point_set.hpp>
#include <geode/mesh/io/point_set_input.hpp>
#include <geode/mesh/io/point_set_output.hpp>

#include <geode/tests/common.hpp>

#include "crs-conversion-checks.hpp"

void test_create_vertices(
    const geode::PointSet3D& point_set, geode::PointSetBuilder3D& builder )
{
    builder.create_point( geode::Point3D{ { 0.1, 0.2, 0.3 } } );
    builder.create_point( geode::Point3D{ { 2.1, 9.4, 6.7 } } );
    geode::OpenGeodeMeshException::test(
        point_set.nb_vertices() == 2, "PointSet should have 2 vertices" );
    builder.create_vertices( 2 );
    geode::OpenGeodeMeshException::test(
        point_set.nb_vertices() == 4, "PointSet should have 4 vertices" );
    geode::OpenGeodeMeshException::test(
        point_set.point( 2 ) == geode::Point3D(),
        "Default coordinates are not correct" );
    builder.set_point( 2, geode::Point3D{ { 2.3, 5.0, -1.2 } } );
    geode::OpenGeodeMeshException::test(
        point_set.point( 2 ) == geode::Point3D( { 2.3, 5.0, -1.2 } ),
        "Point coordinates have not been correctly set" );
}

void test_permutation(
    const geode::PointSet3D& point_set, geode::PointSetBuilder3D& builder )
{
    std::vector< geode::index_t > permutation{ 2, 0, 3, 1 };
    builder.permute_vertices( permutation );
    geode::OpenGeodeMeshException::test(
        point_set.point( 2 ) == geode::Point3D(),
        "Point coordinates have not been correctly permuted" );
    geode::OpenGeodeMeshException::test(
        point_set.point( 0 ) == geode::Point3D( { 2.3, 5.0, -1.2 } ),
        "Point coordinates have not been correctly permuted" );
}

void test_bounding_box( const geode::PointSet3D& point_set )
{
    geode::Point3D answer_min{ { 0.0, 0.0, -1.2 } };
    geode::Point3D answer_max{ { 2.3, 9.4, 6.7 } };
    geode::OpenGeodeMeshException::test(
        point_set.bounding_box().min() == answer_min,
        "Wrong computation of bounding box (min)" );
    geode::OpenGeodeMeshException::test(
        point_set.bounding_box().max() == answer_max,
        "Wrong computation of bounding box (max)" );
}

geode::uuid test_create_vertex_attribute( const geode::PointSet3D& point_set )
{
    geode::AttributeProperties attribute_properties;
    attribute_properties.assignable = false;
    attribute_properties.interpolable = true;
    attribute_properties.transferable = true;
    geode::AttributeValues< bool > attribute_values;
    attribute_values.default_value = true;
    auto attribute_id =
        point_set.vertex_attribute_manager()
            .create_attribute< geode::ConstantAttribute, bool >(
                "bool", attribute_values, attribute_properties );
    const auto attribute =
        point_set.vertex_attribute_manager()
            .find_attribute< geode::ConstantAttribute, bool >( attribute_id );
    geode::OpenGeodeMeshException::test(
        attribute->value() == true, "PointSet attribute value should be true" );
    return attribute_id;
}

void test_delete_vertex(
    const geode::PointSet3D& point_set, geode::PointSetBuilder3D& builder )
{
    std::vector< bool > to_delete( point_set.nb_vertices(), false );
    to_delete.front() = true;
    builder.delete_vertices( to_delete );
    geode::OpenGeodeMeshException::test(
        point_set.nb_vertices() == 3, "PointSet should have 3 vertices" );
    geode::Point3D answer{ { 2.1, 9.4, 6.7 } };
    geode::OpenGeodeMeshException::test( point_set.point( 2 ) == answer,
        "PointSet vertex coordinates are not correct" );
}

void test_io( const geode::PointSet3D& point_set, std::string_view filename )
{
    geode::save_point_set( point_set, filename );
    const auto reloaded = geode::load_point_set< 3 >( filename );
    geode::OpenGeodeMeshException::test( reloaded.size() == 1,
        "Native PointSet file should be loaded as a single PointSet" );
    const auto point_set2 = geode::load_one(
        geode::load_point_set< 3 >(
            geode::OpenGeodePointSet3D::impl_name_static(), filename ),
        filename );
    for( const auto vertex_id : geode::Range{ point_set.nb_vertices() } )
    {
        geode::OpenGeodeMeshException::test(
            point_set.point( vertex_id )
                .inexact_equal( point_set2->point( vertex_id ) ),
            "Wrong reloaded mesh point coordinates." );
    }
}

void test_save_unwritable( const geode::PointSet3D& point_set )
{
    const auto filename =
        absl::StrCat( "unwritable.", point_set.native_extension() );
    std::filesystem::create_directories( filename );
    try
    {
        geode::save_point_set( point_set, filename );
    }
    catch( const geode::OpenGeodeException& )
    {
        std::filesystem::remove_all( filename );
        return;
    }
    std::filesystem::remove_all( filename );
    throw geode::OpenGeodeMeshException{ nullptr,
        geode::OpenGeodeException::TYPE::internal,
        "[Test] Saving in a non writable file should throw" };
}

void test_backward_io(
    std::string_view filename, const geode::uuid& attribute_id )
{
    const auto point_set =
        geode::load_one( geode::load_point_set< 3 >( filename ), filename );
    geode::OpenGeodeMeshException::test(
        point_set->nb_vertices() == 4, "PointSet should have 4 vertices" );
    const geode::Point3D answer{ { 2.1, 9.4, 6.7 } };
    geode::OpenGeodeMeshException::test( point_set->point( 1 ) == answer,
        "PointSet vertex coordinates are not correct" );
}

void test_clone(
    const geode::PointSet3D& point_set, const geode::uuid& attribute_id )
{
    const auto point_set2 = point_set.clone();
    geode::OpenGeodeMeshException::test(
        point_set2->nb_vertices() == 3, "PointSet2 should have 3 vertices" );

    const auto attribute =
        point_set2->vertex_attribute_manager().find_read_only_attribute< bool >(
            attribute_id );
    geode::OpenGeodeMeshException::test( attribute->value( 0 ) == true,
        "PointSet2 attribute value should be true" );

    const geode::Point3D answer{ { 2.1, 9.4, 6.7 } };
    geode::OpenGeodeMeshException::test( point_set2->point( 2 ) == answer,
        "PointSet2 vertex coordinates are not correct" );
}

template < geode::index_t dimension >
std::unique_ptr< geode::PointSet< dimension > > create_point_set_with_crss()
{
    auto point_set = geode::PointSet< dimension >::create();
    auto builder = geode::PointSetBuilder< dimension >::create( *point_set );
    for( const auto vertex :
        geode::Range{ crs_conversion_checks::NB_VERTICES } )
    {
        builder->create_point(
            crs_conversion_checks::source_point< dimension >( vertex ) );
    }
    crs_conversion_checks::add_crss( *point_set, *builder );
    return point_set;
}

void test_convert_dimension_keeps_crss()
{
    crs_conversion_checks::check_converted(
        *geode::convert_point_set2d_into_3d( *create_point_set_with_crss< 2 >(),
            2, crs_conversion_checks::ADDED_COORDINATE ),
        "PointSet2D into 3D" );
    crs_conversion_checks::check_converted(
        *geode::convert_point_set3d_into_2d(
            *create_point_set_with_crss< 3 >(), 2 ),
        "PointSet3D into 2D" );
}

void test()
{
    geode::OpenGeodeMeshLibrary::initialize();
    auto point_set = geode::PointSet3D::create(
        geode::OpenGeodePointSet3D::impl_name_static() );
    auto builder = geode::PointSetBuilder3D::create( *point_set );
    test_create_vertices( *point_set, *builder );
    test_bounding_box( *point_set );
    const auto vertex_attribute_id = test_create_vertex_attribute( *point_set );
    test_io(
        *point_set, absl::StrCat( "test.", point_set->native_extension() ) );
    test_save_unwritable( *point_set );
    test_backward_io( absl::StrCat( geode::DATA_PATH, "backward_io/v17/v17.",
                          point_set->native_extension() ),
        vertex_attribute_id );
    test_permutation( *point_set, *builder );
    test_delete_vertex( *point_set, *builder );
    test_clone( *point_set, vertex_attribute_id );
    test_convert_dimension_keeps_crss();
}

OPENGEODE_TEST( "point-set" )