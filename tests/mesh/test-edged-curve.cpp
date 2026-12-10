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

#include <geode/geometry/bounding_box.hpp>
#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/geode/geode_edged_curve_builder.hpp>
#include <geode/mesh/core/geode/geode_edged_curve.hpp>
#include <geode/mesh/helpers/convert_edged_curve.hpp>
#include <geode/mesh/io/edged_curve_input.hpp>
#include <geode/mesh/io/edged_curve_output.hpp>

#include <geode/tests/common.hpp>

#include "crs-conversion-checks.hpp"

void test_create_vertices( const geode::EdgedCurve3D& edged_curve,
    geode::EdgedCurveBuilder3D& builder )
{
    builder.create_point( geode::Point3D{ { 0.1, 0.2, 0.3 } } );
    builder.create_point( geode::Point3D{ { 2.1, 9.4, 6.7 } } );
    geode::OpenGeodeMeshException::test(
        edged_curve.nb_vertices() == 2, "EdgedCurve should have 2 vertices" );
    builder.create_vertices( 2 );
    builder.set_point( 2, geode::Point3D{ { 7.5, 5.2, 6.3 } } );
    builder.set_point( 3, geode::Point3D{ { 8.7, 1.4, 4.7 } } );
    geode::OpenGeodeMeshException::test(
        edged_curve.nb_vertices() == 4, "EdgedCurve should have 4 vertices" );
}

void test_permutation( const geode::EdgedCurve3D& edged_curve,
    geode::EdgedCurveBuilder3D& builder )
{
    std::vector< geode::index_t > vertex_permutation{ 2, 0, 3, 1 };
    builder.permute_vertices( vertex_permutation );
    geode::OpenGeodeMeshException::test(
        edged_curve.point( 2 ) == geode::Point3D( { 8.7, 1.4, 4.7 } ),
        "Point coordinates have not been correctly permuted" );
    geode::OpenGeodeMeshException::test(
        edged_curve.point( 0 ) == geode::Point3D( { 7.5, 5.2, 6.3 } ),
        "Point coordinates have not been correctly permuted" );

    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 0, 0 } ) == 1,
        "Wrong EdgeVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 0, 1 } ) == 3,
        "Wrong EdgeVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 1, 0 } ) == 1,
        "Wrong EdgeVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 1, 1 } ) == 0,
        "Wrong EdgeVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 2, 0 } ) == 2,
        "Wrong EdgeVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 2, 1 } ) == 0,
        "Wrong EdgeVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 3, 0 } ) == 3,
        "Wrong EdgeVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 3, 1 } ) == 0,
        "Wrong EdgeVertex after vertex permute" );

    std::vector< geode::index_t > edge_permutation{ 1, 3, 0, 2 };
    builder.permute_edges( edge_permutation );

    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 0, 0 } ) == 1,
        "Wrong EdgeVertex after edge permute" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 0, 1 } ) == 0,
        "Wrong EdgeVertex after edge permute" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 1, 0 } ) == 3,
        "Wrong EdgeVertex after edge permute" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 1, 1 } ) == 0,
        "Wrong EdgeVertex after edge permute" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 2, 0 } ) == 1,
        "Wrong EdgeVertex after edge permute" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 2, 1 } ) == 3,
        "Wrong EdgeVertex after edge permute" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 3, 0 } ) == 2,
        "Wrong EdgeVertex after edge permute" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 3, 1 } ) == 0,
        "Wrong EdgeVertex after edge permute" );

    const auto& edges_around_1 = edged_curve.edges_around_vertex( 1 );
    geode::OpenGeodeMeshException::test(
        edges_around_1.size() == 2, "edges_around_1 should have 2 edges" );
    geode::OpenGeodeMeshException::test(
        edges_around_1[0].edge_id == 2, "edges_around_1 has wrong value" );
    geode::OpenGeodeMeshException::test(
        edges_around_1[0].vertex_id == 0, "edges_around_1 has wrong value" );
    geode::OpenGeodeMeshException::test(
        edges_around_1[1].edge_id == 0, "edges_around_1 has wrong value" );
    geode::OpenGeodeMeshException::test(
        edges_around_1[1].vertex_id == 0, "edges_around_1 has wrong value" );

    const auto& edges_around_0 = edged_curve.edges_around_vertex( 0 );
    geode::OpenGeodeMeshException::test(
        edges_around_0.size() == 3, "edges_around_0 should have 3 edges" );
    geode::OpenGeodeMeshException::test(
        edges_around_0[0].edge_id == 0, "edges_around_0 has wrong value" );
    geode::OpenGeodeMeshException::test(
        edges_around_0[0].vertex_id == 1, "edges_around_0 has wrong value" );
    geode::OpenGeodeMeshException::test(
        edges_around_0[1].edge_id == 3, "edges_around_0 has wrong value" );
    geode::OpenGeodeMeshException::test(
        edges_around_0[1].vertex_id == 1, "edges_around_0 has wrong value" );
    geode::OpenGeodeMeshException::test(
        edges_around_0[2].edge_id == 1, "edges_around_0 has wrong value" );
    geode::OpenGeodeMeshException::test(
        edges_around_0[2].vertex_id == 1, "edges_around_0 has wrong value" );
}

void test_bounding_box( const geode::EdgedCurve3D& edged_curve )
{
    geode::Point3D answer_min{ { 0.1, 0.2, 0.3 } };
    geode::Point3D answer_max{ { 8.7, 9.4, 6.7 } };
    geode::OpenGeodeMeshException::test(
        edged_curve.bounding_box().min() == answer_min,
        "Wrong computation of bounding box (min)" );
    geode::OpenGeodeMeshException::test(
        edged_curve.bounding_box().max() == answer_max,
        "Wrong computation of bounding box (max)" );
}

void test_create_edges( const geode::EdgedCurve3D& edged_curve,
    geode::EdgedCurveBuilder3D& builder )
{
    builder.create_edge( 0, 1 );
    builder.create_edge( 0, 2 );
    geode::OpenGeodeMeshException::test(
        edged_curve.nb_edges() == 2, "EdgedCurve should have 2 edges" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 0, 1 } ) == 1,
        "EdgedCurve edge vertex is not correct" );
    builder.create_edges( 2 );
    builder.set_edge_vertex( { 2, 0 }, 3 );
    builder.set_edge_vertex( { 2, 1 }, 2 );
    builder.set_edge_vertex( { 3, 0 }, 1 );
    builder.set_edge_vertex( { 3, 1 }, 2 );
    geode::OpenGeodeMeshException::test(
        edged_curve.nb_edges() == 4, "EdgedCurve should have 4 edges" );

    const auto& edges_around_0 = edged_curve.edges_around_vertex( 0 );
    geode::OpenGeodeMeshException::test(
        edges_around_0.size() == 2, "edges_around_0 should have 2 edges" );
    geode::OpenGeodeMeshException::test(
        edges_around_0[0].edge_id == 0, "edges_around_0 has wrong value" );
    geode::OpenGeodeMeshException::test(
        edges_around_0[0].vertex_id == 0, "edges_around_0 has wrong value" );
    geode::OpenGeodeMeshException::test(
        edges_around_0[1].edge_id == 1, "edges_around_0 has wrong value" );
    geode::OpenGeodeMeshException::test(
        edges_around_0[1].vertex_id == 0, "edges_around_0 has wrong value" );

    const auto& edges_around_2 = edged_curve.edges_around_vertex( 2 );
    geode::OpenGeodeMeshException::test(
        edges_around_2.size() == 3, "edges_around_2 should have 3 edges" );
    geode::OpenGeodeMeshException::test(
        edges_around_2[0].edge_id == 1, "edges_around_2 has wrong value" );
    geode::OpenGeodeMeshException::test(
        edges_around_2[0].vertex_id == 1, "edges_around_2 has wrong value" );
    geode::OpenGeodeMeshException::test(
        edges_around_2[1].edge_id == 2, "edges_around_2 has wrong value" );
    geode::OpenGeodeMeshException::test(
        edges_around_2[1].vertex_id == 1, "edges_around_2 has wrong value" );
    geode::OpenGeodeMeshException::test(
        edges_around_2[2].edge_id == 3, "edges_around_2 has wrong value" );
    geode::OpenGeodeMeshException::test(
        edges_around_2[2].vertex_id == 1, "edges_around_2 has wrong value" );

    const auto vertices_around_1 = edged_curve.vertices_around_vertex( 1 );
    geode::OpenGeodeMeshException::test( vertices_around_1.size() == 2,
        "vertices_around_1 should have 2 vertices, not ",
        vertices_around_1.size() );
    for( const auto vertex_id : vertices_around_1 )
    {
        geode::OpenGeodeMeshException::test( vertex_id == 0 || vertex_id == 2,
            "vertices_around_1 has wrong values." );
    }
    const auto vertices_around_2 = edged_curve.vertices_around_vertex( 2 );
    geode::OpenGeodeMeshException::test( vertices_around_2.size() == 3,
        "vertices_around_2 should have 3 vertex" );
    for( const auto vertex_id : vertices_around_2 )
    {
        geode::OpenGeodeMeshException::test(
            vertex_id == 0 || vertex_id == 1 || vertex_id == 3,
            "vertices_around_2 has wrong values." );
    }
}

void test_delete_edge( const geode::EdgedCurve3D& edged_curve,
    geode::EdgedCurveBuilder3D& builder )
{
    std::vector< bool > to_delete( edged_curve.nb_edges(), false );
    to_delete.front() = true;
    builder.delete_edges( to_delete );
    geode::OpenGeodeMeshException::test(
        edged_curve.nb_edges() == 3, "EdgedCurve should have 3 edges" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 0, 0 } ) == 3,
        "EdgedCurve edge vertex index is not correct" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 0, 1 } ) == 0,
        "EdgedCurve edge vertex index is not correct" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 1, 0 } ) == 1,
        "EdgedCurve edge vertex index is not correct" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 1, 1 } ) == 3,
        "EdgedCurve edge vertex index is not correct" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 2, 0 } ) == 2,
        "EdgedCurve edge vertex index is not correct" );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_vertex( { 2, 1 } ) == 0,
        "EdgedCurve edge vertex index is not correct" );
}

void test_io(
    const geode::EdgedCurve3D& edged_curve, const std::string& filename )
{
    geode::save_edged_curve( edged_curve, filename );
    const auto reload =
        geode::load_one( geode::load_edged_curve< 3 >( filename ), filename );
    geode_unused( reload );
    const auto edged_curve2 = geode::load_one(
        geode::load_edged_curve< 3 >(
            geode::OpenGeodeEdgedCurve3D::impl_name_static(), filename ),
        filename );
    geode::OpenGeodeMeshException::test(
        edged_curve2->nb_edges() == edged_curve.nb_edges(),
        "Reload EdgedCurve has wrong number of edges" );
    geode::OpenGeodeMeshException::test(
        edged_curve2->nb_vertices() == edged_curve.nb_vertices(),
        "Reload EdgedCurve has wrong number of vertices" );
    auto manager = edged_curve2->texture_manager();
    auto texture_names = manager.texture_names();
    geode::OpenGeodeMeshException::test( texture_names.size() == 1,
        "Reloaded EdgedCurve has wrong number of textures" );
    geode::OpenGeodeMeshException::test( texture_names[0] == "texture",
        "Reloaded EdgedCurve has wrong texture name" );
    for( const auto vertex_id : geode::Range{ edged_curve.nb_vertices() } )
    {
        geode::OpenGeodeMeshException::test(
            edged_curve.point( vertex_id )
                .inexact_equal( edged_curve2->point( vertex_id ) ),
            "Reloaded EdgedCurve has wrong point coordinates" );
    }
}

void test_backward_io( const std::string& filename )
{
    const auto curve =
        geode::load_one( geode::load_edged_curve< 3 >( filename ), filename );
    geode::OpenGeodeMeshException::test( curve->nb_edges() == 4,
        "Backward EdgedCurve has wrong number of edges" );
    const geode::Point3D answer{ { 2.1, 9.4, 6.7 } };
    geode::OpenGeodeMeshException::test( curve->point( 1 ) == answer,
        "Backward EdgedCurve vertex coordinates are not correct" );
    geode::OpenGeodeMeshException::test( curve->edge_vertex( { 0, 0 } ) == 0,
        "Backward EdgedCurve edge vertex index is not correct" );
    geode::OpenGeodeMeshException::test( curve->nb_vertices() == 4,
        "Backward EdgedCurve has wrong number of vertices" );
    geode::OpenGeodeMeshException::test(
        curve->edges_around_vertex( 0 ).size() == 2,
        "Backward EdgedCurve has wrong number of edges around vertex 0" );
    geode::OpenGeodeMeshException::test(
        !curve->vertex_attribute_manager()
            .attribute_ids_matching_name( "edges_around_vertex" )
            .has_value(),
        "Backward mesh should not have legacy attribute "
        "edges_around_vertex" );
    geode::OpenGeodeMeshException::test(
        !curve->edge_attribute_manager()
            .attribute_ids_matching_name( "edges" )
            .has_value(),
        "Backward EdgedCurve should not have legacy attribute edges" );
}

void test_edge_requests( const geode::EdgedCurve3D& edged_curve,
    geode::EdgedCurveBuilder3D& builder )
{
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_barycenter( 0 ).inexact_equal(
            geode::Point3D( { 4.8, 7.3, 6.5 } ) ),
        "Edge barycenter is not correct" );
    const auto p0 = builder.create_point( geode::Point3D{ { 1, 1, 1 } } );
    const auto p1 = builder.create_point( geode::Point3D{ { 1, 4, -3 } } );
    geode::OpenGeodeMeshException::test(
        edged_curve.edge_length( builder.create_edge( p0, p1 ) ) == 5,
        "Edge length is not correct" );
}

void test_clone( const geode::EdgedCurve3D& edged_curve )
{
    geode::AttributeProperties attribute_properties;
    attribute_properties.assignable = false;
    attribute_properties.interpolable = true;
    attribute_properties.transferable = true;
    geode::AttributeValues< int > attribute_values;
    attribute_values.default_value = 0;
    attribute_values.no_value = 0;
    auto attribute_id =
        edged_curve.edge_attribute_manager()
            .create_attribute< geode::VariableAttribute, int >(
                "edge", attribute_values, attribute_properties );
    auto attribute =
        edged_curve.edge_attribute_manager()
            .find_attribute< geode::VariableAttribute, int >( attribute_id );
    attribute->set_value( 0, 42 );
    const auto edged_curve_clone = edged_curve.clone();
    geode::OpenGeodeEdgedCurve3D edged_curve2{ std::move(
        *dynamic_cast< geode::OpenGeodeEdgedCurve3D* >(
            edged_curve_clone.get() ) ) };
    geode::OpenGeodeMeshException::test(
        edged_curve2.nb_vertices() == 4, "EdgedCurve2 should have 4 vertices" );
    geode::OpenGeodeMeshException::test(
        edged_curve2.nb_edges() == 3, "EdgedCurve2 should have 3 edge" );

    const auto attribute2 =
        edged_curve2.edge_attribute_manager().find_read_only_attribute< int >(
            attribute_id );
    geode::OpenGeodeMeshException::test(
        attribute2->value( 0 ) == 42, "EdgedCurve2 attribute should be 42" );
}

void test_texture( const geode::EdgedCurve3D& edged_curve )
{
    auto manager = edged_curve.texture_manager();
    manager.find_or_create_texture( "texture" );
}

void check_no_legacy_attributes( const geode::AttributeManager& manager,
    std::initializer_list< const char* > names )
{
    for( const auto* name : names )
    {
        geode::OpenGeodeMeshException::test(
            !manager.attribute_ids_matching_name( name ).has_value(),
            "Legacy attribute ", name, " should have been removed" );
    }
}

void check_user_value(
    const geode::AttributeManager& manager, geode::index_t element )
{
    const auto ids = manager.attribute_ids_matching_name( "user_value" );
    geode::OpenGeodeMeshException::test(
        ids.has_value() && ids->size() == 1, "user_value should be kept" );
    const auto attribute =
        manager.find_read_only_attribute< double >( ids->at( 0 ) );
    geode::OpenGeodeMeshException::test(
        attribute->value( element ) == 1.5 * element,
        "Wrong user_value at element ", element );
}

void check_v18_5( const geode::EdgedCurve3D& curve )
{
    geode::OpenGeodeMeshException::test(
        curve.nb_vertices() == 4 && curve.nb_edges() == 3,
        "v18_5 EdgedCurve has wrong number of elements" );
    geode::OpenGeodeMeshException::test( curve.edge_vertex( { 2, 1 } ) == 3,
        "v18_5 EdgedCurve has wrong edge vertex" );
    geode::OpenGeodeMeshException::test(
        curve.point( 3 ) == geode::Point3D{ { 1, 1, 0 } },
        "v18_5 EdgedCurve has wrong point" );
    geode::OpenGeodeMeshException::test(
        curve.edges_around_vertex( 1 ).size() == 2,
        "v18_5 EdgedCurve has wrong edges around vertex" );
    check_user_value( curve.vertex_attribute_manager(), 2 );
    check_user_value( curve.edge_attribute_manager(), 2 );
    check_no_legacy_attributes(
        curve.vertex_attribute_manager(), { "edges_around_vertex" } );
    check_no_legacy_attributes( curve.edge_attribute_manager(), { "edges" } );
}

void test_backward_v18_5()
{
    const auto curve_filename =
        absl::StrCat( geode::DATA_PATH, "backward_io/v18_5/v18_5.og_edc3d" );
    const auto curve = geode::load_one(
        geode::load_edged_curve< 3 >( curve_filename ), curve_filename );
    check_v18_5( *curve );
    const auto filename =
        absl::StrCat( "v18_5_reload.", curve->native_extension() );
    geode::save_edged_curve( *curve, filename );
    check_v18_5( *geode::load_one(
        geode::load_edged_curve< 3 >( filename ), filename ) );
}

void test_replace_vertex()
{
    auto graph = geode::EdgedCurve3D::create(
        geode::OpenGeodeEdgedCurve3D::impl_name_static() );
    auto builder = geode::EdgedCurveBuilder3D::create( *graph );
    builder->create_vertices( 5 );
    builder->create_edge( 0, 1 );
    builder->create_edge( 0, 2 );
    builder->create_edge( 3, 0 );
    builder->replace_vertex( 0, 4 );
    geode::OpenGeodeMeshException::test(
        graph->edges_around_vertex( 0 ).empty(),
        "[Test] No edge should remain around the replaced vertex" );
    geode::OpenGeodeMeshException::test(
        graph->edges_around_vertex( 4 ).size() == 3,
        "[Test] All edges should be around the new vertex" );
    geode::OpenGeodeMeshException::test(
        graph->edge_vertex( { 0, 0 } ) == 4
            && graph->edge_vertex( { 1, 0 } ) == 4
            && graph->edge_vertex( { 2, 1 } ) == 4,
        "[Test] Wrong edge vertices after replace_vertex" );
}

template < geode::index_t dimension >
std::unique_ptr< geode::EdgedCurve< dimension > > create_curve_with_crss()
{
    auto curve = geode::EdgedCurve< dimension >::create();
    auto builder = geode::EdgedCurveBuilder< dimension >::create( *curve );
    for( const auto vertex :
        geode::Range{ crs_conversion_checks::NB_VERTICES } )
    {
        builder->create_point(
            crs_conversion_checks::source_point< dimension >( vertex ) );
    }
    builder->create_edge( 0, 1 );
    builder->create_edge( 1, 2 );
    builder->create_edge( 2, 3 );
    crs_conversion_checks::add_crss( *curve, *builder );
    return curve;
}

void test_convert_dimension_keeps_crss()
{
    crs_conversion_checks::check_converted(
        *geode::convert_edged_curve2d_into_3d( *create_curve_with_crss< 2 >(),
            2, crs_conversion_checks::ADDED_COORDINATE ),
        "EdgedCurve2D into 3D" );
    crs_conversion_checks::check_converted(
        *geode::convert_edged_curve3d_into_2d(
            *create_curve_with_crss< 3 >(), 2 ),
        "EdgedCurve3D into 2D" );
}

void test()
{
    geode::OpenGeodeMeshLibrary::initialize();
    test_backward_v18_5();
    auto edged_curve = geode::EdgedCurve3D::create(
        geode::OpenGeodeEdgedCurve3D::impl_name_static() );
    auto builder = geode::EdgedCurveBuilder3D::create( *edged_curve );

    test_create_vertices( *edged_curve, *builder );
    test_create_edges( *edged_curve, *builder );
    test_bounding_box( *edged_curve );
    test_texture( *edged_curve );

    test_io( *edged_curve,
        absl::StrCat( "test.", edged_curve->native_extension() ) );
    test_backward_io( absl::StrCat( geode::DATA_PATH,
        "backward_io/v12/test_v12.", edged_curve->native_extension() ) );
    test_backward_io( absl::StrCat( geode::DATA_PATH, "backward_io/v17/v17.",
        edged_curve->native_extension() ) );
    test_permutation( *edged_curve, *builder );
    test_delete_edge( *edged_curve, *builder );
    test_clone( *edged_curve );

    test_edge_requests( *edged_curve, *builder );
    test_replace_vertex();
    test_convert_dimension_keeps_crss();
}

OPENGEODE_TEST( "edged-curve" )