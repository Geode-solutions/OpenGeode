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

#include <geode/basic/assert.hpp>
#include <geode/basic/logger.hpp>

#include <geode/geometry/vector.hpp>

#include <geode/basic/attribute_manager.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/regular_grid_solid_builder.hpp>
#include <geode/mesh/builder/solid_mesh_builder.hpp>
#include <geode/mesh/builder/tetrahedral_solid_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/hybrid_solid.hpp>
#include <geode/mesh/core/light_regular_grid.hpp>
#include <geode/mesh/core/regular_grid_solid.hpp>
#include <geode/mesh/core/solid_edges.hpp>
#include <geode/mesh/core/tetrahedral_solid.hpp>
#include <geode/mesh/helpers/convert_solid_mesh.hpp>
#include <geode/mesh/helpers/detail/split_along_solid_facets.hpp>
#include <geode/mesh/io/hybrid_solid_output.hpp>
#include <geode/mesh/io/tetrahedral_solid_output.hpp>

#include "grid-crs-checks.hpp"

// NOLINTBEGIN(*-magic-numbers)

void check_adjacencies_consistency(
    const geode::SolidMesh3D& solid, geode::index_t expected_nb_adjacencies )
{
    geode::index_t nb_adjacencies{ 0 };
    for( const auto p : geode::Range{ solid.nb_polyhedra() } )
    {
        for( const auto f : geode::LRange{ solid.nb_polyhedron_facets( p ) } )
        {
            const auto adjacent = solid.polyhedron_adjacent( { p, f } );
            if( !adjacent )
            {
                continue;
            }
            nb_adjacencies++;
            auto vertices = solid.polyhedron_facet_vertices( { p, f } );
            absl::c_sort( vertices );
            bool found{ false };
            for( const auto adj_f : geode::LRange{
                     solid.nb_polyhedron_facets( adjacent.value() ) } )
            {
                auto adj_vertices = solid.polyhedron_facet_vertices(
                    { adjacent.value(), adj_f } );
                absl::c_sort( adj_vertices );
                if( adj_vertices == vertices )
                {
                    geode::OpenGeodeMeshException::test(
                        solid.polyhedron_adjacent( { adjacent.value(), adj_f } )
                            == p,
                        "Adjacency is not symmetric between polyhedra ", p,
                        " and ", adjacent.value() );
                    found = true;
                    break;
                }
            }
            geode::OpenGeodeMeshException::test( found, "Facet ", f,
                " of polyhedron ", p, " is not shared with its adjacent ",
                adjacent.value() );
        }
    }
    geode::OpenGeodeMeshException::test(
        nb_adjacencies == expected_nb_adjacencies,
        "Wrong number of adjacencies: ", nb_adjacencies, " instead of ",
        expected_nb_adjacencies );
}

void check_positive_volumes( const geode::SolidMesh3D& solid )
{
    for( const auto p : geode::Range{ solid.nb_polyhedra() } )
    {
        const auto volume = solid.polyhedron_volume( p );
        geode::OpenGeodeMeshException::test( volume > 0, "Polyhedron ", p,
            " should have a positive volume, not ", volume );
    }
}

void test_grid_to_solids()
{
    geode::OpenGeodeMeshLibrary::initialize();
    auto mesh_grid = geode::RegularGrid3D::create();
    auto builder = geode::RegularGridBuilder3D::create( *mesh_grid );
    builder->initialize_grid(
        geode::Point3D{ { 1, 1.5, 1.1 } }, { 5, 5, 5 }, 5 );
    const auto tet_solid_from_mesh_grid_1 =
        geode::convert_solid_mesh_into_tetrahedral_solid( *mesh_grid );
    const auto tet_solid_from_mesh_grid_2 =
        geode::convert_grid_into_tetrahedral_solid( *mesh_grid );
    const auto hybrid_solid_from_mesh_grid =
        geode::convert_grid_into_hybrid_solid( *mesh_grid );
    const geode::LightRegularGrid3D light_grid{
        geode::Point3D{ { 1, 1.5, 1.1 } }, { 5, 5, 5 }, { 5, 5, 5 }
    };
    std::vector< geode::index_t > cells_to_densify( 25 );
    absl::c_iota( cells_to_densify, 25 );
    auto tet_solid_from_light_grid =
        geode::convert_grid_into_densified_tetrahedral_solid(
            *mesh_grid, cells_to_densify );
    geode::save_tetrahedral_solid(
        *tet_solid_from_light_grid, "test_densified_tet_from_grid.og_tso3d" );
    const geode::index_t nb_vertices = 6 * 6 * 6;
    geode::OpenGeodeMeshException::test(
        tet_solid_from_mesh_grid_1.value()->nb_vertices() == nb_vertices,
        "Number of vertices in TetrahedralSolid3D from RegularGrid3D as "
        "mesh is not correct." );
    geode::OpenGeodeMeshException::test(
        tet_solid_from_mesh_grid_2->nb_vertices() == nb_vertices,
        "Number of vertices in TetrahedralSolid3D from RegularGrid3D as "
        "grid is not correct." );
    geode::OpenGeodeMeshException::test(
        hybrid_solid_from_mesh_grid->nb_vertices() == nb_vertices,
        "Number of vertices in HybridSolid3D from RegularGrid3D as "
        "grid is not correct." );
    const geode::index_t nb_densified_vertices =
        nb_vertices + 3 * cells_to_densify.size() + 2 * 5 * 6 + 2 * 5 * 5;
    geode::OpenGeodeMeshException::test(
        tet_solid_from_light_grid->nb_vertices() == nb_densified_vertices,
        "Number of vertices in TetrahedralSolid3D from LightRegularGrid "
        "is not correct: ",
        tet_solid_from_light_grid->nb_vertices(), " instead of ",
        nb_densified_vertices );
    const geode::index_t nb_tetrahedra = 5 * 5 * 5 * 6;
    geode::OpenGeodeMeshException::test(
        tet_solid_from_mesh_grid_1.value()->nb_polyhedra() == nb_tetrahedra,
        "Number of tetrahedra in TetrahedralSolid3D from RegularGrid3D "
        "as mesh is not correct." );
    geode::OpenGeodeMeshException::test(
        tet_solid_from_mesh_grid_2->nb_polyhedra() == nb_tetrahedra,
        "Number of tetrahedra in TetrahedralSolid3D from RegularGrid3D "
        "as grid is not correct." );
    geode::OpenGeodeMeshException::test(
        tet_solid_from_mesh_grid_2->nb_polyhedra() == nb_tetrahedra,
        "Number of tetrahedra in TetrahedralSolid3D from RegularGrid3D "
        "as grid is not correct." );
    geode::OpenGeodeMeshException::test(
        hybrid_solid_from_mesh_grid->nb_polyhedra() == mesh_grid->nb_cells(),
        "Number of hexahedra in HybridSolid3D from "
        "RegularGrid is not correct" );
    for( const auto polyhedron_id :
        geode::Range{ tet_solid_from_light_grid->nb_polyhedra() } )
    {
        const auto tet_volume =
            tet_solid_from_light_grid->polyhedron_volume( polyhedron_id );
        geode::OpenGeodeMeshException::test( tet_volume > 0, "Polyhedron ",
            polyhedron_id,
            " in TetrahedralSolid3D from RegularGrid3D should have a positive "
            "volume, not ",
            tet_volume );
    }
    const geode::index_t nb_densified_tetras =
        5 * 5 * ( 2 * 6 + 2 * ( 5 * 2 + 4 ) + 6 * 4 );
    geode::OpenGeodeMeshException::test(
        tet_solid_from_light_grid->nb_polyhedra() == nb_densified_tetras,
        "Number of tetrahedra in TetrahedralSolid3D from "
        "LightRegularGrid "
        "is not correct: ",
        tet_solid_from_light_grid->nb_polyhedra(), " instead of ",
        nb_densified_tetras );

    auto tet_builder =
        geode::TetrahedralSolidBuilder3D::create( *tet_solid_from_light_grid );
    geode::detail::SplitAlongSolidFacets splitter{ *tet_solid_from_light_grid,
        *tet_builder };
    splitter.split_solid_along_facets( {} );
}

void test_hybrid_solid()
{
    geode::OpenGeodeMeshLibrary::initialize();
    std::vector< geode::Point3D > hex_points{
        geode::Point3D{ { 0, 0, 0 } },
        geode::Point3D{ { 1, 0, 0 } },
        geode::Point3D{ { 0, 1, 0 } },
        geode::Point3D{ { 1, 1, 0 } },
        geode::Point3D{ { 0, 0, 1 } },
        geode::Point3D{ { 1, 0, 1 } },
        geode::Point3D{ { 0, 1, 1 } },
        geode::Point3D{ { 1, 1, 1 } },
    };
    auto hex = geode::SolidMesh3D::create();
    auto builder_hex = geode::SolidMeshBuilder3D::create( *hex );
    for( const auto& point : hex_points )
    {
        builder_hex->create_point( point );
    }
    builder_hex->create_polyhedron( { 0, 1, 2, 3, 4, 5, 6, 7 },
        { { 0, 1, 3, 2 }, { 0, 4, 5, 1 }, { 3, 1, 5, 7 }, { 4, 6, 7, 5 },
            { 2, 3, 7, 6 }, { 0, 2, 6, 4 } } );
    auto hybrid_solid_hex = geode::convert_solid_mesh_into_hybrid_solid( *hex );
    geode::save_hybrid_solid(
        *hybrid_solid_hex.value(), "hybrid_solid_hex.og_hso3d" );
    check_positive_volumes( *hybrid_solid_hex.value() );
    std::vector< geode::Point3D > prism_points{
        geode::Point3D{ { 0, 0, 0 } },
        geode::Point3D{ { 1, 0, 0 } },
        geode::Point3D{ { 0.5, 1, 0 } },
        geode::Point3D{ { 0, 0, 1 } },
        geode::Point3D{ { 1, 0, 1 } },
        geode::Point3D{ { 0.5, 1, 1 } },
    };
    auto prism = geode::SolidMesh3D::create();
    auto builder_prism = geode::SolidMeshBuilder3D::create( *prism );
    for( const auto& point : prism_points )
    {
        builder_prism->create_point( point );
    }
    builder_prism->create_polyhedron(
        { 0, 1, 2, 3, 4, 5 }, { { 0, 1, 2 }, { 3, 5, 4 }, { 0, 3, 4, 1 },
                                  { 0, 2, 5, 3 }, { 1, 4, 5, 2 } } );
    auto hybrid_solid_prism =
        geode::convert_solid_mesh_into_hybrid_solid( *prism );
    geode::save_hybrid_solid(
        *hybrid_solid_prism.value(), "hybrid_solid_prism.og_hso3d" );
    check_positive_volumes( *hybrid_solid_prism.value() );
    std::vector< geode::Point3D > pyramid_points{ geode::Point3D{ { 0, 0, 0 } },
        geode::Point3D{ { 1, 0, 0 } }, geode::Point3D{ { 1, 1, 0 } },
        geode::Point3D{ { 0, 1, 0 } }, geode::Point3D{ { 0.5, 0.5, 1 } } };
    auto pyramid = geode::SolidMesh3D::create();
    auto builder_pyramid = geode::SolidMeshBuilder3D::create( *pyramid );
    for( const auto& point : pyramid_points )
    {
        builder_pyramid->create_point( point );
    }
    builder_pyramid->create_polyhedron(
        { 0, 1, 2, 3, 4 }, { { 0, 4, 1 }, { 3, 4, 0 }, { 1, 4, 2 }, { 4, 3, 2 },
                               { 0, 1, 2, 3 } } );
    auto hybrid_solid_pyramid =
        geode::convert_solid_mesh_into_hybrid_solid( *pyramid );
    geode::save_hybrid_solid(
        *hybrid_solid_pyramid.value(), "hybrid_solid_pyramid.og_hso3d" );
    check_positive_volumes( *hybrid_solid_pyramid.value() );
}

void test_hybrid_solid_adjacencies()
{
    auto solid = geode::SolidMesh3D::create();
    auto builder = geode::SolidMeshBuilder3D::create( *solid );
    for( const auto z : geode::Range{ 2 } )
    {
        for( const auto y : geode::Range{ 2 } )
        {
            for( const auto x : geode::Range{ 3 } )
            {
                builder->create_point( geode::Point3D{
                    { static_cast< double >( x ), static_cast< double >( y ),
                        static_cast< double >( z ) } } );
            }
        }
    }
    const std::vector< std::vector< geode::local_index_t > > hex_facets{
        { 0, 1, 3, 2 }, { 0, 4, 5, 1 }, { 3, 1, 5, 7 }, { 4, 6, 7, 5 },
        { 2, 3, 7, 6 }, { 0, 2, 6, 4 }
    };
    for( const auto offset : geode::Range{ 2 } )
    {
        std::vector< geode::index_t > vertices;
        for( const auto v : geode::Range{ 8 } )
        {
            vertices.push_back(
                ( v & 1 ) + offset + 3 * ( ( v >> 1 ) & 1 ) + 6 * ( v >> 2 ) );
        }
        builder->create_polyhedron( vertices, hex_facets );
    }
    builder->compute_polyhedron_adjacencies();
    const auto hybrid = geode::convert_solid_mesh_into_hybrid_solid( *solid );
    geode::OpenGeodeMeshException::test(
        hybrid.has_value(), "Hexahedra should be converted" );
    check_positive_volumes( *hybrid.value() );
    check_adjacencies_consistency( *hybrid.value(), 2 );

    auto prisms = geode::SolidMesh3D::create();
    auto prisms_builder = geode::SolidMeshBuilder3D::create( *prisms );
    prisms_builder->create_point( geode::Point3D{ { 0, 0, 0 } } );
    prisms_builder->create_point( geode::Point3D{ { 1, 0, 0 } } );
    prisms_builder->create_point( geode::Point3D{ { 0, 1, 0 } } );
    prisms_builder->create_point( geode::Point3D{ { 1, 1, 0 } } );
    prisms_builder->create_point( geode::Point3D{ { 0, 0, 1 } } );
    prisms_builder->create_point( geode::Point3D{ { 1, 0, 1 } } );
    prisms_builder->create_point( geode::Point3D{ { 0, 1, 1 } } );
    prisms_builder->create_point( geode::Point3D{ { 1, 1, 1 } } );
    const std::vector< std::vector< geode::local_index_t > > prism_facets{
        { 0, 1, 2 }, { 3, 5, 4 }, { 0, 3, 4, 1 }, { 0, 2, 5, 3 }, { 1, 4, 5, 2 }
    };
    prisms_builder->create_polyhedron( { 0, 1, 2, 4, 5, 6 }, prism_facets );
    prisms_builder->create_polyhedron( { 1, 3, 2, 5, 7, 6 }, prism_facets );
    prisms_builder->compute_polyhedron_adjacencies();
    const auto hybrid_prisms =
        geode::convert_solid_mesh_into_hybrid_solid( *prisms );
    geode::OpenGeodeMeshException::test(
        hybrid_prisms.has_value(), "Prisms should be converted" );
    check_positive_volumes( *hybrid_prisms.value() );
    check_adjacencies_consistency( *hybrid_prisms.value(), 2 );

    auto pyramids = geode::SolidMesh3D::create();
    auto pyramids_builder = geode::SolidMeshBuilder3D::create( *pyramids );
    pyramids_builder->create_point( geode::Point3D{ { 0, 0, 0 } } );
    pyramids_builder->create_point( geode::Point3D{ { 1, 0, 0 } } );
    pyramids_builder->create_point( geode::Point3D{ { 1, 1, 0 } } );
    pyramids_builder->create_point( geode::Point3D{ { 0, 1, 0 } } );
    pyramids_builder->create_point( geode::Point3D{ { 0.5, 0.5, 1 } } );
    pyramids_builder->create_point( geode::Point3D{ { 0.5, -1, 0.5 } } );
    pyramids_builder->create_polyhedron(
        { 0, 1, 2, 3, 4 }, { { 0, 4, 1 }, { 3, 4, 0 }, { 1, 4, 2 }, { 4, 3, 2 },
                               { 0, 1, 2, 3 } } );
    pyramids_builder->create_polyhedron( { 0, 1, 4, 5 },
        { { 0, 1, 2 }, { 1, 3, 2 }, { 0, 2, 3 }, { 0, 3, 1 } } );
    pyramids_builder->compute_polyhedron_adjacencies();
    const auto hybrid_pyramids =
        geode::convert_solid_mesh_into_hybrid_solid( *pyramids );
    geode::OpenGeodeMeshException::test(
        hybrid_pyramids.has_value(), "Pyramid should be converted" );
    check_adjacencies_consistency( *hybrid_pyramids.value(), 2 );
}

void test_tetrahedral_solid_adjacencies()
{
    auto solid = geode::SolidMesh3D::create();
    auto builder = geode::SolidMeshBuilder3D::create( *solid );
    builder->create_point( geode::Point3D{ { 0, 0, 0 } } );
    builder->create_point( geode::Point3D{ { 1, 0, 0 } } );
    builder->create_point( geode::Point3D{ { 0, 1, 0 } } );
    builder->create_point( geode::Point3D{ { 0, 0, 1 } } );
    builder->create_point( geode::Point3D{ { 1, 1, 1 } } );
    const std::vector< std::vector< geode::local_index_t > > facets{
        { 0, 1, 2 }, { 0, 3, 1 }, { 0, 2, 3 }, { 1, 3, 2 }
    };
    builder->create_polyhedron( { 0, 1, 2, 3 }, facets );
    builder->create_polyhedron( { 1, 4, 2, 3 }, facets );
    builder->compute_polyhedron_adjacencies();
    const auto tet_solid =
        geode::convert_solid_mesh_into_tetrahedral_solid( *solid );
    geode::OpenGeodeMeshException::test(
        tet_solid.has_value(), "Tetrahedra should be converted" );
    check_adjacencies_consistency( *tet_solid.value(), 2 );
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

void add_extra_crss(
    geode::SolidMesh3D& solid, geode::SolidMeshBuilder3D& builder )
{
    auto main_builder =
        builder.main_coordinate_reference_system_manager_builder();
    main_builder.register_coordinate_reference_system( "shifted",
        std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
            solid.vertex_attribute_manager(), "shifted" ) );
    auto builder2d = builder.coordinate_reference_system_manager_builder2D();
    builder2d.register_coordinate_reference_system(
        "map", std::make_shared< geode::AttributeCoordinateReferenceSystem2D >(
                   solid.vertex_attribute_manager(), "map" ) );
    builder2d.set_active_coordinate_reference_system( "map" );
    for( const auto v : geode::Range{ solid.nb_vertices() } )
    {
        const auto& point = solid.point( v );
        main_builder.coordinate_reference_system( "shifted" )
            .set_point( v, point + geode::Point3D{ { 10, 10, 10 } } );
        builder2d.coordinate_reference_system( "map" ).set_point(
            v, geode::Point2D{ { point.value( 0 ) + v, point.value( 1 ) } } );
    }
}

void check_extra_crss(
    const geode::SolidMesh3D& input, const geode::SolidMesh3D& result )
{
    const auto& main = result.main_coordinate_reference_system_manager();
    const auto& manager2d = result.coordinate_reference_system_manager2D();
    geode::OpenGeodeMeshException::test(
        main.nb_coordinate_reference_systems() == 2
            && main.coordinate_reference_system_exists( "shifted" )
            && main.active_coordinate_reference_system_name() == "points",
        "[Test] Conversion should keep every 3D CRS" );
    geode::OpenGeodeMeshException::test(
        manager2d.nb_coordinate_reference_systems() == 1
            && manager2d.active_coordinate_reference_system_name() == "map",
        "[Test] Conversion should keep the 2D CRS of a solid" );
    for( const auto v : geode::Range{ input.nb_vertices() } )
    {
        geode::OpenGeodeMeshException::test(
            result.point( v ) == input.point( v )
                && main.find_coordinate_reference_system( "shifted" ).point( v )
                       == input.main_coordinate_reference_system_manager()
                           .find_coordinate_reference_system( "shifted" )
                           .point( v )
                && manager2d.active_coordinate_reference_system().point( v )
                       == input.coordinate_reference_system_manager2D()
                           .active_coordinate_reference_system()
                           .point( v ),
            "[Test] Wrong CRS values on vertex ", v, " after conversion" );
    }
    check_crs_interpolable_flags(
        result.vertex_attribute_manager(), main, true );
    check_crs_interpolable_flags(
        result.vertex_attribute_manager(), manager2d, false );
}

void test_conversions_keep_crss()
{
    auto solid = geode::SolidMesh3D::create();
    auto builder = geode::SolidMeshBuilder3D::create( *solid );
    builder->create_point( geode::Point3D{ { 0, 0, 0 } } );
    builder->create_point( geode::Point3D{ { 1, 0, 0 } } );
    builder->create_point( geode::Point3D{ { 0, 1, 0 } } );
    builder->create_point( geode::Point3D{ { 0, 0, 1 } } );
    builder->create_point( geode::Point3D{ { 1, 1, 1 } } );
    const std::vector< std::vector< geode::local_index_t > > facets{
        { 0, 1, 2 }, { 0, 3, 1 }, { 0, 2, 3 }, { 1, 3, 2 }
    };
    builder->create_polyhedron( { 0, 1, 2, 3 }, facets );
    builder->create_polyhedron( { 1, 4, 2, 3 }, facets );
    builder->compute_polyhedron_adjacencies();
    add_extra_crss( *solid, *builder );
    const auto tet_solid =
        geode::convert_solid_mesh_into_tetrahedral_solid( *solid );
    geode::OpenGeodeMeshException::test(
        tet_solid.has_value(), "[Test] Tetrahedra should be converted" );
    check_extra_crss( *solid, *tet_solid.value() );
    const auto hybrid_solid =
        geode::convert_solid_mesh_into_hybrid_solid( *solid );
    geode::OpenGeodeMeshException::test(
        hybrid_solid.has_value(), "[Test] Hybrid solid should be converted" );
    check_extra_crss( *solid, *hybrid_solid.value() );
}

void test_densify_grid_cells_validation()
{
    auto grid = geode::RegularGrid3D::create();
    auto builder = geode::RegularGridBuilder3D::create( *grid );
    builder->initialize_grid( geode::Point3D{ { 0, 0, 0 } }, { 3, 3, 3 }, 1 );
    const std::array< geode::index_t, 1 > single{ 13 };
    const auto reference =
        geode::convert_grid_into_densified_tetrahedral_solid( *grid, single );
    const std::array< geode::index_t, 2 > duplicated{ 13, 13 };
    const auto densified = geode::convert_grid_into_densified_tetrahedral_solid(
        *grid, duplicated );
    geode::OpenGeodeMeshException::test(
        densified->nb_vertices() == reference->nb_vertices()
            && densified->nb_polyhedra() == reference->nb_polyhedra(),
        "Duplicated cells to densify should be densified once" );
    const std::array< geode::index_t, 1 > out_of_range{ grid->nb_cells() };
    bool has_thrown{ false };
    try
    {
        const auto result =
            geode::convert_grid_into_densified_tetrahedral_solid(
                *grid, out_of_range );
    }
    catch( const geode::OpenGeodeException& )
    {
        has_thrown = true;
    }
    geode::OpenGeodeMeshException::test(
        has_thrown, "Out of range cell to densify should throw" );
}

void test_grid_conversions_keep_crss()
{
    const std::array< geode::index_t, 3 > cells_to_densify{ 0, 5, 7 };
    geode::LightRegularGrid3D light_grid{ geode::Point3D{ { 1, 2, 3 } },
        { 3, 2, 2 }, { 1., 2., 0.5 } };
    grid_crs_checks::add_rotated_crs( light_grid );
    grid_crs_checks::check_light_grid_crss( light_grid,
        *geode::convert_grid_into_tetrahedral_solid( light_grid ),
        "LightRegularGrid into TetrahedralSolid" );
    grid_crs_checks::check_light_grid_crss( light_grid,
        *geode::convert_grid_into_densified_tetrahedral_solid(
            light_grid, cells_to_densify ),
        "LightRegularGrid into densified TetrahedralSolid" );
    grid_crs_checks::check_light_grid_crss( light_grid,
        *geode::convert_grid_into_hybrid_solid( light_grid ),
        "LightRegularGrid into HybridSolid" );

    auto grid = geode::RegularGrid3D::create();
    auto builder = geode::RegularGridBuilder3D::create( *grid );
    builder->initialize_grid( geode::Point3D{ { 1, 2, 3 } }, { 3, 2, 2 }, 1.5 );
    grid_crs_checks::add_attribute_crss( *grid, *builder );
    grid_crs_checks::check_regular_grid_crss(
        *geode::convert_grid_into_tetrahedral_solid( *grid ),
        "RegularGrid into TetrahedralSolid" );
    grid_crs_checks::check_regular_grid_crss(
        *geode::convert_grid_into_densified_tetrahedral_solid(
            *grid, cells_to_densify ),
        "RegularGrid into densified TetrahedralSolid" );
    grid_crs_checks::check_regular_grid_crss(
        *geode::convert_grid_into_hybrid_solid( *grid ),
        "RegularGrid into HybridSolid" );
}

void test()
{
    geode::Logger::set_level( geode::Logger::LEVEL::debug );
    test_grid_to_solids();
    test_hybrid_solid();
    test_hybrid_solid_adjacencies();
    test_tetrahedral_solid_adjacencies();
    test_conversions_keep_crss();
    test_densify_grid_cells_validation();
    test_grid_conversions_keep_crss();
}

OPENGEODE_TEST( "convert-solid" )
// NOLINTEND(*-magic-numbers)