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

#include <algorithm>
#include <array>
#include <atomic>
#include <memory>
#include <stack>
#include <string_view>
#include <thread>
#include <tuple>
#include <vector>

#include <absl/algorithm/container.h>
#include <absl/container/flat_hash_set.h>
#include <absl/types/span.h>

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/mapping.hpp>
#include <geode/basic/range.hpp>
#include <geode/basic/variable_attribute.hpp>

#include <geode/geometry/basic_objects/tetrahedron.hpp>
#include <geode/geometry/basic_objects/triangle.hpp>
#include <geode/geometry/mensuration.hpp>
#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/geode/geode_tetrahedral_solid_builder.hpp>
#include <geode/mesh/builder/solid_edges_builder.hpp>
#include <geode/mesh/builder/solid_facets_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/geode/geode_tetrahedral_solid.hpp>
#include <geode/mesh/core/solid_edges.hpp>
#include <geode/mesh/core/solid_facets.hpp>
#include <geode/mesh/io/tetrahedral_solid_input.hpp>
#include <geode/mesh/io/tetrahedral_solid_output.hpp>

#include <geode/tests/common.hpp>

void test_create_vertices( const geode::TetrahedralSolid3D& solid,
    geode::TetrahedralSolidBuilder3D& builder )
{
    builder.create_point( geode::Point3D{ { 0.1, 0.2, 0.3 } } );
    builder.create_point( geode::Point3D{ { 2.1, 9.4, 6.7 } } );
    builder.create_point( geode::Point3D{ { 7.5, 5.2, 6.3 } } );
    builder.create_point( geode::Point3D{ { 8.1, 1.4, 4.7 } } );
    builder.create_point( geode::Point3D{ { 4.7, 2.1, 1.3 } } );
    builder.create_point( geode::Point3D{ { 1.6, 8.7, 6.1 } } );
    geode::OpenGeodeMeshException::test(
        solid.nb_vertices() == 6, "TetrahedralSolid should have 6 vertices" );
}

void test_create_tetrahedra( const geode::TetrahedralSolid3D& solid,
    geode::TetrahedralSolidBuilder3D& builder )
{
    builder.reserve_tetrahedra( 3 );
    geode::OpenGeodeMeshException::test( solid.nb_polyhedra() == 0,
        "TetrahedralSolid should have no tetrahedron" );
    builder.create_tetrahedra( 1 );
    builder.create_tetrahedron( { 1, 2, 3, 4 } );
    builder.create_polyhedron( { 1, 4, 3, 5 },
        { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } } );
    geode::OpenGeodeMeshException::test( solid.nb_polyhedra() == 3,
        "TetrahedralSolid should have 3 tetrahedra" );
    builder.set_polyhedron_vertex( { 0, 0 }, 0 );
    builder.set_polyhedron_vertex( { 0, 1 }, 1 );
    builder.set_polyhedron_vertex( { 0, 2 }, 2 );
    builder.set_polyhedron_vertex( { 0, 3 }, 3 );
}

void test_reserve_with_facets_and_edges()
{
    auto solid = geode::TetrahedralSolid3D::create(
        geode::OpenGeodeTetrahedralSolid3D::impl_name_static() );
    solid->enable_facets();
    solid->enable_edges();
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    builder->create_vertices( 5 );
    builder->create_tetrahedron( { 0, 1, 2, 3 } );
    builder->reserve_tetrahedra( 10 );
    builder->facets_builder().reserve_facets( 10 );
    builder->edges_builder().reserve_edges( 10 );
    geode::OpenGeodeMeshException::test( solid->facets().nb_facets() == 4,
        "[reserve] Reserving should not create facets" );
    geode::OpenGeodeMeshException::test( solid->edges().nb_edges() == 6,
        "[reserve] Reserving should not create edges" );
    builder->create_tetrahedron( { 1, 2, 3, 4 } );
    geode::OpenGeodeMeshException::test( solid->facets().nb_facets() == 7,
        "[reserve] Wrong number of facets after reserve" );
    geode::OpenGeodeMeshException::test( solid->edges().nb_edges() == 9,
        "[reserve] Wrong number of edges after reserve" );
}

void test_polyhedron_vertices( const geode::TetrahedralSolid3D& solid )
{
    const geode::SolidMesh3D& mesh = solid;
    for( const auto p : geode::Range{ solid.nb_polyhedra() } )
    {
        const auto vertices = solid.polyhedron_vertices( p );
        geode::OpenGeodeMeshException::test(
            vertices == mesh.polyhedron_vertices( p ),
            "Wrong tetrahedron vertices" );
        for( const auto v : geode::LRange{ 4 } )
        {
            geode::OpenGeodeMeshException::test(
                vertices[v] == solid.polyhedron_vertex( { p, v } ),
                "Wrong tetrahedron vertex" );
        }
    }
}

void test_polyhedron_volumes( const geode::TetrahedralSolid3D& solid )
{
    for( const auto p : geode::Range{ solid.nb_polyhedra() } )
    {
        geode::OpenGeodeMeshException::test(
            std::fabs(
                solid.polyhedron_volume( p )
                - geode::tetrahedron_signed_volume( solid.tetrahedron( p ) ) )
                < geode::GLOBAL_EPSILON,
            "Not correct tetrahedron volume computation" );
    }
}

void test_polyhedron_facet_area( const geode::TetrahedralSolid3D& solid )
{
    for( const auto p : geode::Range{ solid.nb_polyhedra() } )
    {
        for( const auto f : geode::LRange{ solid.nb_polyhedron_facets( p ) } )
        {
            auto actual = std::fabs( solid.polyhedron_facet_area( { p, f } ) );
            auto expected = geode::triangle_area( solid.triangle( { p, f } ) );
            geode::OpenGeodeMeshException::test(
                std::fabs( actual - expected ) < geode::GLOBAL_EPSILON,
                "Not correct tetrahedron facet area computation" );
        }
    }
}

void test_polyhedron_adjacencies( const geode::TetrahedralSolid3D& solid,
    geode::TetrahedralSolidBuilder3D& builder )
{
    builder.compute_polyhedron_adjacencies();
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_adjacent( { 0, 0 } ) == 1,
        "TetrahedralSolid adjacent index is not correct" );
    geode::OpenGeodeMeshException::test( !solid.polyhedron_adjacent( { 0, 1 } ),
        "TetrahedralSolid adjacent index is not correct" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_adjacent( { 1, 3 } ) == 0,
        "TetrahedralSolid adjacent index is not correct" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_adjacent_facet( { 0, 0 } )
            == geode::PolyhedronFacet( 1, 3 ),
        "TetrahedralSolid adjacent index is not correct" );

    geode::OpenGeodeMeshException::test(
        solid.polyhedron_adjacent( { 2, 3 } ) == 1,
        "TetrahedralSolid adjacent index is not correct" );
    geode::OpenGeodeMeshException::test( !solid.polyhedron_adjacent( { 2, 0 } ),
        "TetrahedralSolid adjacent index is not correct" );

    solid.enable_edges();
    solid.enable_facets();
    geode::OpenGeodeMeshException::test( solid.facets().nb_facets() == 10,
        "TetrahedralSolid should have 10 facets" );
    geode::OpenGeodeMeshException::test( solid.edges().nb_edges() == 12,
        "TetrahedralSolid should have 12 edges" );

    const auto around_0 = solid.vertices_around_vertex( 0 );
    geode::OpenGeodeMeshException::test( around_0.size() == 3,
        "There should be 3 vertices around vertex 0, not ", around_0.size() );
    for( const auto vertex_id : around_0 )
    {
        geode::OpenGeodeMeshException::test(
            vertex_id == 1 || vertex_id == 2 || vertex_id == 3,
            "Wrong vertices around vertex 0." );
    }
    const auto around_1 = solid.vertices_around_vertex( 1 );
    geode::OpenGeodeMeshException::test( around_1.size() == 5,
        "There should be 5 vertices around vertex 1, not ", around_1.size() );
    for( const auto vertex_id : around_1 )
    {
        geode::OpenGeodeMeshException::test(
            vertex_id == 0 || vertex_id == 2 || vertex_id == 3 || vertex_id == 4
                || vertex_id == 5,
            "Wrong vertices around vertex 1." );
    }
}

void test_is_on_border( const geode::TetrahedralSolid3D& solid )
{
    for( const auto v : geode::Range{ solid.nb_vertices() } )
    {
        geode::OpenGeodeMeshException::test( solid.is_vertex_on_border( v ),
            "All vertices should be on border" );
    }
    for( const auto e : geode::Range{ solid.edges().nb_edges() } )
    {
        geode::OpenGeodeMeshException::test(
            solid.is_edge_on_border( solid.edges().edge_vertices( e ) ),
            "All edges should be on border" );
    }
}

void test_permutation( const geode::TetrahedralSolid3D& solid,
    geode::TetrahedralSolidBuilder3D& builder )
{
    std::vector< geode::index_t > vertex_permutation{ 4, 2, 1, 5, 0, 3 };
    builder.permute_vertices( vertex_permutation );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 0, 0 } ) == 4,
        "Wrong PolyhedronVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 0, 1 } ) == 2,
        "Wrong PolyhedronVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 0, 2 } ) == 1,
        "Wrong PolyhedronVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 0, 3 } ) == 5,
        "Wrong PolyhedronVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 1, 0 } ) == 2,
        "Wrong PolyhedronVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 1, 1 } ) == 1,
        "Wrong PolyhedronVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 1, 2 } ) == 5,
        "Wrong PolyhedronVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 1, 3 } ) == 0,
        "Wrong PolyhedronVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 2, 0 } ) == 2,
        "Wrong PolyhedronVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 2, 1 } ) == 0,
        "Wrong PolyhedronVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 2, 2 } ) == 5,
        "Wrong PolyhedronVertex after vertex permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 2, 3 } ) == 3,
        "Wrong PolyhedronVertex after vertex permute" );

    std::vector< geode::index_t > polyhedron_permutation{ 2, 0, 1 };
    builder.permute_polyhedra( polyhedron_permutation );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 0, 0 } ) == 2,
        "Wrong PolyhedronVertex after polyhedron permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 0, 1 } ) == 0,
        "Wrong PolyhedronVertex after polyhedron permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 0, 2 } ) == 5,
        "Wrong PolyhedronVertex after polyhedron permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 0, 3 } ) == 3,
        "Wrong PolyhedronVertex after polyhedron permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 1, 0 } ) == 4,
        "Wrong PolyhedronVertex after polyhedron permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 1, 1 } ) == 2,
        "Wrong PolyhedronVertex after polyhedron permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 1, 2 } ) == 1,
        "Wrong PolyhedronVertex after polyhedron permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 1, 3 } ) == 5,
        "Wrong PolyhedronVertex after polyhedron permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 2, 0 } ) == 2,
        "Wrong PolyhedronVertex after polyhedron permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 2, 1 } ) == 1,
        "Wrong PolyhedronVertex after polyhedron permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 2, 2 } ) == 5,
        "Wrong PolyhedronVertex after polyhedron permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 2, 3 } ) == 0,
        "Wrong PolyhedronVertex after polyhedron permute" );

    geode::OpenGeodeMeshException::test( !solid.polyhedron_adjacent( { 0, 2 } ),
        "Wrong Adjacency after polyhedron permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_adjacent( { 2, 3 } ) == 1,
        "Wrong Adjacency after polyhedron permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_adjacent( { 0, 3 } ) == 2,
        "Wrong Adjacency after polyhedron permute" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_adjacent( { 1, 0 } ) == 2,
        "Wrong Adjacency after polyhedron permute" );

    const auto polyhedra_5 = solid.polyhedra_around_vertex( 5 );
    geode::OpenGeodeMeshException::test(
        polyhedra_5.size() == 3, "Wrong polyhedra_5 after polyhedron permute" );
    geode::OpenGeodeMeshException::test( polyhedra_5[0].polyhedron_id == 0,
        "Wrong polyhedra_5 after polyhedron permute" );
    geode::OpenGeodeMeshException::test( polyhedra_5[0].vertex_id == 2,
        "Wrong polyhedra_5 after polyhedron permute" );
    geode::OpenGeodeMeshException::test( polyhedra_5[1].polyhedron_id == 2,
        "Wrong polyhedra_5 after polyhedron permute" );
    geode::OpenGeodeMeshException::test( polyhedra_5[1].vertex_id == 2,
        "Wrong polyhedra_5 after polyhedron permute" );
    geode::OpenGeodeMeshException::test( polyhedra_5[2].polyhedron_id == 1,
        "Wrong polyhedra_5 after polyhedron permute" );
    geode::OpenGeodeMeshException::test( polyhedra_5[2].vertex_id == 3,
        "Wrong polyhedra_5 after polyhedron permute" );
}

void test_delete_polyhedron( const geode::TetrahedralSolid3D& solid,
    geode::TetrahedralSolidBuilder3D& builder )
{
    std::vector< bool > to_delete( solid.nb_polyhedra(), false );
    to_delete.front() = true;
    builder.delete_polyhedra( to_delete );
    geode::OpenGeodeMeshException::test(
        solid.nb_polyhedra() == 2, "TetrahedralSolid should have 2 polyhedra" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 0, 0 } ) == 4,
        "TetrahedralSolid facet vertex index is not correct" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 0, 1 } ) == 2,
        "TetrahedralSolid facet vertex index is not correct" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 0, 2 } ) == 1,
        "TetrahedralSolid facet vertex index is not correct" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 0, 3 } ) == 5,
        "TetrahedralSolid facet vertex index is not correct" );
}

void check_same_attribute_ids( const geode::AttributeManager& manager,
    const geode::AttributeManager& manager2 )
{
    auto ids = manager.attribute_ids();
    auto ids2 = manager2.attribute_ids();
    std::sort( ids.begin(), ids.end() );
    std::sort( ids2.begin(), ids2.end() );
    geode::OpenGeodeMeshException::test(
        std::equal( ids.begin(), ids.end(), ids2.begin(), ids2.end() ),
        "Reloaded attribute ids should be the saved ones" );
    for( const auto& id : ids2 )
    {
        geode::OpenGeodeMeshException::test(
            manager2.find_generic_attribute( id )->id() == id,
            "Reloaded attribute should keep its id" );
    }
}

void test_io(
    const geode::TetrahedralSolid3D& solid, const std::string& filename )
{
    geode::save_tetrahedral_solid( solid, filename );
    const auto reloaded = geode::load_one(
        geode::load_tetrahedral_solid< 3 >( filename ), filename );
    geode_unused( reloaded );
    const auto new_solid = geode::load_one(
        geode::load_tetrahedral_solid< 3 >(
            geode::OpenGeodeTetrahedralSolid3D::impl_name_static(), filename ),
        filename );
    geode::OpenGeodeMeshException::test( new_solid->nb_vertices() == 6,
        "Reloaded TetrahedralSolid should have 6 vertices" );
    for( const auto vertex_id : geode::Range{ solid.nb_vertices() } )
    {
        geode::OpenGeodeMeshException::test(
            solid.point( vertex_id )
                .inexact_equal( new_solid->point( vertex_id ) ),
            "Wrong reloaded mesh point coordinates." );
    }
    geode::OpenGeodeMeshException::test( new_solid->facets().nb_facets() == 10,
        "Reloaded TetrahedralSolid should have 10 facets" );
    geode::OpenGeodeMeshException::test( new_solid->edges().nb_edges() == 12,
        "Reloaded TetrahedralSolid should have 12 edges" );
    geode::OpenGeodeMeshException::test( new_solid->nb_polyhedra() == 3,
        "Reloaded TetrahedralSolid should have 3 polyhedra" );
    geode::OpenGeodeMeshException::test( new_solid->id() == solid.id(),
        "Reloaded TetrahedralSolid should keep its id" );
    check_same_attribute_ids( solid.vertex_attribute_manager(),
        new_solid->vertex_attribute_manager() );
    check_same_attribute_ids( solid.polyhedron_attribute_manager(),
        new_solid->polyhedron_attribute_manager() );
}

void test_backward_io( const std::string& filename )
{
    const auto solid = geode::load_one(
        geode::load_tetrahedral_solid< 3 >( filename ), filename );
    geode::OpenGeodeMeshException::test( solid->nb_vertices() == 6,
        "Backward TetrahedralSolid should have 6 vertices" );
    geode::OpenGeodeMeshException::test(
        solid->id() != geode::uuid{ geode::BITSERY::constructor },
        "Backward TetrahedralSolid should have a valid id" );
    geode::OpenGeodeMeshException::test( solid->nb_polyhedra() == 3,
        "Backward TetrahedralSolid should have 3 polyhedra" );
    geode::OpenGeodeMeshException::test( solid->edges().nb_edges() == 12,
        "Backward TetrahedralSolid should have 12 edges" );
    geode::OpenGeodeMeshException::test( solid->facets().nb_facets() == 10,
        "Backward TetrahedralSolid should have 10 facets" );
    for( const auto* name :
        { "polyhedron_around_vertex", "polyhedra_around_vertex" } )
    {
        geode::OpenGeodeMeshException::test(
            !solid->vertex_attribute_manager()
                .attribute_ids_matching_name( name )
                .has_value(),
            "Backward TetrahedralSolid should not have legacy attribute ",
            name );
    }
    for( const auto* name :
        { "tetrahedron_vertices", "tetrahedron_adjacents" } )
    {
        geode::OpenGeodeMeshException::test(
            !solid->polyhedron_attribute_manager()
                .attribute_ids_matching_name( name )
                .has_value(),
            "Backward TetrahedralSolid should not have legacy attribute ",
            name );
    }
    test_is_on_border( *solid );
}

void test_clone( const geode::TetrahedralSolid3D& solid )
{
    geode::AttributeProperties attribute_properties;
    attribute_properties.assignable = false;
    attribute_properties.interpolable = true;
    attribute_properties.transferable = true;
    geode::AttributeValues< geode::index_t > attribute_values;
    attribute_values.default_value = 0;
    attribute_values.no_value = geode::NO_ID;
    auto attr_from_id =
        solid.facets()
            .facet_attribute_manager()
            .create_attribute< geode::VariableAttribute, geode::index_t >(
                "facet_id", attribute_values, attribute_properties );
    auto attr_from =
        solid.facets()
            .facet_attribute_manager()
            .find_attribute< geode::VariableAttribute, geode::index_t >(
                attr_from_id );
    for( const auto f : geode::Range{ solid.facets().nb_facets() } )
    {
        attr_from->set_value( f, f );
    }
    auto attr_edge_from_id =
        solid.edges()
            .edge_attribute_manager()
            .create_attribute< geode::VariableAttribute, geode::index_t >(
                "edge_id", attribute_values, attribute_properties );
    auto attr_edge_from =
        solid.edges()
            .edge_attribute_manager()
            .find_attribute< geode::VariableAttribute, geode::index_t >(
                attr_edge_from_id );
    for( const auto e : geode::Range{ solid.edges().nb_edges() } )
    {
        attr_edge_from->set_value( e, e );
    }

    const auto solid2 = solid.clone();
    geode::OpenGeodeTetrahedralSolid3D solid4{ std::move(
        *dynamic_cast< geode::OpenGeodeTetrahedralSolid3D* >(
            solid2.get() ) ) };
    const auto attr_to =
        solid4.facets()
            .facet_attribute_manager()
            .find_read_only_attribute< geode::index_t >( attr_from_id );
    for( const auto v : geode::Range{ solid4.nb_vertices() } )
    {
        geode::OpenGeodeMeshException::test(
            solid4.point( v ) == solid.point( v ),
            "Wrong cloned mesh point coordinates." );
    }
    for( const auto p : geode::Range{ solid4.nb_polyhedra() } )
    {
        for( const auto f : geode::LRange{ 4 } )
        {
            for( const auto v : geode::LRange{ 3 } )
            {
                geode::OpenGeodeMeshException::test(
                    solid4.polyhedron_facet_vertex( { { p, f }, v } )
                        == solid.polyhedron_facet_vertex( { { p, f }, v } ),
                    "polyhedron_facet_vertex should match" );
            }
        }
    }
    for( const auto f : geode::Range{ solid.facets().nb_facets() } )
    {
        geode::OpenGeodeMeshException::test(
            attr_from->value( f ) == attr_to->value( f ),
            "Error in facet attribute transfer during cloning" );
        const auto from_vertices = solid.facets().facet_vertices( f );
        const auto to_vertices = solid4.facets().facet_vertices( f );
        for( const auto v : geode::Indices{ from_vertices } )
        {
            geode::OpenGeodeMeshException::test(
                from_vertices[v] == to_vertices[v],
                "Error in facet vertices transfer during cloning" );
        }
    }
    for( const auto v : geode::Range{ solid4.nb_vertices() } )
    {
        geode::OpenGeodeMeshException::test(
            solid.polyhedra_around_vertex( v )
                == solid4.polyhedra_around_vertex( v ),
            "Polyhedra around vertex should match during cloning" );
    }
    const auto attr_edge_to =
        solid4.edges()
            .edge_attribute_manager()
            .find_read_only_attribute< geode::index_t >( attr_edge_from_id );
    for( const auto e : geode::Range{ solid.edges().nb_edges() } )
    {
        geode::OpenGeodeMeshException::test(
            attr_edge_from->value( e ) == attr_edge_to->value( e ),
            "Error in edge attribute transfer during cloning" );
    }
    geode::OpenGeodeMeshException::test(
        solid4.nb_vertices() == 6, "TetrahedralSolid2 should have 6 vertices" );
    geode::OpenGeodeMeshException::test(
        solid4.facets().nb_facets() == solid.facets().nb_facets(),
        "TetrahedralSolid2 should have same number of facets" );
    geode::OpenGeodeMeshException::test( solid4.nb_polyhedra() == 2,
        "TetrahedralSolid2 should have 2 polyhedra" );
}

void test_delete_all( const geode::TetrahedralSolid3D& solid,
    geode::TetrahedralSolidBuilder3D& builder )
{
    builder.delete_isolated_vertices();
    geode::OpenGeodeMeshException::test(
        solid.nb_vertices() == 5, "TetrahedralSolid should have 5 vertices" );
    geode::OpenGeodeMeshException::test( solid.facets().nb_facets() == 7,
        "TetrahedralSolid should have 4 facets" );
    geode::OpenGeodeMeshException::test( solid.nb_polyhedra() == 2,
        "TetrahedralSolid should have 1 polyhedron" );

    std::vector< bool > to_delete( solid.nb_polyhedra(), true );
    builder.delete_polyhedra( to_delete );
    geode::OpenGeodeMeshException::test(
        solid.nb_vertices() == 5, "TetrahedralSolid should have 5 vertices" );
    geode::OpenGeodeMeshException::test( solid.facets().nb_facets() == 7,
        "TetrahedralSolid should have 7 facet" );
    geode::OpenGeodeMeshException::test( solid.nb_polyhedra() == 0,
        "TetrahedralSolid should have 0 polyhedron" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedra_around_vertex( 0 ).empty(),
        "No more polyhedron around vertices" );

    std::vector< bool > f_to_delete( solid.facets().nb_facets(), true );
    builder.facets_builder().delete_facets( f_to_delete );
    geode::OpenGeodeMeshException::test( solid.facets().nb_facets() == 0,
        "TetrahedralSolid should have 0 facet" );

    builder.delete_isolated_vertices();
    geode::OpenGeodeMeshException::test(
        solid.nb_vertices() == 0, "TetrahedralSolid should have 0 vertex" );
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

void check_v18_5( const geode::TetrahedralSolid3D& solid )
{
    geode::OpenGeodeMeshException::test(
        solid.nb_vertices() == 6 && solid.nb_polyhedra() == 3,
        "v18_5 TetrahedralSolid has wrong number of elements" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( { 2, 2 } ) == 4,
        "v18_5 TetrahedralSolid has wrong polyhedron vertex" );
    geode::index_t nb_adjacents{ 0 };
    for( const auto p : geode::Range{ solid.nb_polyhedra() } )
    {
        for( const auto f : geode::LRange{ 4 } )
        {
            if( solid.polyhedron_adjacent( { p, f } ) )
            {
                nb_adjacents++;
            }
        }
    }
    geode::OpenGeodeMeshException::test(
        nb_adjacents == 4, "v18_5 TetrahedralSolid has wrong adjacencies" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedra_around_vertex( 5 ).size() == 3
            && solid.polyhedra_around_vertex( 0 ).size() == 1,
        "v18_5 TetrahedralSolid has wrong polyhedra around vertex" );
    geode::OpenGeodeMeshException::test( solid.edges().nb_edges() == 12,
        "v18_5 TetrahedralSolid has wrong number of edges" );
    geode::OpenGeodeMeshException::test( solid.facets().nb_facets() == 10,
        "v18_5 TetrahedralSolid has wrong number of facets" );
    check_user_value( solid.vertex_attribute_manager(), 5 );
    check_user_value( solid.polyhedron_attribute_manager(), 2 );
    check_user_value( solid.edges().edge_attribute_manager(), 11 );
    check_user_value( solid.facets().facet_attribute_manager(), 9 );
    check_no_legacy_attributes( solid.vertex_attribute_manager(),
        { "polyhedron_around_vertex", "polyhedra_around_vertex" } );
    check_no_legacy_attributes( solid.polyhedron_attribute_manager(),
        { "tetrahedron_vertices", "tetrahedron_adjacents" } );
    check_no_legacy_attributes( solid.edges().edge_attribute_manager(),
        { "counter", "facet_vertices" } );
    check_no_legacy_attributes( solid.facets().facet_attribute_manager(),
        { "counter", "facet_vertices" } );
}

void test_backward_v18_5()
{
    const auto solid_filename =
        absl::StrCat( geode::DATA_PATH, "backward_io/v18_5/v18_5.og_tso3d" );
    const auto solid = geode::load_one(
        geode::load_tetrahedral_solid< 3 >( solid_filename ), solid_filename );
    check_v18_5( *solid );
    const auto filename =
        absl::StrCat( "v18_5_reload.", solid->native_extension() );
    geode::save_tetrahedral_solid( *solid, filename );
    check_v18_5( *geode::load_one(
        geode::load_tetrahedral_solid< 3 >( filename ), filename ) );
}

std::unique_ptr< geode::TetrahedralSolid3D > create_solid_with_points(
    geode::index_t nb_points )
{
    auto solid = geode::TetrahedralSolid3D::create(
        geode::OpenGeodeTetrahedralSolid3D::impl_name_static() );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    for( const auto p : geode::Range{ nb_points } )
    {
        builder->create_point( geode::Point3D{ { static_cast< double >( p % 3 ),
            static_cast< double >( p % 5 ), static_cast< double >( p ) } } );
    }
    return solid;
}

void check_vertex_link(
    const geode::TetrahedralSolid3D& solid, geode::index_t vertex )
{
    const auto polyhedron_vertex = solid.polyhedron_around_vertex( vertex );
    geode::OpenGeodeMeshException::test( polyhedron_vertex.has_value(),
        "Vertex ", vertex, " should not be isolated" );
    geode::OpenGeodeMeshException::test(
        solid.polyhedron_vertex( polyhedron_vertex.value() ) == vertex,
        "Vertex ", vertex, " is linked to a wrong polyhedron vertex" );
}

void test_set_polyhedron_vertex_relink()
{
    auto solid = create_solid_with_points( 6 );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    builder->create_tetrahedron( { 0, 1, 2, 3 } );
    builder->create_tetrahedron( { 1, 2, 3, 4 } );
    builder->compute_polyhedron_adjacencies();
    const auto around = solid->polyhedron_around_vertex( 1 );
    geode::OpenGeodeMeshException::test(
        around.has_value() && around->polyhedron_id == 1,
        "Vertex 1 should be linked to tetrahedron 1" );
    builder->set_polyhedron_vertex( around.value(), 5 );
    check_vertex_link( *solid, 1 );
    check_vertex_link( *solid, 5 );
    geode::OpenGeodeMeshException::test(
        solid->polyhedron_around_vertex( 1 )->polyhedron_id == 0,
        "Vertex 1 should now be linked to tetrahedron 0" );
}

void test_non_manifold_facet_adjacencies()
{
    auto solid = create_solid_with_points( 6 );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    builder->create_tetrahedron( { 0, 1, 2, 3 } );
    builder->create_tetrahedron( { 0, 1, 2, 4 } );
    builder->create_tetrahedron( { 0, 1, 2, 5 } );
    builder->compute_polyhedron_adjacencies();
    for( const auto t : geode::Range{ 3 } )
    {
        geode::OpenGeodeMeshException::test(
            solid->polyhedron_facets_on_border( t ).size() == 4, "Tetrahedron ",
            t,
            " should have all its facets on border: facet (0,1,2) is "
            "shared by 3 tetrahedra" );
    }
}

void test_delete_polyhedron_at_pinched_vertex()
{
    auto solid = create_solid_with_points( 7 );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    builder->create_tetrahedron( { 0, 1, 2, 3 } );
    builder->create_tetrahedron( { 0, 4, 5, 6 } );
    builder->compute_polyhedron_adjacencies();
    std::vector< bool > to_delete{ false, true };
    builder->delete_polyhedra( to_delete );
    geode::OpenGeodeMeshException::test( solid->nb_polyhedra() == 1,
        "Solid should have 1 tetrahedron after deletion" );
    check_vertex_link( *solid, 0 );
    for( const auto v : geode::Range{ 4, 7 } )
    {
        geode::OpenGeodeMeshException::test( solid->is_vertex_isolated( v ),
            "Vertex ", v, " should be isolated after deletion" );
    }
}

void test_permute_vertices_with_isolated_vertex()
{
    std::vector< geode::index_t > permutation{ 0, 1, 2, 3, 4 };
    do
    {
        auto solid = create_solid_with_points( 5 );
        auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
        builder->create_tetrahedron( { 1, 2, 3, 4 } );
        const auto old2new = builder->permute_vertices( permutation );
        for( const auto old_v : geode::Range{ 5 } )
        {
            const auto new_v = old2new[old_v];
            if( old_v == 0 )
            {
                geode::OpenGeodeMeshException::test(
                    solid->is_vertex_isolated( new_v ),
                    "Isolated vertex should stay isolated after "
                    "permutation" );
            }
            else
            {
                check_vertex_link( *solid, new_v );
            }
        }
    } while( absl::c_next_permutation( permutation ) );
}

void test_isolated_vertex_not_on_border()
{
    auto solid = create_solid_with_points( 5 );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    builder->create_tetrahedron( { 1, 2, 3, 4 } );
    geode::OpenGeodeMeshException::test( !solid->is_vertex_on_border( 0 ),
        "[is_vertex_on_border] Isolated vertex should not be on border" );
    geode::OpenGeodeMeshException::test( solid->is_vertex_on_border( 1 ),
        "[is_vertex_on_border] Vertex of a lone tetrahedron should be on "
        "border" );
}

void test_replace_vertices_chained()
{
    auto solid = create_solid_with_points( 9 );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    builder->create_tetrahedron( { 0, 3, 4, 5 } );
    builder->create_tetrahedron( { 1, 6, 7, 8 } );
    geode::GenericMapping< geode::index_t > mapping;
    mapping.map( 0, 1 );
    mapping.map( 1, 2 );
    builder->replace_vertices( mapping );
    geode::OpenGeodeMeshException::test(
        solid->polyhedron_vertex( { 0, 0 } ) == 1
            && solid->polyhedron_vertex( { 1, 0 } ) == 2,
        "Wrong polyhedron vertices after replace_vertices" );
    geode::OpenGeodeMeshException::test( solid->is_vertex_isolated( 0 ),
        "Vertex 0 should be isolated after replace_vertices" );
    check_vertex_link( *solid, 1 );
    check_vertex_link( *solid, 2 );
}

void test_create_invalid_polyhedron()
{
    auto solid = create_solid_with_points( 5 );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    builder->create_tetrahedron( { 0, 1, 2, 3 } );
    const auto check_invalid = [&solid, &builder](
                                   absl::Span< const geode::index_t > vertices,
                                   const std::string& message ) {
        bool thrown{ false };
        try
        {
            builder->create_polyhedron( vertices, {} );
        }
        catch( const geode::OpenGeodeException& )
        {
            thrown = true;
        }
        geode::OpenGeodeMeshException::test(
            thrown, "Creating ", message, " should throw" );
        geode::OpenGeodeMeshException::test( solid->nb_polyhedra() == 1,
            "Creating ", message, " should not add a polyhedron" );
        geode::OpenGeodeMeshException::test(
            solid->polyhedron_around_vertex( 0 )->polyhedron_id == 0,
            "Creating ", message, " should not change vertex links" );
    };
    check_invalid( std::vector< geode::index_t >{ 0, 1, 4 }, "3 vertices" );
    check_invalid(
        std::vector< geode::index_t >{ 0, 1, 2, 4, 3 }, "5 vertices" );
    check_invalid( std::vector< geode::index_t >{ 0, 1, 2, 42 },
        "an invalid vertex index" );
}

void test_degenerated_tetrahedron_with_repeated_vertex()
{
    auto solid = geode::TetrahedralSolid3D::create(
        geode::OpenGeodeTetrahedralSolid3D::impl_name_static() );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    builder->create_point( geode::Point3D{ { 0, 0, 10 } } );
    builder->create_point( geode::Point3D{ { 0, 0, 0 } } );
    builder->create_point( geode::Point3D{ { 1, 0, 0 } } );
    builder->create_point( geode::Point3D{ { 0, 1, 0 } } );
    builder->create_tetrahedron( { 1, 2, 3, 1 } );
    builder->create_tetrahedron( { 1, 2, 3, 0 } );
    geode::OpenGeodeMeshException::test(
        solid->polyhedron_minimum_height( 0 ) == 0.,
        "Tetrahedron with repeated vertex should have a null height" );
    geode::OpenGeodeMeshException::test( solid->is_polyhedron_degenerated( 0 ),
        "Tetrahedron with repeated vertex should be degenerated" );
    geode::OpenGeodeMeshException::test(
        std::fabs(
            solid->polyhedron_minimum_height( 1 ) - 1. / std::sqrt( 2.01 ) )
            < geode::GLOBAL_EPSILON,
        "Wrong minimum height of tetrahedron 1" );
    geode::OpenGeodeMeshException::test( !solid->is_polyhedron_degenerated( 1 ),
        "Tetrahedron 1 should not be degenerated" );
}

void test_polyhedra_around_non_manifold_vertex()
{
    auto solid = create_solid_with_points( 7 );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    builder->create_tetrahedron( { 0, 1, 2, 3 } );
    builder->create_tetrahedron( { 0, 4, 5, 6 } );
    builder->compute_polyhedron_adjacencies();
    const auto& canonical = solid->polyhedra_around_vertex( 0 );
    const geode::PolyhedraAroundVertex canonical_answer{ { 1, 0 } };
    geode::OpenGeodeMeshException::test(
        canonical == canonical_answer, "Wrong polyhedra around vertex 0" );
    const auto& other = solid->polyhedra_around_vertex( { 0, 0 } );
    const geode::PolyhedraAroundVertex other_answer{ { 0, 0 } };
    geode::OpenGeodeMeshException::test(
        other == other_answer, "Wrong polyhedra around vertex 0 from tet 0" );
    geode::OpenGeodeMeshException::test( canonical == canonical_answer,
        "Previously returned polyhedra around vertex 0 should not change" );
    geode::OpenGeodeMeshException::test(
        solid->polyhedra_around_vertex( 0 ) == canonical_answer,
        "Wrong polyhedra around vertex 0 (second query)" );
    geode::OpenGeodeMeshException::test( other == other_answer,
        "Previously returned polyhedra around vertex 0 from tet 0 should "
        "not change" );
}

struct ReferencePolyhedraAroundVertex
{
    geode::PolyhedraAroundVertex polyhedra;
    bool vertex_is_on_border{ false };
};

// Plain depth-first walk, which defines the expected order of the polyhedra
ReferencePolyhedraAroundVertex reference_polyhedra_around_vertex(
    const geode::SolidMesh3D& solid,
    const geode::PolyhedronVertex& first_polyhedron )
{
    const auto vertex_id = solid.polyhedron_vertex( first_polyhedron );
    ReferencePolyhedraAroundVertex result;
    absl::flat_hash_set< geode::index_t > visited;
    std::stack< geode::PolyhedronVertex > to_visit;
    to_visit.push( first_polyhedron );
    visited.insert( first_polyhedron.polyhedron_id );
    while( !to_visit.empty() )
    {
        const auto current = to_visit.top();
        to_visit.pop();
        result.polyhedra.push_back( current );
        for( const auto& facet : solid.polyhedron_vertex_facets( current ) )
        {
            const auto adjacent = solid.polyhedron_adjacent( facet );
            if( !adjacent )
            {
                result.vertex_is_on_border = true;
                continue;
            }
            if( !visited.insert( adjacent.value() ).second )
            {
                continue;
            }
            if( const auto vertex =
                    solid.vertex_in_polyhedron( adjacent.value(), vertex_id ) )
            {
                to_visit.emplace( adjacent.value(), vertex.value() );
            }
        }
    }
    return result;
}

void check_polyhedra_around_vertices(
    const geode::TetrahedralSolid3D& solid, std::string_view name )
{
    for( const auto v : geode::Range{ solid.nb_vertices() } )
    {
        const auto first_polyhedron = solid.polyhedron_around_vertex( v );
        if( !first_polyhedron )
        {
            geode::OpenGeodeMeshException::test(
                solid.polyhedra_around_vertex( v ).empty(), "[", name,
                "] Isolated vertex ", v, " should have no polyhedra around" );
            continue;
        }
        const auto reference = reference_polyhedra_around_vertex(
            solid, first_polyhedron.value() );
        geode::OpenGeodeMeshException::test(
            solid.polyhedra_around_vertex( v ) == reference.polyhedra, "[",
            name, "] Wrong polyhedra, or wrong order, around vertex ", v );
        geode::OpenGeodeMeshException::test(
            solid.is_vertex_on_border( v ) == reference.vertex_is_on_border,
            "[", name, "] Wrong border flag for vertex ", v );
    }
}

std::unique_ptr< geode::TetrahedralSolid3D > create_tetrahedra_grid(
    geode::index_t nb_cubes )
{
    const auto nb_points = nb_cubes + 1;
    auto solid = create_solid_with_points( nb_points * nb_points * nb_points );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    const std::array< geode::index_t, 3 > steps{ 1, nb_points,
        nb_points * nb_points };
    for( const auto k : geode::Range{ nb_cubes } )
    {
        for( const auto j : geode::Range{ nb_cubes } )
        {
            for( const auto i : geode::Range{ nb_cubes } )
            {
                const auto origin = i + j * steps[1] + k * steps[2];
                // One tetrahedron per path along the cube edges from the
                // origin to the opposite corner
                std::array< geode::index_t, 3 > axes{ 0, 1, 2 };
                do
                {
                    const auto v1 = origin + steps[axes[0]];
                    const auto v2 = v1 + steps[axes[1]];
                    const auto v3 = v2 + steps[axes[2]];
                    builder->create_tetrahedron( { origin, v1, v2, v3 } );
                } while( absl::c_next_permutation( axes ) );
            }
        }
    }
    builder->compute_polyhedron_adjacencies();
    return solid;
}

void unset_some_adjacencies(
    geode::TetrahedralSolid3D& solid, bool on_both_sides )
{
    auto builder = geode::TetrahedralSolidBuilder3D::create( solid );
    for( geode::index_t p = 0; p < solid.nb_polyhedra(); p += 7 )
    {
        const geode::PolyhedronFacet facet{ p,
            static_cast< geode::local_index_t >( p % 4 ) };
        const auto adjacent = solid.polyhedron_adjacent_facet( facet );
        if( !adjacent )
        {
            continue;
        }
        builder->unset_polyhedron_adjacent( facet );
        if( on_both_sides )
        {
            builder->unset_polyhedron_adjacent( adjacent.value() );
        }
    }
}

void test_polyhedra_around_grid_vertices()
{
    constexpr geode::index_t NB_CUBES{ 4 };
    // Center of the grid
    constexpr geode::index_t INTERIOR_VERTEX{ 62 };
    auto solid = create_tetrahedra_grid( NB_CUBES );
    geode::OpenGeodeMeshException::test(
        solid->polyhedra_around_vertex( INTERIOR_VERTEX ).size() == 24
            && !solid->is_vertex_on_border( INTERIOR_VERTEX ),
        "[grid] Wrong polyhedra around an interior vertex" );
    check_polyhedra_around_vertices( *solid, "grid" );

    unset_some_adjacencies( *solid, true );
    check_polyhedra_around_vertices( *solid, "grid with unset adjacencies" );

    auto one_sided = create_tetrahedra_grid( NB_CUBES );
    unset_some_adjacencies( *one_sided, false );
    check_polyhedra_around_vertices(
        *one_sided, "grid with one-sided adjacencies" );

    auto holed = create_tetrahedra_grid( NB_CUBES );
    check_polyhedra_around_vertices( *holed, "grid before deletion" );
    std::vector< bool > to_delete( holed->nb_polyhedra(), false );
    for( geode::index_t p = 0; p < holed->nb_polyhedra(); p += 11 )
    {
        to_delete[p] = true;
    }
    geode::TetrahedralSolidBuilder3D::create( *holed )->delete_polyhedra(
        to_delete );
    check_polyhedra_around_vertices( *holed, "grid with deleted polyhedra" );
}

void test_polyhedra_around_axis_vertices()
{
    constexpr geode::index_t NB_TETRAHEDRA{ 200 };
    auto solid = create_solid_with_points( NB_TETRAHEDRA + 2 );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    for( const auto t : geode::Range{ NB_TETRAHEDRA } )
    {
        builder->create_tetrahedron(
            { 0, 1, t + 2, ( t + 1 ) % NB_TETRAHEDRA + 2 } );
    }
    builder->compute_polyhedron_adjacencies();
    geode::OpenGeodeMeshException::test(
        solid->polyhedra_around_vertex( 0 ).size() == NB_TETRAHEDRA,
        "[ring] All the tetrahedra should be around the axis vertices" );
    check_polyhedra_around_vertices( *solid, "ring" );
}

void test_polyhedra_around_central_vertex()
{
    // Vertex 0 joined to a closed surface: a grid with periodic borders, each
    // cell being cut in 2 triangles. Each tetrahedron has 3 neighbors around
    // vertex 0.
    static constexpr geode::index_t NB_CELLS{ 12 };
    constexpr geode::index_t NB_TETRAHEDRA{ 2 * NB_CELLS * NB_CELLS };
    auto solid = create_solid_with_points( NB_CELLS * NB_CELLS + 1 );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    const auto surface_vertex = []( geode::index_t i, geode::index_t j ) {
        return 1 + i % NB_CELLS + ( j % NB_CELLS ) * NB_CELLS;
    };
    for( const auto j : geode::Range{ NB_CELLS } )
    {
        for( const auto i : geode::Range{ NB_CELLS } )
        {
            const auto v0 = surface_vertex( i, j );
            const auto v1 = surface_vertex( i + 1, j );
            const auto v2 = surface_vertex( i + 1, j + 1 );
            const auto v3 = surface_vertex( i, j + 1 );
            builder->create_tetrahedron( { 0, v0, v1, v2 } );
            builder->create_tetrahedron( { 0, v0, v2, v3 } );
        }
    }
    builder->compute_polyhedron_adjacencies();
    geode::OpenGeodeMeshException::test(
        solid->polyhedra_around_vertex( 0 ).size() == NB_TETRAHEDRA
            && !solid->is_vertex_on_border( 0 ),
        "[central vertex] All the tetrahedra should be around vertex 0" );
    check_polyhedra_around_vertices( *solid, "central vertex" );
}

void test_polyhedra_around_shared_vertex()
{
    auto solid = create_solid_with_points( 7 );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    builder->create_tetrahedron( { 0, 1, 2, 3 } );
    builder->create_tetrahedron( { 4, 0, 5, 6 } );
    builder->compute_polyhedron_adjacencies();
    check_polyhedra_around_vertices( *solid, "shared vertex" );
    for( const auto& first :
        { geode::PolyhedronVertex{ 0, 0 }, geode::PolyhedronVertex{ 1, 1 } } )
    {
        const auto reference =
            reference_polyhedra_around_vertex( *solid, first );
        geode::OpenGeodeMeshException::test(
            solid->polyhedra_around_vertex( first ) == reference.polyhedra,
            "[shared vertex] Wrong polyhedra from tetrahedron ",
            first.polyhedron_id );
    }
}

void test_polyhedra_around_repeated_vertex()
{
    auto solid = create_solid_with_points( 4 );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    builder->create_tetrahedron( { 1, 2, 3, 1 } );
    builder->create_tetrahedron( { 1, 2, 3, 0 } );
    builder->compute_polyhedron_adjacencies();
    check_polyhedra_around_vertices( *solid, "repeated vertex" );
}

void test_polyhedra_around_vertex_unusual_adjacencies()
{
    auto solid = create_solid_with_points( 9 );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    builder->create_tetrahedron( { 0, 1, 2, 3 } );
    builder->create_tetrahedron( { 0, 1, 2, 4 } );
    builder->create_tetrahedron( { 5, 6, 7, 8 } );
    // Tetrahedra 0 and 1 are adjacent through two facets
    for( const auto f : geode::LRange{ 2, 4 } )
    {
        builder->set_polyhedron_adjacent( { 0, f }, 1 );
        builder->set_polyhedron_adjacent( { 1, f }, 0 );
    }
    check_polyhedra_around_vertices( *solid, "two common facets" );
    // Tetrahedron 2 has no vertex in common with tetrahedron 0
    builder->set_polyhedron_adjacent( { 0, 1 }, 2 );
    check_polyhedra_around_vertices( *solid, "adjacent without the vertex" );
}

void test_polyhedra_around_vertex_order()
{
    test_polyhedra_around_grid_vertices();
    test_polyhedra_around_axis_vertices();
    test_polyhedra_around_central_vertex();
    test_polyhedra_around_shared_vertex();
    test_polyhedra_around_repeated_vertex();
    test_polyhedra_around_vertex_unusual_adjacencies();
}

geode::PolyhedraAroundVertex sorted_polyhedra(
    geode::PolyhedraAroundVertex fan )
{
    absl::c_sort( fan, []( const auto& lhs, const auto& rhs ) {
        return std::tie( lhs.polyhedron_id, lhs.vertex_id )
               < std::tie( rhs.polyhedron_id, rhs.vertex_id );
    } );
    return fan;
}

// Query the fans of all the polyhedra, in any order
void check_all_polyhedra_around_vertices(
    const geode::TetrahedralSolid3D& solid, std::string_view name )
{
    for( const auto v : geode::Range{ solid.nb_vertices() } )
    {
        const auto first_polyhedron = solid.polyhedron_around_vertex( v );
        if( !first_polyhedron )
        {
            geode::OpenGeodeMeshException::test(
                solid.polyhedra_around_vertex( v ).empty(), "[", name,
                "] Isolated vertex ", v, " should have no polyhedra around" );
            continue;
        }
        const auto reference = reference_polyhedra_around_vertex(
            solid, first_polyhedron.value() );
        geode::OpenGeodeMeshException::test(
            sorted_polyhedra( solid.polyhedra_around_vertex( v ) )
                == sorted_polyhedra( reference.polyhedra ),
            "[", name, "] Wrong polyhedra around vertex ", v );
        geode::OpenGeodeMeshException::test(
            solid.is_vertex_on_border( v ) == reference.vertex_is_on_border,
            "[", name, "] Wrong border flag for vertex ", v );
    }
    for( const auto p : geode::Range{ solid.nb_polyhedra() } )
    {
        for( const auto v : geode::LRange{ 4 } )
        {
            const geode::PolyhedronVertex vertex{ p, v };
            geode::OpenGeodeMeshException::test(
                sorted_polyhedra( solid.polyhedra_around_vertex( vertex ) )
                    == sorted_polyhedra(
                        reference_polyhedra_around_vertex( solid, vertex )
                            .polyhedra ),
                "[", name, "] Wrong polyhedra around ", vertex.string() );
        }
    }
}

void test_polyhedra_around_vertex_after_creation()
{
    auto solid = create_solid_with_points( 5 );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    builder->create_tetrahedron( { 0, 1, 2, 3 } );
    check_all_polyhedra_around_vertices( *solid, "before creation" );
    builder->create_tetrahedron( { 0, 1, 2, 4 } );
    const geode::PolyhedraAroundVertex new_answer{ { 1, 0 } };
    geode::OpenGeodeMeshException::test(
        solid->polyhedra_around_vertex( 0 ) == new_answer,
        "[creation] The new tetrahedron should be around vertex 0" );
    check_all_polyhedra_around_vertices( *solid, "creation" );
    builder->set_polyhedron_adjacent( { 0, 3 }, 1 );
    builder->set_polyhedron_adjacent( { 1, 3 }, 0 );
    geode::OpenGeodeMeshException::test(
        solid->polyhedra_around_vertex( 0 ).size() == 2,
        "[creation] Both tetrahedra should be around vertex 0" );
    check_all_polyhedra_around_vertices( *solid, "creation and adjacencies" );
}

// Two rings of tetrahedra, around the edges (0, 1) and (0, 2)
std::unique_ptr< geode::TetrahedralSolid3D > create_two_rings()
{
    auto solid = create_solid_with_points( 15 );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    for( const auto ring : geode::Range{ 2 } )
    {
        for( const auto t : geode::Range{ 6 } )
        {
            const auto first = 3 + 6 * ring;
            builder->create_tetrahedron(
                { 0, 1 + ring, first + t, first + ( t + 1 ) % 6 } );
        }
    }
    builder->compute_polyhedron_adjacencies();
    return solid;
}

void test_polyhedra_around_vertex_after_vertex_changes()
{
    auto solid = create_two_rings();
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    const auto isolated =
        builder->create_point( geode::Point3D{ { 9., 9., 9. } } );
    check_all_polyhedra_around_vertices( *solid, "two rings" );
    std::vector< geode::index_t > permutation( solid->nb_vertices() );
    absl::c_iota( permutation, 0 );
    std::swap( permutation.front(), permutation.back() );
    builder->permute_vertices( permutation );
    check_all_polyhedra_around_vertices( *solid, "permuted vertices" );
    for( const auto p : { 0, 3 } )
    {
        for( const auto f : geode::LRange{ 2, 4 } )
        {
            const geode::PolyhedronFacet facet{
                static_cast< geode::index_t >( p ), f
            };
            const auto adjacent = solid->polyhedron_adjacent_facet( facet );
            builder->unset_polyhedron_adjacent( facet );
            builder->unset_polyhedron_adjacent( adjacent.value() );
        }
    }
    builder->permute_vertices( permutation );
    check_all_polyhedra_around_vertices( *solid, "vertices permuted back" );
    builder->permute_vertices( permutation );
    builder->delete_isolated_vertices();
    geode::OpenGeodeMeshException::test( solid->nb_vertices() == isolated,
        "[vertex changes] Wrong number of vertices" );
    check_all_polyhedra_around_vertices( *solid, "deleted vertex" );
}

void check_order_after_vertex_change( const geode::TetrahedralSolid3D& solid,
    absl::Span< const geode::index_t > old2new,
    absl::Span< const geode::PolyhedraAroundVertex > old_fans,
    std::string_view name )
{
    std::vector< geode::PolyhedronVertex > last( solid.nb_vertices() );
    for( const auto p : geode::Range{ solid.nb_polyhedra() } )
    {
        for( const auto v : geode::LRange{ 4 } )
        {
            last[solid.polyhedron_vertex( { p, v } )] = { p, v };
        }
    }
    for( const auto v : geode::Indices{ old2new } )
    {
        const auto new_v = old2new[v];
        if( new_v == geode::NO_ID || new_v == v
            || solid.is_vertex_isolated( new_v ) )
        {
            continue;
        }
        geode::OpenGeodeMeshException::test(
            solid.polyhedron_around_vertex( new_v ) == last[new_v], "[", name,
            "] Vertex ", new_v, " should be linked to its last polyhedron" );
        const auto& expected =
            old_fans.empty()
                ? reference_polyhedra_around_vertex( solid, last[new_v] )
                      .polyhedra
                : old_fans[v];
        geode::OpenGeodeMeshException::test(
            solid.polyhedra_around_vertex( new_v ) == expected, "[", name,
            "] Wrong order of the polyhedra around vertex ", new_v );
    }
}

void test_polyhedra_order_after_vertex_changes()
{
    for( const auto is_queried : { true, false } )
    {
        auto solid = create_tetrahedra_grid( 3 );
        auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
        builder->create_point( geode::Point3D{ { 9., 9., 9. } } );
        const auto query_fans = [&solid, is_queried] {
            std::vector< geode::PolyhedraAroundVertex > fans;
            if( is_queried )
            {
                for( const auto v : geode::Range{ solid->nb_vertices() } )
                {
                    fans.push_back( solid->polyhedra_around_vertex( v ) );
                }
            }
            return fans;
        };
        std::vector< geode::index_t > permutation( solid->nb_vertices() );
        absl::c_iota( permutation, 0 );
        absl::c_reverse( permutation );
        auto fans = query_fans();
        auto old2new = builder->permute_vertices( permutation );
        check_order_after_vertex_change(
            *solid, old2new, fans, "permuted vertices" );
        if( !is_queried )
        {
            // Same permuted mesh, without any fan in cache
            solid = solid->clone();
            builder = geode::TetrahedralSolidBuilder3D::create( *solid );
        }
        // The isolated vertex is now the first one
        fans = query_fans();
        old2new = builder->delete_isolated_vertices();
        check_order_after_vertex_change(
            *solid, old2new, fans, "deleted vertex" );
    }
}

void test_polyhedra_around_vertex_after_polyhedron_changes()
{
    auto solid = create_two_rings();
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    check_all_polyhedra_around_vertices( *solid, "two rings" );
    // The new index of the polyhedron linked to vertex 0 is also an old index
    // of its fan
    std::vector< bool > to_delete( solid->nb_polyhedra(), false );
    to_delete[0] = true;
    to_delete[11] = true;
    builder->delete_polyhedra( to_delete );
    const auto around = solid->polyhedra_around_vertex( 0 );
    geode::OpenGeodeMeshException::test(
        around.size() == 5
            && absl::c_all_of( around,
                []( const auto& polyhedron ) {
                    return polyhedron.polyhedron_id >= 5
                           && polyhedron.polyhedron_id < 10;
                } ),
        "[polyhedron changes] Wrong polyhedra around vertex 0" );
    check_all_polyhedra_around_vertices( *solid, "deleted polyhedra" );
    std::vector< geode::index_t > permutation( solid->nb_polyhedra() );
    absl::c_iota( permutation, 0 );
    std::swap( permutation[1], permutation[8] );
    std::swap( permutation[3], permutation[9] );
    builder->permute_polyhedra( permutation );
    check_all_polyhedra_around_vertices( *solid, "permuted polyhedra" );
}

void test_polyhedra_around_vertex_after_adjacencies()
{
    // Two tetrahedra sharing the facet { 1, 2, 3 }
    const auto create_solid = [] {
        auto solid = create_solid_with_points( 5 );
        auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
        builder->create_tetrahedron( { 0, 1, 2, 3 } );
        builder->create_tetrahedron( { 4, 1, 3, 2 } );
        return solid;
    };
    const auto check = []( const geode::TetrahedralSolid3D& solid,
                           std::string_view name ) {
        for( const auto v : geode::Range{ 1, 4 } )
        {
            geode::OpenGeodeMeshException::test(
                solid.polyhedra_around_vertex( v ).size() == 2, "[", name,
                "] Vertex ", v, " should be surrounded by 2 polyhedra" );
            const auto other_vertex = solid.vertex_in_polyhedron( 0, v );
            geode::OpenGeodeMeshException::test(
                solid.polyhedra_around_vertex( { 0, other_vertex.value() } )
                        .size()
                    == 2,
                "[", name, "] Vertex ", v,
                " should be surrounded by 2 polyhedra from polyhedron 0" );
        }
        check_polyhedra_around_vertices( solid, name );
    };
    const auto query = []( const geode::TetrahedralSolid3D& solid ) {
        for( const auto v : geode::Range{ 1, 4 } )
        {
            for( const auto p : geode::Range{ 2 } )
            {
                const auto vertex = solid.vertex_in_polyhedron( p, v );
                geode::OpenGeodeMeshException::test(
                    solid.polyhedra_around_vertex( { p, vertex.value() } )
                            .size()
                        == 1,
                    "Vertex ", v,
                    " should be surrounded by 1 polyhedron before computing "
                    "the adjacencies" );
            }
        }
    };

    const auto all = create_solid();
    query( *all );
    geode::TetrahedralSolidBuilder3D::create( *all )
        ->compute_polyhedron_adjacencies();
    check( *all, "all adjacencies" );

    const auto subset = create_solid();
    query( *subset );
    const std::array< geode::index_t, 2 > polyhedra{ 0, 1 };
    geode::TetrahedralSolidBuilder3D::create( *subset )
        ->compute_polyhedron_adjacencies( polyhedra );
    check( *subset, "given adjacencies" );
}

void test_polyhedra_around_non_manifold_vertex_after_adjacencies()
{
    // Tetrahedra 0 and 1 share a facet, tetrahedron 2 only shares vertex 0
    const auto solid = create_solid_with_points( 8 );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    builder->create_tetrahedron( { 0, 1, 2, 3 } );
    builder->create_tetrahedron( { 0, 2, 1, 4 } );
    builder->create_tetrahedron( { 0, 5, 6, 7 } );
    const geode::PolyhedraAroundVertex canonical_answer{ { 2, 0 } };
    geode::OpenGeodeMeshException::test(
        solid->polyhedra_around_vertex( 0 ) == canonical_answer,
        "Wrong polyhedra around vertex 0" );
    geode::OpenGeodeMeshException::test(
        solid->polyhedra_around_vertex( { 0, 0 } ).size() == 1,
        "Vertex 0 should be surrounded by 1 polyhedron from polyhedron 0 "
        "before computing the adjacencies" );
    builder->compute_polyhedron_adjacencies();
    geode::OpenGeodeMeshException::test(
        solid->polyhedra_around_vertex( 0 ) == canonical_answer,
        "Wrong polyhedra around vertex 0 after computing the adjacencies" );
    geode::OpenGeodeMeshException::test(
        solid->polyhedra_around_vertex( { 0, 0 } ).size() == 2,
        "Vertex 0 should be surrounded by 2 polyhedra from polyhedron 0 "
        "after computing the adjacencies" );
}

void test_concurrent_polyhedra_around_vertex()
{
    // The window of a race on a first query is a few ns: passing this test does
    // not prove that there is none
    // A strip, with another tetrahedron on each vertex: all the strip
    // vertices are non-manifold
    static constexpr geode::index_t NB_VERTICES{ 500 };
    auto reference = create_solid_with_points( 4 * NB_VERTICES );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *reference );
    for( const auto v : geode::Range{ NB_VERTICES - 3 } )
    {
        builder->create_tetrahedron( { v, v + 1, v + 2, v + 3 } );
    }
    for( const auto v : geode::Range{ NB_VERTICES } )
    {
        const auto other = NB_VERTICES + 3 * v;
        builder->create_tetrahedron( { v, other, other + 1, other + 2 } );
    }
    builder->compute_polyhedron_adjacencies();
    static constexpr geode::index_t NB_ROUNDS{ 10 };
    static constexpr geode::index_t NB_THREADS{ 4 };
    std::atomic< bool > success{ true };
    for( const auto round : geode::Range{ NB_ROUNDS } )
    {
        geode_unused( round );
        const auto solid = reference->clone();
        std::atomic< geode::index_t > nb_ready{ 0 };
        std::vector< std::thread > threads;
        for( const auto thread_id : geode::Range{ NB_THREADS } )
        {
            geode_unused( thread_id );
            threads.emplace_back( [&solid, &nb_ready, &success] {
                nb_ready++;
                while( nb_ready < NB_THREADS )
                {
                    std::this_thread::yield();
                }
                std::vector< const geode::PolyhedraAroundVertex* > strip_fans;
                std::vector< const geode::PolyhedraAroundVertex* > others;
                const auto check = [&]( geode::index_t v ) {
                    const auto first = v < 3 ? 0 : v - 3;
                    const auto last = std::min( v + 1, NB_VERTICES - 3 );
                    const auto& strip = *strip_fans[v];
                    if( strip.size() != last - first
                        || !absl::c_all_of(
                            strip, [v, first, last]( const auto& polyhedron ) {
                                return polyhedron.polyhedron_id >= first
                                       && polyhedron.polyhedron_id < last
                                       && polyhedron.polyhedron_id
                                                  + polyhedron.vertex_id
                                              == v;
                            } ) )
                    {
                        success = false;
                    }
                    const auto& other = *others[v];
                    if( other.size() != 1
                        || other[0]
                               != geode::PolyhedronVertex{
                                   NB_VERTICES - 3 + v, 0 } )
                    {
                        success = false;
                    }
                };
                for( const auto v : geode::Range{ NB_VERTICES } )
                {
                    others.push_back( &solid->polyhedra_around_vertex( v ) );
                    const auto first = v < 3 ? 0 : v - 3;
                    const geode::PolyhedronVertex strip_vertex{ first,
                        static_cast< geode::local_index_t >( v - first ) };
                    strip_fans.push_back(
                        &solid->polyhedra_around_vertex( strip_vertex ) );
                    check( v );
                    if( !solid->is_vertex_on_border( v ) )
                    {
                        success = false;
                    }
                }
                // The fans already returned should not have changed
                for( const auto v : geode::Range{ NB_VERTICES } )
                {
                    check( v );
                }
            } );
        }
        for( auto& thread : threads )
        {
            thread.join();
        }
    }
    geode::OpenGeodeMeshException::test( success.load(),
        "Wrong concurrent polyhedra around vertex computation" );
}

void test_std_hash()
{
    const std::hash< geode::PolyhedronVertex > vertex_hash;
    geode::OpenGeodeMeshException::test(
        vertex_hash( { 1, 1 } ) != vertex_hash( { 2, 2 } ),
        "std::hash of PolyhedronVertex should not collide when ids are "
        "equal" );
    const std::hash< geode::PolyhedronFacet > facet_hash;
    geode::OpenGeodeMeshException::test(
        facet_hash( { 1, 1 } ) != facet_hash( { 2, 2 } ),
        "std::hash of PolyhedronFacet should not collide when ids are "
        "equal" );
    geode::OpenGeodeMeshException::test(
        facet_hash( { 1, 2 } ) != facet_hash( { 2, 1 } ),
        "std::hash of PolyhedronFacet should not be symmetric" );
    const std::hash< geode::PolyhedronFacetVertex > facet_vertex_hash;
    geode::OpenGeodeMeshException::test(
        facet_vertex_hash( { { 3, 1 }, 2 } )
            != facet_vertex_hash( { { 3, 2 }, 1 } ),
        "std::hash of PolyhedronFacetVertex should not collide" );
    const std::hash< geode::PolyhedronFacetEdge > facet_edge_hash;
    geode::OpenGeodeMeshException::test(
        facet_edge_hash( { { 3, 1 }, 2 } )
            != facet_edge_hash( { { 3, 2 }, 1 } ),
        "std::hash of PolyhedronFacetEdge should not collide" );
}

template < typename Function >
void expect_data_error( Function&& function, std::string_view message )
{
    bool thrown{ false };
    try
    {
        function();
    }
    catch( const geode::OpenGeodeException& exception )
    {
        thrown = true;
        geode::OpenGeodeMeshException::test(
            exception.type() == geode::OpenGeodeException::TYPE::data,
            "[Test] ", message, " should be a data error" );
    }
    geode::OpenGeodeMeshException::test(
        thrown, "[Test] ", message, " should throw" );
}

void test_invalid_polyhedron_operations()
{
    auto solid = geode::TetrahedralSolid3D::create();
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    builder->create_vertices( 5 );
    builder->create_tetrahedron( { 0, 1, 2, 3 } );
    builder->create_tetrahedron( { 1, 2, 3, 4 } );
    const auto check_intact = [&solid]( std::string_view when ) {
        geode::OpenGeodeMeshException::test( solid->nb_polyhedra() == 2,
            "[Test] Wrong number of polyhedra after ", when );
        geode::OpenGeodeMeshException::test(
            solid->polyhedron_vertex( { 0, 0 } ) == 0
                && solid->polyhedron_vertex( { 1, 3 } ) == 4,
            "[Test] Polyhedron vertices changed after ", when );
        const auto around_0 = solid->polyhedron_around_vertex( 0 );
        const auto around_4 = solid->polyhedron_around_vertex( 4 );
        geode::OpenGeodeMeshException::test(
            around_0 && around_0->polyhedron_id == 0 && around_4
                && around_4->polyhedron_id == 1,
            "[Test] Polyhedron around vertex changed after ", when );
    };
    expect_data_error(
        [&] {
            geode_unused( builder->permute_polyhedra( { 0 } ) );
        },
        "permute_polyhedra with too few values" );
    check_intact( "short permutation" );
    expect_data_error(
        [&] {
            geode_unused( builder->permute_polyhedra( { 0, 1, 2 } ) );
        },
        "permute_polyhedra with too many values" );
    check_intact( "long permutation" );
    expect_data_error(
        [&] {
            geode_unused( builder->delete_polyhedra( { true } ) );
        },
        "delete_polyhedra with too few flags" );
    check_intact( "short delete flags" );
    expect_data_error(
        [&] {
            geode_unused( builder->delete_polyhedra( { true, false, false } ) );
        },
        "delete_polyhedra with too many flags" );
    check_intact( "long delete flags" );
    expect_data_error(
        [&] {
            geode_unused( builder->delete_polyhedra( { false } ) );
        },
        "delete_polyhedra with too few flags, none to delete" );
    check_intact( "short delete flags, none to delete" );
}

void test_clone_keeps_coordinate_reference_systems()
{
    static constexpr auto SHIFTED_CRS_NAME = "shifted";
    auto solid = geode::TetrahedralSolid3D::create(
        geode::OpenGeodeTetrahedralSolid3D::impl_name_static() );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    builder->create_point( geode::Point3D{ { 0, 0, 0 } } );
    builder->create_point( geode::Point3D{ { 1, 0, 0 } } );
    builder->create_point( geode::Point3D{ { 0, 1, 0 } } );
    builder->create_point( geode::Point3D{ { 0, 0, 1 } } );
    builder->create_tetrahedron( { 0, 1, 2, 3 } );
    auto crs_builder =
        builder->main_coordinate_reference_system_manager_builder();
    crs_builder.register_coordinate_reference_system( SHIFTED_CRS_NAME,
        std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
            solid->vertex_attribute_manager(), SHIFTED_CRS_NAME ) );
    auto& shifted = crs_builder.coordinate_reference_system( SHIFTED_CRS_NAME );
    for( const auto vertex : geode::Range{ solid->nb_vertices() } )
    {
        shifted.set_point(
            vertex, solid->point( vertex ) + geode::Point3D{ { 5, 5, 5 } } );
    }

    const auto clone = solid->clone();
    const auto& clone_manager =
        clone->main_coordinate_reference_system_manager();
    geode::OpenGeodeMeshException::test(
        clone_manager.coordinate_reference_system_exists( SHIFTED_CRS_NAME ),
        "Clone should keep the extra 3D CRS" );
    geode::OpenGeodeMeshException::test(
        clone_manager.active_coordinate_reference_system_name()
            == solid->main_coordinate_reference_system_manager()
                .active_coordinate_reference_system_name(),
        "Clone should keep the active CRS" );
    const auto& clone_shifted =
        clone_manager.find_coordinate_reference_system( SHIFTED_CRS_NAME );
    for( const auto vertex : geode::Range{ solid->nb_vertices() } )
    {
        geode::OpenGeodeMeshException::test(
            clone_shifted.point( vertex ) == shifted.point( vertex ),
            "Wrong clone point in the extra CRS" );
        geode::OpenGeodeMeshException::test(
            clone->point( vertex ) == solid->point( vertex ),
            "Wrong clone point in the active CRS" );
    }
    shifted.set_point( 0, geode::Point3D{ { -1, -1, -1 } } );
    geode::OpenGeodeMeshException::test(
        clone_shifted.point( 0 ) == geode::Point3D{ { 5, 5, 5 } },
        "Clone CRS should not read the source attribute" );
}

std::unique_ptr< geode::TetrahedralSolid3D > create_tetrahedra_strip()
{
    constexpr geode::index_t NB_TETRAHEDRA{ 20000 };
    auto solid = geode::TetrahedralSolid3D::create(
        geode::OpenGeodeTetrahedralSolid3D::impl_name_static() );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );
    builder->create_vertices( NB_TETRAHEDRA + 3 );
    for( const auto tetrahedron : geode::Range{ NB_TETRAHEDRA } )
    {
        builder->create_tetrahedron( { tetrahedron, tetrahedron + 1,
            tetrahedron + 2, tetrahedron + 3 } );
    }
    return solid;
}

void test_concurrent_enable_edges()
{
    const auto solid = create_tetrahedra_strip();
    static constexpr geode::index_t NB_THREADS{ 8 };
    std::atomic< geode::index_t > nb_ready{ 0 };
    std::array< const geode::SolidEdges3D*, NB_THREADS > edges{};
    std::vector< std::thread > threads;
    threads.reserve( NB_THREADS );
    for( const auto thread_id : geode::Range{ NB_THREADS } )
    {
        threads.emplace_back( [&solid, &nb_ready, &edges, thread_id] {
            nb_ready++;
            while( nb_ready < NB_THREADS )
            {
                std::this_thread::yield();
            }
            solid->enable_edges();
            edges[thread_id] = &solid->edges();
        } );
    }
    for( auto& thread : threads )
    {
        thread.join();
    }
    for( const auto* thread_edges : edges )
    {
        geode::OpenGeodeMeshException::test( thread_edges == &solid->edges(),
            "[concurrent enable_edges] Edges should be computed only once" );
    }
}

void test_concurrent_enable_facets()
{
    const auto solid = create_tetrahedra_strip();
    static constexpr geode::index_t NB_THREADS{ 8 };
    std::atomic< geode::index_t > nb_ready{ 0 };
    std::array< const geode::SolidFacets3D*, NB_THREADS > facets{};
    std::vector< std::thread > threads;
    threads.reserve( NB_THREADS );
    for( const auto thread_id : geode::Range{ NB_THREADS } )
    {
        threads.emplace_back( [&solid, &nb_ready, &facets, thread_id] {
            nb_ready++;
            while( nb_ready < NB_THREADS )
            {
                std::this_thread::yield();
            }
            solid->enable_facets();
            facets[thread_id] = &solid->facets();
        } );
    }
    for( auto& thread : threads )
    {
        thread.join();
    }
    for( const auto* thread_facets : facets )
    {
        geode::OpenGeodeMeshException::test( thread_facets == &solid->facets(),
            "[concurrent enable_facets] Facets should be computed only once" );
    }
}

void test()
{
    geode::OpenGeodeMeshLibrary::initialize();
    test_invalid_polyhedron_operations();
    test_backward_v18_5();
    auto solid = geode::TetrahedralSolid3D::create(
        geode::OpenGeodeTetrahedralSolid3D::impl_name_static() );
    auto builder = geode::TetrahedralSolidBuilder3D::create( *solid );

    test_create_vertices( *solid, *builder );
    test_create_tetrahedra( *solid, *builder );
    test_reserve_with_facets_and_edges();
    test_polyhedron_vertices( *solid );
    test_polyhedron_volumes( *solid );
    test_polyhedron_facet_area( *solid );
    test_polyhedron_adjacencies( *solid, *builder );
    test_is_on_border( *solid );
    test_io( *solid, absl::StrCat( "test.", solid->native_extension() ) );
    test_backward_io( absl::StrCat(
        geode::DATA_PATH, "backward_io/v17/v17.", solid->native_extension() ) );
    test_permutation( *solid, *builder );
    test_delete_polyhedron( *solid, *builder );
    test_clone( *solid );
    test_clone_keeps_coordinate_reference_systems();
    test_delete_all( *solid, *builder );
    test_set_polyhedron_vertex_relink();
    test_non_manifold_facet_adjacencies();
    test_delete_polyhedron_at_pinched_vertex();
    test_permute_vertices_with_isolated_vertex();
    test_isolated_vertex_not_on_border();
    test_replace_vertices_chained();
    test_create_invalid_polyhedron();
    test_degenerated_tetrahedron_with_repeated_vertex();
    test_polyhedra_around_non_manifold_vertex();
    test_polyhedra_around_vertex_order();
    test_polyhedra_around_vertex_after_creation();
    test_polyhedra_around_vertex_after_vertex_changes();
    test_polyhedra_order_after_vertex_changes();
    test_polyhedra_around_vertex_after_polyhedron_changes();
    test_polyhedra_around_non_manifold_vertex_after_adjacencies();
    test_polyhedra_around_vertex_after_adjacencies();
    test_concurrent_polyhedra_around_vertex();
    test_concurrent_enable_edges();
    test_concurrent_enable_facets();
    test_std_hash();
}

OPENGEODE_TEST( "tetrahedral-solid" )