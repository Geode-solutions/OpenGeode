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
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>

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
}

OPENGEODE_TEST( "coordinate-reference-manager" )
