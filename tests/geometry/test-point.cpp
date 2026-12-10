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

#include <geode/tests/common.hpp>

void test_comparison()
{
    const geode::Point3D p{ { 2, 1.0, 2.6 } };
    const geode::Point3D p2 = p;

    geode::OpenGeodeGeometryException::test(
        p == p2, "Points should be equal" );
    const geode::Point2D P{ { 15, 2.6 } };
    const geode::Point2D P2{ { 16, 2.6 } };
    geode::OpenGeodeGeometryException::test(
        P != P2, "Points should be different" );

    const geode::Point3D p_epsilon{ { 2.0000000001, 1, 2.6 } };
    geode::OpenGeodeGeometryException::test(
        p.inexact_equal( p_epsilon ), "Points should be almost equal" );
}

void test_operators()
{
    const geode::Point3D p{ { 2, 1.0, 2.6 } };
    const geode::Point3D p2 = p;
    const geode::Point3D answer{ { 4, 2, 5.2 } };
    geode::OpenGeodeGeometryException::test(
        p + p2 == answer, "Points should be equal" );
    geode::OpenGeodeGeometryException::test(
        p * 2 == answer, "Points should be equal" );
    geode::OpenGeodeGeometryException::test(
        p - p2 == geode::Point3D{}, "Points should be equal" );
    geode::OpenGeodeGeometryException::test(
        answer / 2 == p, "Points should be equal" );
}

void test_compound_operators()
{
    const geode::Point3D p{ { 2, 1.0, 2.6 } };
    auto q = p;
    q += p;
    geode::OpenGeodeGeometryException::test(
        q == p + p, "Operator += should match operator +" );
    q -= p;
    geode::OpenGeodeGeometryException::test(
        q == p, "Operator -= should match operator -" );
    q *= 3;
    geode::OpenGeodeGeometryException::test(
        q == p * 3, "Operator *= should match operator *" );
    q /= 3;
    geode::OpenGeodeGeometryException::test(
        q == p * 3 / 3, "Operator /= should match operator /" );
    bool divide_by_zero_throws{ false };
    try
    {
        const auto unused = p / 0.;
        geode_unused( unused );
    }
    catch( const geode::OpenGeodeException& )
    {
        divide_by_zero_throws = true;
    }
    geode::OpenGeodeGeometryException::test(
        divide_by_zero_throws, "Dividing a Point by zero should throw" );

    const geode::Point3D lower{ { 2, 1.0, 2.5 } };
    geode::OpenGeodeGeometryException::test(
        lower < p && !( p < lower ), "Wrong lexicographic order" );
    geode::OpenGeodeGeometryException::test(
        lower <= p && p <= p && !( p <= lower ), "Wrong operator <=" );
    geode::OpenGeodeGeometryException::test(
        !( p < p ), "A point should not be smaller than itself" );

    const geode::Point3D far{ { 2 + 2 * geode::GLOBAL_EPSILON, 1, 2.6 } };
    geode::OpenGeodeGeometryException::test(
        !p.inexact_equal( far ), "Points should not be almost equal" );
    geode::OpenGeodeGeometryException::test(
        p.value( 0 ) == 2 && p.value( 1 ) == 1 && p.value( 2 ) == 2.6,
        "Wrong point values" );
    geode::Point2D zero;
    geode::OpenGeodeGeometryException::test(
        zero.value( 0 ) == 0 && zero.value( 1 ) == 0,
        "Default point should be the origin" );
    zero.set_value( 1, 4 );
    geode::OpenGeodeGeometryException::test(
        zero == geode::Point2D{ { 0, 4 } }, "Wrong set_value" );
}

void test_interpolation()
{
    geode::AttributeManager manager;
    manager.resize( 10 );
    geode::AttributeProperties attribute_properties;
    attribute_properties.assignable = false;
    attribute_properties.interpolable = true;
    attribute_properties.transferable = true;
    geode::AttributeValues< geode::Point< 3 > > attribute_values;
    attribute_values.default_value = geode::Point3D{ { 10., 11., 12. } };
    attribute_values.no_value = geode::Point3D{};
    auto attribute_id =
        manager.create_attribute< geode::VariableAttribute, geode::Point< 3 > >(
            "points", attribute_values, attribute_properties );
    auto attribute =
        manager.find_attribute< geode::VariableAttribute, geode::Point< 3 > >(
            attribute_id );
    geode::OpenGeodeGeometryException::test(
        attribute->default_values().default_value.value( 0 ) == 10.,
        "Wrong default value" );
    geode::OpenGeodeGeometryException::test(
        attribute->default_values().default_value.value( 1 ) == 11.,
        "Wrong default value" );
    geode::OpenGeodeGeometryException::test(
        attribute->default_values().default_value.value( 2 ) == 12.,
        "Wrong default value" );
    attribute->set_value( 3, geode::Point3D{ { 1., 2., 3. } } );
    attribute->set_value( 7, geode::Point3D{ { 2., 5., 7. } } );
    manager.interpolate_attribute_value( { { 1, 7 }, { 0.5, 0.3 } }, 4 );

    geode::OpenGeodeGeometryException::test(
        attribute->value( 3 ).inexact_equal( geode::Point3D{ { 1., 2., 3. } } ),
        "Value 3 Should be equal to [ 1., 2., 3. ], not ",
        attribute->value( 3 ).string() );
    geode::OpenGeodeGeometryException::test(
        attribute->value( 4 ).inexact_equal(
            geode::Point3D{ { 5.6, 7., 8.1 } } ),
        "Value 4 Should be equal to [ 5.6, 7., 8.1 ], not ",
        attribute->value( 4 ).string() );
    geode::OpenGeodeGeometryException::test(
        attribute->value( 6 ).inexact_equal( geode::Point3D{ { 10, 11, 12 } } ),
        "Value 6 Should be equal to [ 10, 11, 12 ], not ",
        attribute->value( 6 ).string() );
    geode::OpenGeodeGeometryException::test(
        attribute->value( 7 ).inexact_equal( geode::Point3D{ { 2., 5., 7. } } ),
        "Value 7 Should be equal to [ 2., 5., 7. ], not ",
        attribute->value( 7 ).string() );
    manager.interpolate_attribute_value( { {}, {} }, 7 );
    geode::OpenGeodeGeometryException::test(
        attribute->value( 7 ).inexact_equal( geode::Point3D{ { 10, 11, 12 } } ),
        "Empty interpolation should give the default value, not ",
        attribute->value( 7 ).string() );
}

void test_point_hash()
{
    const std::hash< geode::Point2D > hash2d;
    geode::OpenGeodeGeometryException::test(
        hash2d( geode::Point2D{ { 1, 1 } } )
            != hash2d( geode::Point2D{ { 7, 7 } } ),
        "Hash of (1,1) and (7,7) should differ" );
    geode::OpenGeodeGeometryException::test(
        hash2d( geode::Point2D{ { 1, 2 } } )
            != hash2d( geode::Point2D{ { 2, 1 } } ),
        "Hash of (1,2) and (2,1) should differ" );
    const std::hash< geode::Point3D > hash3d;
    geode::OpenGeodeGeometryException::test(
        hash3d( geode::Point3D{ { 1, 2, 3 } } )
            != hash3d( geode::Point3D{ { 3, 2, 1 } } ),
        "Hash of (1,2,3) and (3,2,1) should differ" );
    geode::OpenGeodeGeometryException::test(
        hash3d( geode::Point3D{ { 5, 5, 0 } } )
            != hash3d( geode::Point3D{ { 0, 0, 0 } } ),
        "Hash of (5,5,0) and (0,0,0) should differ" );
}

void test()
{
    test_comparison();
    test_operators();
    test_compound_operators();
    test_interpolation();
    test_point_hash();
}

OPENGEODE_TEST( "point" )