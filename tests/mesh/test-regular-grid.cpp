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

#include <fstream>
#include <utility>

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/variable_attribute.hpp>

#include <geode/geometry/bounding_box.hpp>
#include <geode/geometry/coordinate_system.hpp>
#include <geode/geometry/vector.hpp>

#include <geode/mesh/builder/grid_builder.hpp>
#include <geode/mesh/builder/regular_grid_solid_builder.hpp>
#include <geode/mesh/builder/regular_grid_surface_builder.hpp>
#include <geode/mesh/core/regular_grid_solid.hpp>
#include <geode/mesh/core/regular_grid_surface.hpp>
#include <geode/mesh/io/regular_grid_input.hpp>
#include <geode/mesh/io/regular_grid_output.hpp>

#include <geode/tests/common.hpp>

void test_cell_number( const geode::RegularGrid3D& grid )
{
    geode::OpenGeodeMeshException::test(
        grid.nb_polyhedra() == 750, "Wrong total number of cells" );
    geode::OpenGeodeMeshException::test( grid.nb_cells_in_direction( 0 ) == 5,
        "Wrong total number of cells along X" );
    geode::OpenGeodeMeshException::test( grid.nb_cells_in_direction( 1 ) == 10,
        "Wrong total number of cells along Y" );
    geode::OpenGeodeMeshException::test( grid.nb_cells_in_direction( 2 ) == 15,
        "Wrong total number of cells along Z" );
}

void test_cell_size( const geode::RegularGrid3D& grid )
{
    geode::OpenGeodeMeshException::test(
        grid.cell_length_in_direction( 0 ) == 1,
        "Wrong length of cells along X" );
    geode::OpenGeodeMeshException::test(
        grid.cell_length_in_direction( 1 ) == 2,
        "Wrong length of cells along Y" );
    geode::OpenGeodeMeshException::test(
        grid.cell_length_in_direction( 2 ) == 3,
        "Wrong length of cells along Z" );
    geode::OpenGeodeMeshException::test(
        grid.cell_size() == 6, "Wrong cell size" );
}

void test_cell_index( const geode::RegularGrid3D& grid )
{
    geode::OpenGeodeMeshException::test(
        grid.cell_index( { 0, 0, 0 } ) == 0, "Wrong cell index" );
    geode::OpenGeodeMeshException::test(
        grid.cell_index( { 1, 0, 0 } ) == 1, "Wrong cell index" );
    geode::OpenGeodeMeshException::test(
        grid.cell_index( { 0, 1, 0 } ) == 5, "Wrong cell index" );
    geode::OpenGeodeMeshException::test(
        grid.cell_index( { 0, 0, 1 } ) == 50, "Wrong cell index" );
    geode::OpenGeodeMeshException::test(
        grid.cell_index( { 1, 1, 1 } ) == 56, "Wrong cell index" );
    geode::OpenGeodeMeshException::test(
        grid.cell_index( { 2, 2, 2 } ) == 112, "Wrong cell index" );

    geode::OpenGeodeMeshException::test(
        grid.cell_index( grid.cell_indices( 0 ) ) == 0, "Wrong cell index" );
    geode::OpenGeodeMeshException::test(
        grid.cell_index( grid.cell_indices( 1 ) ) == 1, "Wrong cell index" );
    geode::OpenGeodeMeshException::test(
        grid.cell_index( grid.cell_indices( 5 ) ) == 5, "Wrong cell index" );
    geode::OpenGeodeMeshException::test(
        grid.cell_index( grid.cell_indices( 50 ) ) == 50, "Wrong cell index" );
    geode::OpenGeodeMeshException::test(
        grid.cell_index( grid.cell_indices( 56 ) ) == 56, "Wrong cell index" );
    geode::OpenGeodeMeshException::test(
        grid.cell_index( grid.cell_indices( 112 ) ) == 112,
        "Wrong cell index" );

    geode::OpenGeodeMeshException::test(
        grid.next_cell( { 0, 0, 0 }, 0 )
            == geode::Grid3D::CellIndices( { 1, 0, 0 } ),
        "Wrong cell index" );
    geode::OpenGeodeMeshException::test(
        !grid.next_cell( { 4, 0, 0 }, 0 ), "Wrong cell index" );
    geode::OpenGeodeMeshException::test(
        !grid.previous_cell( { 0, 0, 0 }, 1 ), "Wrong cell index" );
    geode::OpenGeodeMeshException::test(
        grid.previous_cell( { 0, 0, 1 }, 2 )
            == geode::Grid3D::CellIndices( { 0, 0, 0 } ),
        "Wrong cell index" );
}

void test_cell_on_border( const geode::RegularGrid3D& grid )
{
    geode::OpenGeodeMeshException::test(
        grid.is_cell_on_border( { { 0, 0, 0 } } ),
        "Vertex is not on border where it should be." );
    geode::OpenGeodeMeshException::test(
        grid.is_cell_on_border( { { 4, 8, 13 } } ),
        "Vertex is not on border where it should be." );
    geode::OpenGeodeMeshException::test(
        !grid.is_cell_on_border( { { 1, 2, 3 } } ),
        "Vertex is on border where it should not be." );
}

void test_vertex_number( const geode::RegularGrid3D& grid )
{
    geode::OpenGeodeMeshException::test(
        grid.nb_vertices() == 1056, "Wrong total number of vertices" );
    geode::OpenGeodeMeshException::test(
        grid.nb_vertices_in_direction( 0 ) == 6,
        "Wrong total number of vertices along X" );
    geode::OpenGeodeMeshException::test(
        grid.nb_vertices_in_direction( 1 ) == 11,
        "Wrong total number of vertices along Y" );
    geode::OpenGeodeMeshException::test(
        grid.nb_vertices_in_direction( 2 ) == 16,
        "Wrong total number of vertices along Z" );
    geode::OpenGeodeMeshException::test(
        grid.nb_cell_vertices() == 8, "Wrong number of vertices in cells" );
    geode::OpenGeodeMeshException::test( grid.nb_vertices_on_borders() == 552,
        "Wrong number of vertices on borders" );
}

void test_vertex_index( const geode::RegularGrid3D& grid )
{
    geode::OpenGeodeMeshException::test(
        grid.vertex_index( { 0, 0, 0 } ) == 0, "Wrong vertex index" );
    geode::OpenGeodeMeshException::test(
        grid.vertex_index( { 1, 0, 0 } ) == 1, "Wrong vertex index" );
    geode::OpenGeodeMeshException::test(
        grid.vertex_index( { 0, 1, 0 } ) == 6, "Wrong vertex index" );
    geode::OpenGeodeMeshException::test(
        grid.vertex_index( { 0, 0, 1 } ) == 66, "Wrong vertex index" );
    geode::OpenGeodeMeshException::test(
        grid.vertex_index( { 1, 1, 1 } ) == 73, "Wrong vertex index" );
    geode::OpenGeodeMeshException::test(
        grid.vertex_index( { 2, 2, 2 } ) == 146, "Wrong vertex index" );

    geode::OpenGeodeMeshException::test(
        grid.vertex_index( grid.vertex_indices( 0 ) ) == 0,
        "Wrong vertex index" );
    geode::OpenGeodeMeshException::test(
        grid.vertex_index( grid.vertex_indices( 1 ) ) == 1,
        "Wrong vertex index" );
    geode::OpenGeodeMeshException::test(
        grid.vertex_index( grid.vertex_indices( 5 ) ) == 5,
        "Wrong vertex index" );
    geode::OpenGeodeMeshException::test(
        grid.vertex_index( grid.vertex_indices( 50 ) ) == 50,
        "Wrong vertex index" );
    geode::OpenGeodeMeshException::test(
        grid.vertex_index( grid.vertex_indices( 56 ) ) == 56,
        "Wrong vertex index" );
    geode::OpenGeodeMeshException::test(
        grid.vertex_index( grid.vertex_indices( 112 ) ) == 112,
        "Wrong vertex index" );

    geode::OpenGeodeMeshException::test(
        grid.next_vertex( { 0, 0, 0 }, 0 )
            == geode::Grid3D::VertexIndices( { 1, 0, 0 } ),
        "Wrong vertex index" );
    geode::OpenGeodeMeshException::test(
        !grid.next_vertex( { 5, 0, 0 }, 0 ), "Wrong vertex index" );
    geode::OpenGeodeMeshException::test(
        !grid.previous_vertex( { 0, 0, 0 }, 1 ), "Wrong vertex index" );
    geode::OpenGeodeMeshException::test(
        grid.previous_vertex( { 0, 0, 1 }, 2 )
            == geode::Grid3D::VertexIndices( { 0, 0, 0 } ),
        "Wrong vertex index" );

    geode::OpenGeodeMeshException::test(
        grid.cell_vertices( { 1, 1, 1 } )[0]
            == geode::Grid3D::VertexIndices( { 1, 1, 1 } ),
        "Wrong cell node vertex index" );
    geode::OpenGeodeMeshException::test(
        grid.cell_vertex_indices( { 1, 1, 1 }, 1 )
            == geode::Grid3D::VertexIndices( { 2, 1, 1 } ),
        "Wrong cell node vertex index" );
    geode::OpenGeodeMeshException::test(
        grid.cell_vertex_indices( { 1, 1, 1 }, 2 )
            == geode::Grid3D::VertexIndices( { 1, 2, 1 } ),
        "Wrong cell node vertex index" );
}

void test_vertex_on_border( const geode::RegularGrid3D& grid )
{
    geode::OpenGeodeMeshException::test(
        grid.is_vertex_on_border( grid.vertex_index( { { 0, 0, 0 } } ) ),
        "Vertex is not on border where it should be." );
    geode::OpenGeodeMeshException::test(
        grid.is_vertex_on_border( grid.vertex_index( { { 0, 9, 0 } } ) ),
        "Vertex is not on border where it should be." );
    geode::OpenGeodeMeshException::test(
        !grid.is_vertex_on_border( grid.vertex_index( { { 1, 2, 3 } } ) ),
        "Vertex is on border where it should not be." );
}

void test_cell_geometry( const geode::RegularGrid3D& grid )
{
    const auto pt0 = grid.point( grid.vertex_index( { 0, 0, 0 } ) );
    geode::OpenGeodeMeshException::test( pt0 == geode::Point3D( { 1.5, 0, 1 } ),
        "Wrong point coordinates: ", pt0.string(), " instead of [1.5, 0, 1]." );
    const auto pt1 = grid.point( grid.vertex_index( { 0, 0, 1 } ) );
    geode::OpenGeodeMeshException::test(
        pt1 == geode::Point3D( { 1.5, -3, 1 } ),
        "Wrong point coordinates: ", pt1.string(),
        " instead of [1.5, -3, 1]." );
    const auto pt2 = grid.point( grid.vertex_index( { 1, 1, 1 } ) );
    geode::OpenGeodeMeshException::test(
        pt2 == geode::Point3D( { -0.5, -3, 2 } ),
        "Wrong point coordinates: ", pt2.string(),
        " instead of [-0.5, -3, 2]." );
    const auto pt3 = grid.point( grid.vertex_index( { 2, 1, 4 } ) );
    geode::OpenGeodeMeshException::test(
        pt3 == geode::Point3D( { -0.5, -12, 3 } ),
        "Wrong point coordinates: ", pt3.string(),
        " instead of [-0.5, -12, 3]." );
    const auto pt4 =
        grid.polyhedron_barycenter( grid.cell_index( { 2, 1, 4 } ) );
    geode::OpenGeodeMeshException::test(
        pt4 == geode::Point3D( { -1.5, -13.5, 3.5 } ),
        "Wrong point coordinates: ", pt4.string(),
        " instead of [-1.5, -13.5, 3.5]." );
}

void test_cell_query( const geode::RegularGrid3D& grid )
{
    geode::OpenGeodeMeshException::test(
        !grid.contains( geode::Point3D( { 0, 0, 0 } ) ),
        "Wrong result on contain: point [0,0,0] is shown inside of grid "
        "where "
        "it is not." );
    geode::OpenGeodeMeshException::test(
        !grid.contains( geode::Point3D( { 1.5, 0, 0 } ) ),
        "Wrong result on contain: point [1.5,0,0] is shown inside of "
        "grid where "
        "it is not." );
    geode::OpenGeodeMeshException::test(
        grid.cells( geode::Point3D( { 0, 0, 0 } ) ).empty(),
        "Wrong query result: point is shown inside of grid where it is "
        "not." );
    auto result = grid.cells( geode::Point3D( { -0.5, -1.5, 1.5 } ) );
    geode::OpenGeodeMeshException::test(
        result.size() == 2
            && result.front() == geode::Grid3D::CellIndices( { 0, 0, 0 } )
            && result.back() == geode::Grid3D::CellIndices( { 0, 1, 0 } ),
        "Wrong query result" );
    result = grid.cells( geode::Point3D( { -5.5, -8, 4.5 } ) );
    geode::OpenGeodeMeshException::test(
        result.size() == 1
            && result.front() == geode::Grid3D::CellIndices( { 3, 3, 2 } ),
        "Wrong query result" );
    result = grid.cells( geode::Point3D( { -4.5, -6 - 1e-10, 4 } ) );
    geode::OpenGeodeMeshException::test(
        result.size() == 8
            && result[0] == geode::Grid3D::CellIndices( { 2, 2, 1 } )
            && result[1] == geode::Grid3D::CellIndices( { 3, 2, 1 } )
            && result[2] == geode::Grid3D::CellIndices( { 2, 3, 1 } )
            && result[3] == geode::Grid3D::CellIndices( { 3, 3, 1 } )
            && result[4] == geode::Grid3D::CellIndices( { 2, 2, 2 } )
            && result[5] == geode::Grid3D::CellIndices( { 3, 2, 2 } )
            && result[6] == geode::Grid3D::CellIndices( { 2, 3, 2 } )
            && result[7] == geode::Grid3D::CellIndices( { 3, 3, 2 } ),
        "Wrong query result" );
    geode::Point3D near_origin_point{ { 1.5 + geode::GLOBAL_EPSILON / 2,
        geode::GLOBAL_EPSILON / 2, 1 - geode::GLOBAL_EPSILON / 2 } };
    geode::OpenGeodeMeshException::test( grid.contains( near_origin_point ),
        "Wrong result on contain: point is shown outside of grid when "
        "it should be inside." );
    result = grid.cells( near_origin_point );
    geode::OpenGeodeMeshException::test(
        result.size() == 1
            && result.front() == geode::Grid3D::CellIndices( { 0, 0, 0 } ),
        "Wrong query result for point near origin." );
    geode::Point3D grid_furthest_point{ { -18.5 - geode::GLOBAL_EPSILON / 2,
        -45 - geode::GLOBAL_EPSILON / 2, 6 + geode::GLOBAL_EPSILON / 2 } };
    geode::OpenGeodeMeshException::test( grid.contains( grid_furthest_point ),
        "Wrong result on contain: point is shown outside of grid when "
        "it should be inside." );
    result = grid.cells( grid_furthest_point );
    geode::OpenGeodeMeshException::test(
        result.size() == 1
            && result.front() == geode::Grid3D::CellIndices( { 4, 9, 14 } ),
        "Wrong query result for point near origin furthest corner." );
}

void test_bounding_box( const geode::RegularGrid3D& grid )
{
    const auto bbox = grid.bounding_box();
    geode::Point3D min{ { -18.5, -45, 1 } };
    geode::Point3D max{ { 1.5, 0, 6 } };
    geode::OpenGeodeMeshException::test( bbox.min() == min,
        "Wrong bounding box min: ", bbox.min().string(), " instead of ",
        min.string() );
    geode::OpenGeodeMeshException::test( bbox.max() == max,
        "Wrong bounding box max: ", bbox.max().string(), " instead of ",
        max.string() );
}

void test_closest_vertex( const geode::RegularGrid3D& grid )
{
    const geode::Point3D p0{ { 1.5, 0, 1 } }; // (0,0,0)
    const geode::Point3D p1{ { -18.5, -45, 6 } }; // (5,10,15)
    const geode::Point3D p2{ { 2, 1, 0 } }; // (0,0,0)
    const geode::Point3D p3{ { -20, -50, 10 } }; // (5,10,15)
    const geode::Point3D p4{ { -2.55, -5.9, 3 } }; // (2,2,2)

    auto result = grid.closest_vertex( p0 );
    geode::Grid3D::VertexIndices answer{ 0, 0, 0 };
    geode::OpenGeodeMeshException::test(
        result == answer, "Wrong result for closest vertex for query p0" );

    result = grid.closest_vertex( p1 );
    answer = { 5, 10, 15 };
    geode::OpenGeodeMeshException::test(
        result == answer, "Wrong result for closest vertex for query p1" );

    result = grid.closest_vertex( p2 );
    answer = { 0, 0, 0 };
    geode::OpenGeodeMeshException::test(
        result == answer, "Wrong result for closest vertex for query p2" );

    result = grid.closest_vertex( p3 );
    answer = { 5, 10, 15 };
    geode::OpenGeodeMeshException::test(
        result == answer, "Wrong result for closest vertex for query p3" );

    result = grid.closest_vertex( p4 );
    answer = { 2, 2, 2 };
    geode::OpenGeodeMeshException::test(
        result == answer, "Wrong result for closest vertex for query p4" );
}

void test_clone( const geode::RegularGrid3D& grid )
{
    geode::AttributeProperties attribute_properties;
    attribute_properties.assignable = false;
    attribute_properties.interpolable = true;
    attribute_properties.transferable = true;
    geode::AttributeValues< int > attribute_values_int;
    attribute_values_int.default_value = 0;
    attribute_values_int.no_value = 0;
    auto attribute_id =
        grid.polyhedron_attribute_manager()
            .create_attribute< geode::VariableAttribute, int >(
                "int_attribute", attribute_values_int, attribute_properties );
    auto attribute =
        grid.polyhedron_attribute_manager()
            .find_attribute< geode::VariableAttribute, int >( attribute_id );
    geode::AttributeValues< double > attribute_values_double;
    attribute_values_double.default_value = 0;
    attribute_values_double.no_value = 0;
    auto attribute_d_id =
        grid.vertex_attribute_manager()
            .create_attribute< geode::VariableAttribute, double >(
                "double_attribute", attribute_values_double,
                attribute_properties );
    auto attribute_d = grid.vertex_attribute_manager()
                           .find_attribute< geode::VariableAttribute, double >(
                               attribute_d_id );
    for( const auto c : geode::Range{ grid.nb_polyhedra() } )
    {
        attribute->set_value( c, 2 * c );
    }
    for( const auto c : geode::Range{ grid.nb_vertices() } )
    {
        attribute_d->set_value( c, 2 * c );
    }
    const auto clone = grid.clone();
    geode::OpenGeodeMeshException::test(
        clone->nb_vertices() == grid.nb_vertices(),
        "Clone wrong number of vertices" );
    geode::OpenGeodeMeshException::test(
        clone->nb_vertices_in_direction( 0 )
            == grid.nb_vertices_in_direction( 0 ),
        "Clone wrong number of vertices in direction 0" );
    geode::OpenGeodeMeshException::test(
        clone->nb_vertices_in_direction( 1 )
            == grid.nb_vertices_in_direction( 1 ),
        "Clone wrong number of vertices in direction 1" );
    geode::OpenGeodeMeshException::test(
        clone->nb_vertices_in_direction( 2 )
            == grid.nb_vertices_in_direction( 2 ),
        "Clone wrong number of vertices in direction 2" );

    geode::OpenGeodeMeshException::test(
        clone->nb_cells() == grid.nb_cells(), "Clone wrong number of cells" );
    geode::OpenGeodeMeshException::test(
        clone->nb_cells_in_direction( 0 ) == grid.nb_cells_in_direction( 0 ),
        "Clone wrong number of cells in direction 0" );
    geode::OpenGeodeMeshException::test(
        clone->nb_cells_in_direction( 1 ) == grid.nb_cells_in_direction( 1 ),
        "Clone wrong number of cells in direction 1" );
    geode::OpenGeodeMeshException::test(
        clone->nb_cells_in_direction( 2 ) == grid.nb_cells_in_direction( 2 ),
        "Clone wrong number of cells in direction 2" );

    geode::OpenGeodeMeshException::test(
        clone->cell_length_in_direction( 0 )
            == grid.cell_length_in_direction( 0 ),
        "Clone wrong cell length in direction 0" );
    geode::OpenGeodeMeshException::test(
        clone->cell_length_in_direction( 1 )
            == grid.cell_length_in_direction( 1 ),
        "Clone wrong cell length in direction 1" );
    geode::OpenGeodeMeshException::test(
        clone->cell_length_in_direction( 2 )
            == grid.cell_length_in_direction( 2 ),
        "Clone wrong cell length in direction 2" );

    geode::OpenGeodeMeshException::test(
        clone->polyhedron_attribute_manager().attribute_exists( attribute_id ),
        "Clone missing attribute" );
    geode::OpenGeodeMeshException::test(
        clone->vertex_attribute_manager().attribute_exists( attribute_d_id ),
        "Clone missing attribute" );
    const auto clone_attribute =
        clone->polyhedron_attribute_manager().find_read_only_attribute< int >(
            attribute_id );
    for( const auto c : geode::TRange< int >{ clone->nb_polyhedra() } )
    {
        geode::OpenGeodeMeshException::test(
            clone_attribute->value( c ) == 2 * c, "Wrong clone attribute" );
    }
    const auto clone_attribute_d =
        clone->vertex_attribute_manager().find_read_only_attribute< double >(
            attribute_d_id );
    for( const auto c : geode::TRange< int >{ clone->nb_vertices() } )
    {
        geode::OpenGeodeMeshException::test(
            clone_attribute_d->value( c ) == 2 * c, "Wrong clone attribute" );
    }
}

void test_io( const geode::RegularGrid3D& grid, std::string_view filename )
{
    geode::save_regular_grid( grid, filename );
    const auto reload =
        geode::load_one( geode::load_regular_grid< 3 >( filename ), filename );
    geode::OpenGeodeMeshException::test(
        grid.nb_cells() == reload->nb_cells(), "Wrong reload nb_cells()" );
    geode::OpenGeodeMeshException::test(
        grid.nb_cells_in_direction( 0 ) == reload->nb_cells_in_direction( 0 ),
        "Wrong reload nb_cells_in_direction(0)" );
    geode::OpenGeodeMeshException::test(
        grid.nb_cells_in_direction( 1 ) == reload->nb_cells_in_direction( 1 ),
        "Wrong reload nb_cells_in_direction(1)" );
    geode::OpenGeodeMeshException::test(
        grid.nb_cells_in_direction( 2 ) == reload->nb_cells_in_direction( 2 ),
        "Wrong reload nb_cells_in_direction(2)" );
}

void test_backward_io( std::string_view filename )
{
    const auto grid =
        geode::load_one( geode::load_regular_grid< 3 >( filename ), filename );
    geode::OpenGeodeMeshException::test(
        grid->nb_cells() == 750, "Wrong Backward grid nb_cells()" );
    geode::OpenGeodeMeshException::test( grid->nb_cells_in_direction( 0 ) == 5,
        "Wrong Backward grid nb_cells_in_direction(0)" );
    geode::OpenGeodeMeshException::test( grid->nb_cells_in_direction( 1 ) == 10,
        "Wrong Backward grid nb_cells_in_direction(1)" );
    geode::OpenGeodeMeshException::test( grid->nb_cells_in_direction( 2 ) == 15,
        "Wrong Backward grid nb_cells_in_direction(2)" );
}

void test_legacy_grid_origin()
{
    const auto grid_v12_filename =
        absl::StrCat( geode::DATA_PATH, "backward_io/v12/test_v12.og_rgd3d" );
    const auto grid_v12 = geode::load_one(
        geode::load_regular_grid< 3 >( grid_v12_filename ), grid_v12_filename );
    const geode::Point3D origin{ { 1.5, 0, 1 } };
    geode::OpenGeodeMeshException::test(
        grid_v12->point( 0 ) == origin, "[v12] Wrong point 0" );
    geode::OpenGeodeMeshException::test(
        grid_v12->grid_point( { 0, 0, 0 } ) == grid_v12->point( 0 ),
        "[v12] Wrong grid origin" );
    for( const auto& vertex : { geode::Grid3D::VertexIndices{ 1, 1, 1 },
             geode::Grid3D::VertexIndices{ 5, 10, 15 } } )
    {
        geode::OpenGeodeMeshException::test(
            grid_v12->grid_point( vertex ).inexact_equal(
                grid_v12->point( grid_v12->vertex_index( vertex ) ) ),
            "[v12] Wrong grid point" );
    }

    const auto grid_v13_filename =
        absl::StrCat( geode::DATA_PATH, "backward_io/v13/v13.og_rgd2d" );
    const auto grid_v13 = geode::load_one(
        geode::load_regular_grid< 2 >( grid_v13_filename ), grid_v13_filename );
    geode::OpenGeodeMeshException::test(
        grid_v13->nb_polygons() == 12, "[v13] Wrong number of cells" );
    geode::OpenGeodeMeshException::test(
        grid_v13->grid_point( { 0, 0 } ) == geode::Point2D{ { 1.5, 1 } },
        "[v13] Wrong grid origin" );
    for( const auto& vertex : { geode::Grid2D::VertexIndices{ 1, 1 },
             geode::Grid2D::VertexIndices{ 3, 4 } } )
    {
        geode::OpenGeodeMeshException::test(
            grid_v13->grid_point( vertex ).inexact_equal(
                grid_v13->point( grid_v13->vertex_index( vertex ) ) ),
            "[v13] Wrong grid point" );
    }
}

void test_io_keeps_coordinate_system()
{
    auto grid = geode::RegularGrid3D::create();
    auto builder = geode::RegularGridBuilder3D::create( *grid );
    const std::array< geode::Vector3D, 3 > directions{ geode::Vector3D{
                                                           { 0.1, 0.2, 0.3 } },
        geode::Vector3D{ { -0.3, 0.1, 0.7 } },
        geode::Vector3D{ { 0.7, -0.3, 0.1 } } };
    builder->initialize_grid( geode::Point3D{ { 12345.678, -9876.54321, 0.3 } },
        { 3, 3, 3 }, directions );
    // Exact directions, differing from the vertex coordinate differences
    // by rounding errors only
    geode::GridBuilder3D{ *grid }.set_grid_directions( directions );
    const auto filename =
        absl::StrCat( "test_coordinate_system.", grid->native_extension() );
    geode::save_regular_grid( *grid, filename );
    const auto reload =
        geode::load_one( geode::load_regular_grid< 3 >( filename ), filename );
    const auto& coordinate_system = grid->grid_coordinate_system();
    const auto& reload_coordinate_system = reload->grid_coordinate_system();
    geode::OpenGeodeMeshException::test(
        coordinate_system.origin() == reload_coordinate_system.origin(),
        "Wrong reloaded grid origin" );
    for( const auto d : geode::LRange{ 3 } )
    {
        geode::OpenGeodeMeshException::test(
            coordinate_system.direction( d ) == directions[d],
            "Saving should not modify grid direction ", d );
        geode::OpenGeodeMeshException::test(
            reload_coordinate_system.direction( d ) == directions[d],
            "Wrong reloaded grid direction ", d );
    }
}

void test_adjacencies2D()
{
    auto grid = geode::RegularGrid2D::create();
    auto builder = geode::RegularGridBuilder2D::create( *grid );
    builder->initialize_grid( geode::Point2D{ { 0., 0. } }, { 10, 10 }, 1 );
    for( const auto p : geode::Range{ grid->nb_polygons() } )
    {
        for( const auto ee : geode::LRange{ grid->nb_polygon_edges( p ) } )
        {
            const auto edge = grid->polygon_adjacent_edge( { p, ee } );
            geode_unused( edge );
        }
    }
}

void test_around_vertex( const geode::RegularGrid3D& grid )
{
    for( const auto v : geode::Range{ grid.nb_vertices() } )
    {
        const auto vertex = grid.vertex_indices( v );
        geode::index_t nb_polyhedra{ 8 };
        for( const auto d : geode::LRange{ 3 } )
        {
            if( vertex[d] == 0
                || vertex[d] == grid.nb_vertices_in_direction( d ) - 1 )
            {
                nb_polyhedra /= 2;
            }
        }
        const auto nb_polyhedra_around =
            grid.polyhedra_around_vertex( v ).size();
        geode::OpenGeodeMeshException::test(
            nb_polyhedra_around == nb_polyhedra,
            "Wrong number of polyhedra around vertex ", v, "(",
            nb_polyhedra_around, "/", nb_polyhedra, ")" );
    }
    const auto around_0 = grid.vertices_around_vertex( 0 );
    geode::OpenGeodeMeshException::test( around_0.size() == 3,
        "There should be 3 vertices around vertex 0, not ", around_0.size() );
    for( const auto vertex_id : around_0 )
    {
        geode::OpenGeodeMeshException::test(
            vertex_id == 1 || vertex_id == 6 || vertex_id == 66,
            "Wrong value of vertices around vertex 0." );
    }
    const auto around_73 = grid.vertices_around_vertex( 73 );
    geode::OpenGeodeMeshException::test( around_73.size() == 6,
        "There should be 6 vertices around vertex 73, not ", around_73.size() );
    for( const auto vertex_id : around_73 )
    {
        geode::OpenGeodeMeshException::test(
            vertex_id == 72 || vertex_id == 74 || vertex_id == 67
                || vertex_id == 79 || vertex_id == 7 || vertex_id == 139,
            "Wrong value of vertices around vertex 73." );
    }
}

void test_grid( const geode::RegularGrid3D& grid )
{
    test_cell_number( grid );
    test_cell_index( grid );
    test_vertex_number( grid );
    test_vertex_index( grid );
    test_vertex_on_border( grid );
    test_around_vertex( grid );
    test_cell_geometry( grid );
    test_cell_query( grid );
    test_bounding_box( grid );
    test_closest_vertex( grid );
    test_clone( grid );
    test_io( grid, absl::StrCat( "test.", grid.native_extension() ) );
}

void test_old_io()
{
    geode::Logger::debug( "Reading old grid." );
    const auto old_grid_filename =
        absl::StrCat( geode::DATA_PATH, "old_grid.og_rgd3d" );
    const auto old_grid = geode::load_one(
        geode::load_regular_grid< 3 >( old_grid_filename ), old_grid_filename );
    const auto bbox = old_grid->bounding_box();
    const auto grid_bbox = old_grid->grid_bounding_box();
    geode::OpenGeodeMeshException::test(
        bbox.min() == grid_bbox.min() && bbox.max() == grid_bbox.max(),
        "Different results for bounding_box and grid_bounding_box" );
    const auto grid_point = old_grid->grid_point( { 0, 0, 0 } );
    const auto& point = old_grid->point( 0 );
    geode::OpenGeodeMeshException::test(
        grid_point == point, "Different results for grid_point and point" );

    geode::Logger::debug( "Reading v12." );
    const auto grid_v12_filename = absl::StrCat( geode::DATA_PATH,
        "backward_io/v12/test_v12.", old_grid->native_extension() );
    auto grid_v12 = geode::load_one(
        geode::load_regular_grid< 3 >( grid_v12_filename ), grid_v12_filename );
    geode::Logger::debug( "Reading v12 point." );
    SDEBUG( grid_v12->point( 0 ) );
    auto builder_v12 = geode::RegularGridBuilder3D::create( *grid_v12 );
    builder_v12->update_origin_and_directions( geode::Point3D{ { 1.5, 0, 1 } },
        { geode::Vector3D{ { 0, 0, 1 } }, geode::Vector3D{ { -2, 0, 0 } },
            geode::Vector3D{ { 0, -3, 0 } } } );
    test_grid( *grid_v12 );
    geode::Logger::debug( "Reading v17." );
    test_backward_io( absl::StrCat( geode::DATA_PATH, "backward_io/v17/v17.",
        old_grid->native_extension() ) );
}

void test_update_origin_on_rotated_grid()
{
    auto grid3d = geode::RegularGrid3D::create();
    auto builder3d = geode::RegularGridBuilder3D::create( *grid3d );
    builder3d->initialize_grid( geode::Point3D{ { 1.5, 0, 1 } }, { 2, 3, 4 },
        { geode::Vector3D{ { 0, 0, 1 } }, geode::Vector3D{ { -2, 0, 0 } },
            geode::Vector3D{ { 0, -3, 0 } } } );
    builder3d->update_origin( geode::Point3D{ { -4, 7, 2 } } );
    for( const auto v : geode::Range{ grid3d->nb_vertices() } )
    {
        const auto expected = grid3d->grid_point( grid3d->vertex_indices( v ) );
        geode::OpenGeodeMeshException::test(
            grid3d->point( v ).inexact_equal( expected ),
            "[Test] Wrong 3D point after update_origin on a rotated grid: ",
            grid3d->point( v ).string(), " instead of ", expected.string() );
    }

    auto grid2d = geode::RegularGrid2D::create();
    auto builder2d = geode::RegularGridBuilder2D::create( *grid2d );
    builder2d->initialize_grid( geode::Point2D{ { 1.5, 0 } }, { 3, 4 },
        { geode::Vector2D{ { 1, 1 } }, geode::Vector2D{ { -2, 2 } } } );
    builder2d->update_origin( geode::Point2D{ { -4, 7 } } );
    for( const auto v : geode::Range{ grid2d->nb_vertices() } )
    {
        const auto expected = grid2d->grid_point( grid2d->vertex_indices( v ) );
        geode::OpenGeodeMeshException::test(
            grid2d->point( v ).inexact_equal( expected ),
            "[Test] Wrong 2D point after update_origin on a rotated grid: ",
            grid2d->point( v ).string(), " instead of ", expected.string() );
    }
}

template < geode::index_t dimension >
void test_initialize_grid_with_directions_failure(
    const std::array< geode::index_t, dimension >& cells_number,
    const std::array< geode::Vector< dimension >, dimension >& directions,
    std::string_view context )
{
    auto grid = geode::RegularGrid< dimension >::create();
    auto builder = geode::RegularGridBuilder< dimension >::create( *grid );
    bool thrown{ false };
    try
    {
        builder->initialize_grid(
            geode::Point< dimension >{}, cells_number, directions );
    }
    catch( const geode::OpenGeodeException& )
    {
        thrown = true;
    }
    geode::OpenGeodeMeshException::test(
        thrown, "[Test] initialize_grid should throw with ", context );
    for( const auto d : geode::LRange{ dimension } )
    {
        geode::Vector< dimension > unit_direction;
        unit_direction.set_value( d, 1 );
        geode::OpenGeodeMeshException::test(
            grid->cell_length_in_direction( d ) == 1
                && grid->grid_coordinate_system().direction( d )
                       == unit_direction,
            "[Test] Grid directions should be unchanged after a failed "
            "initialize_grid with ",
            context );
    }
}

void test_initialize_grid_with_directions_failures()
{
    test_initialize_grid_with_directions_failure< 3 >( { 2, 3, 4 },
        { geode::Vector3D{ { 0, 0, 1 } }, geode::Vector3D{},
            geode::Vector3D{ { 0, -3, 0 } } },
        "a null 3D direction" );
    test_initialize_grid_with_directions_failure< 3 >( { 65535, 65535, 1 },
        { geode::Vector3D{ { 0, 0, 1 } }, geode::Vector3D{ { -2, 0, 0 } },
            geode::Vector3D{ { 0, -3, 0 } } },
        "a 3D vertex overflow" );
    test_initialize_grid_with_directions_failure< 2 >( { 3, 4 },
        { geode::Vector2D{ { 1, 1 } }, geode::Vector2D{} },
        "a null 2D direction" );
}

template < geode::index_t dimension >
void check_grid_clone( const geode::RegularGrid< dimension >& grid,
    const geode::RegularGrid< dimension >& clone,
    const geode::uuid& attribute_id,
    std::string_view context )
{
    geode::OpenGeodeMeshException::test( clone.nb_cells() == grid.nb_cells(),
        "[Test] ", context, " clone has ", clone.nb_cells(),
        " cells instead of ", grid.nb_cells() );
    geode::OpenGeodeMeshException::test(
        clone.nb_vertices() == grid.nb_vertices(), "[Test] ", context,
        " clone has a wrong number of vertices" );
    for( const auto direction : geode::LRange{ dimension } )
    {
        geode::OpenGeodeMeshException::test(
            clone.nb_cells_in_direction( direction )
                == grid.nb_cells_in_direction( direction ),
            "[Test] ", context,
            " clone has a wrong number of cells in "
            "direction ",
            direction );
        geode::OpenGeodeMeshException::test(
            clone.grid_coordinate_system().direction( direction )
                == grid.grid_coordinate_system().direction( direction ),
            "[Test] ", context, " clone has a wrong direction ", direction );
    }
    geode::OpenGeodeMeshException::test(
        clone.grid_coordinate_system().origin()
            == grid.grid_coordinate_system().origin(),
        "[Test] ", context, " clone has a wrong origin" );
    for( const auto vertex : geode::Range{ grid.nb_vertices() } )
    {
        geode::OpenGeodeMeshException::test(
            clone.point( vertex ) == grid.point( vertex ), "[Test] ", context,
            " clone has a wrong point ", vertex );
    }
    const auto clone_attribute =
        clone.cell_attribute_manager().template find_read_only_attribute< int >(
            attribute_id );
    for( const auto cell : geode::Range{ grid.nb_cells() } )
    {
        geode::OpenGeodeMeshException::test(
            clone_attribute->value( cell ) == static_cast< int >( 3 * cell ),
            "[Test] ", context, " clone has a wrong cell attribute" );
    }
}

template < geode::index_t dimension >
std::pair< std::unique_ptr< geode::RegularGrid< dimension > >, geode::uuid >
    create_rotated_grid()
{
    auto grid = geode::RegularGrid< dimension >::create();
    auto builder = geode::RegularGridBuilder< dimension >::create( *grid );
    if constexpr( dimension == 2 )
    {
        builder->initialize_grid( geode::Point2D{ { 1.5, 0 } }, { 3, 4 },
            { geode::Vector2D{ { 1, 1 } }, geode::Vector2D{ { -2, 2 } } } );
    }
    else
    {
        builder->initialize_grid( geode::Point3D{ { 1.5, 0, 1 } }, { 2, 3, 4 },
            { geode::Vector3D{ { 0, 0, 1 } }, geode::Vector3D{ { -2, 0, 0 } },
                geode::Vector3D{ { 0, -3, 0 } } } );
    }
    geode::AttributeValues< int > attribute_values;
    attribute_values.default_value = 0;
    attribute_values.no_value = 0;
    const auto attribute_id =
        grid->cell_attribute_manager()
            .template create_attribute< geode::VariableAttribute, int >(
                "cell_attribute", attribute_values,
                geode::AttributeProperties{} );
    auto attribute =
        grid->cell_attribute_manager()
            .template find_attribute< geode::VariableAttribute, int >(
                attribute_id );
    for( const auto cell : geode::Range{ grid->nb_cells() } )
    {
        attribute->set_value( cell, static_cast< int >( 3 * cell ) );
    }
    return { std::move( grid ), attribute_id };
}

void test_clone_through_base_class()
{
    const auto [grid2d, attribute2d_id] = create_rotated_grid< 2 >();
    const auto clone2d = grid2d->clone();
    check_grid_clone< 2 >(
        *grid2d, *clone2d, attribute2d_id, "RegularGrid2D::clone" );
    const geode::SurfaceMesh2D& surface = *grid2d;
    const auto surface_clone = surface.clone();
    geode::OpenGeodeMeshException::test(
        surface_clone->type_name() == geode::RegularGrid2D::type_name_static(),
        "[Test] SurfaceMesh2D::clone of a RegularGrid2D should be a "
        "RegularGrid2D" );
    const auto& grid2d_clone =
        dynamic_cast< const geode::RegularGrid2D& >( *surface_clone );
    check_grid_clone< 2 >(
        *grid2d, grid2d_clone, attribute2d_id, "SurfaceMesh2D::clone" );

    const auto [grid3d, attribute3d_id] = create_rotated_grid< 3 >();
    const geode::SolidMesh3D& solid = *grid3d;
    const auto solid_clone = solid.clone();
    geode::OpenGeodeMeshException::test(
        solid_clone->type_name() == geode::RegularGrid3D::type_name_static(),
        "[Test] SolidMesh3D::clone of a RegularGrid3D should be a "
        "RegularGrid3D" );
    const auto& grid3d_clone =
        dynamic_cast< const geode::RegularGrid3D& >( *solid_clone );
    check_grid_clone< 3 >(
        *grid3d, grid3d_clone, attribute3d_id, "SolidMesh3D::clone" );
}

void test()
{
    geode::OpenGeodeMeshLibrary::initialize();

    auto grid = geode::RegularGrid3D::create();
    auto builder = geode::RegularGridBuilder3D::create( *grid );
    builder->initialize_grid( geode::Point3D{ { 1.5, 0, 1 } }, { 5, 10, 15 },
        { geode::Vector3D{ { 0, 0, 1 } }, geode::Vector3D{ { -2, 0, 0 } },
            geode::Vector3D{ { 0, -3, 0 } } } );
    test_grid( *grid );
    test_old_io();
    test_legacy_grid_origin();
    test_io_keeps_coordinate_system();
    test_adjacencies2D();
    test_update_origin_on_rotated_grid();
    test_initialize_grid_with_directions_failures();
    test_clone_through_base_class();
}

OPENGEODE_TEST( "regular-grid" )
