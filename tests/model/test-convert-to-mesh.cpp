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

#include <absl/container/flat_hash_set.h>

#include <geode/basic/assert.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/range.hpp>
#include <geode/basic/uuid.hpp>

#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/solid_mesh.hpp>
#include <geode/mesh/core/surface_mesh.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/builder/polygonal_surface_builder.hpp>
#include <geode/mesh/builder/surface_mesh_builder.hpp>
#include <geode/mesh/builder/tetrahedral_solid_builder.hpp>
#include <geode/mesh/core/mesh_factory.hpp>
#include <geode/mesh/core/polygonal_surface.hpp>
#include <geode/mesh/core/tetrahedral_solid.hpp>
#include <geode/mesh/core/triangulated_surface.hpp>

#include <geode/model/helpers/convert_to_mesh.hpp>
#include <geode/model/helpers/simplicial_brep_creator.hpp>
#include <geode/model/helpers/simplicial_section_creator.hpp>
#include <geode/model/mixin/core/block.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/builder/brep_builder.hpp>
#include <geode/model/representation/builder/section_builder.hpp>
#include <geode/model/representation/core/brep.hpp>
#include <geode/model/representation/core/section.hpp>
#include <geode/model/representation/io/brep_input.hpp>
#include <geode/model/representation/io/section_input.hpp>

#include <geode/tests/common.hpp>

#include "model-crs-checks.hpp"

void run_test_brep()
{
    const auto model_filename =
        absl::StrCat( geode::DATA_PATH, "test_mesh3.og_brep" );
    auto model =
        geode::load_one( geode::load_brep( model_filename ), model_filename );
    const auto curve = std::get< 0 >( geode::convert_brep_into_curve( model ) );
    geode::OpenGeodeModelException::test(
        curve->nb_vertices() == 154, "BRep - Wrong number of curve vertices" );
    geode::OpenGeodeModelException::test(
        curve->nb_edges() == 162, "BRep - Wrong number of curve edges" );
    const auto surface =
        std::get< 0 >( geode::convert_brep_into_surface( model ) );
    geode::OpenGeodeModelException::test( surface->nb_vertices() == 840,
        "BRep - Wrong number of surface vertices" );
    geode::OpenGeodeModelException::test( surface->nb_polygons() == 1716,
        "BRep - Wrong number of surface polygons" );
    const auto solid = std::get< 0 >( geode::convert_brep_into_solid( model ) );
    geode::OpenGeodeModelException::test(
        solid->nb_vertices() == 1317, "BRep - Wrong number of solid vertices" );
    geode::OpenGeodeModelException::test( solid->nb_polyhedra() == 5709,
        "BRep - Wrong number of solid polyhedra" );
}

void run_test_section()
{
    const auto model_filename =
        absl::StrCat( geode::DATA_PATH, "quad.og_sctn" );
    const auto model = geode::load_one(
        geode::load_section( model_filename ), model_filename );

    const auto curve =
        std::get< 0 >( geode::convert_section_into_curve( model ) );
    geode::OpenGeodeModelException::test(
        curve->nb_vertices() == 0, "Section - Wrong number of curve vertices" );
    geode::OpenGeodeModelException::test(
        curve->nb_edges() == 0, "Section - Wrong number of curve edges" );
    const auto surface =
        std::get< 0 >( geode::convert_section_into_surface( model ) );
    geode::OpenGeodeModelException::test( surface->nb_vertices() == 4,
        "Section - Wrong number of surface vertices" );
    geode::OpenGeodeModelException::test( surface->nb_polygons() == 1,
        "Section - Wrong number of surface polygons" );
}

geode::Section create_section_with_dangling_components()
{
    geode::Section section;
    geode::SimplicialSectionCreator creator{ section,
        { geode::Point2D{ { 0, 0 } }, geode::Point2D{ { 1, 0 } },
            geode::Point2D{ { 1, 1 } }, geode::Point2D{ { 0, 1 } },
            geode::Point2D{ { 2, 0 } }, geode::Point2D{ { 3, 0 } },
            geode::Point2D{ { 5, 5 } } } };
    const auto corners =
        creator.create_corners( std::vector< geode::CornerDefinition >{
            { 0 }, { 1 }, { 2 }, { 3 }, { 4 }, { 5 }, { 6 } } );
    const auto lines = creator.create_lines( corners,
        std::vector< geode::LineDefinition >{ { { 0, 1 } }, { { 1, 2 } },
            { { 2, 3 } }, { { 3, 0 } }, { { 4, 5 } }, { { 0, 2 } } } );
    creator.create_surfaces(
        lines, std::vector< geode::SurfaceDefinition >{ { { 0, 1, 2, 3 },
                   { 0, 1, 3, 1, 2, 3 }, { 0, 1, 2, 3 }, {}, {} } } );
    geode::SectionBuilder builder{ section };
    builder.add_corner();
    return section;
}

void run_test_section_dangling_components()
{
    const auto section = create_section_with_dangling_components();
    const auto [curve, curve_mappings] =
        geode::convert_section_into_curve( section );
    geode::OpenGeodeModelException::test( curve->nb_edges() == 6,
        "Dangling Section - Wrong number of curve edges" );
    geode::OpenGeodeModelException::test(
        curve_mappings.corner_vertices_mapping.size() == 6,
        "Dangling Section - Corners not on Lines should not be mapped in "
        "curve" );
    geode::OpenGeodeModelException::test(
        curve_mappings.line_edges_mapping.size() == 6,
        "Dangling Section - Wrong number of mapped curve edges" );

    const auto [surface, surface_mappings] =
        geode::convert_section_into_surface( section );
    geode::OpenGeodeModelException::test( surface->nb_polygons() == 2,
        "Dangling Section - Wrong number of surface polygons" );
    geode::OpenGeodeModelException::test(
        surface_mappings.corner_vertices_mapping.size() == 4,
        "Dangling Section - Corners not on Surfaces should not be mapped "
        "in surface" );
    geode::OpenGeodeModelException::test(
        surface_mappings.line_edges_mapping.size() == 4,
        "Dangling Section - Lines not on Surface edges should not be "
        "mapped in surface" );
}

void run_test_brep_dangling_components()
{
    geode::BRep brep;
    geode::SimplicialBRepCreator creator{ brep,
        { geode::Point3D{ { 0, 0, 0 } }, geode::Point3D{ { 1, 0, 0 } },
            geode::Point3D{ { 0, 1, 0 } }, geode::Point3D{ { 0, 0, 1 } },
            geode::Point3D{ { 0, 0, -1 } } } };
    const auto corners = creator.create_corners(
        std::vector< geode::CornerDefinition >{ { 3 }, { 4 } } );
    const auto lines = creator.create_lines(
        corners, std::vector< geode::LineDefinition >{ { { 3, 4 } } } );
    const auto surfaces = creator.create_surfaces(
        lines, std::vector< geode::SurfaceDefinition >{
                   { { 0, 3, 4 }, { 0, 1, 2 }, {}, {}, {} } } );
    creator.create_blocks(
        surfaces, std::vector< geode::BlockDefinition >{ { { 0, 1, 2, 3, 4 },
                      { 0, 1, 2, 3, 0, 2, 1, 4 }, {}, {}, {}, {} } } );
    const auto [solid, mappings] = geode::convert_brep_into_solid( brep );
    geode::OpenGeodeModelException::test( solid->nb_polyhedra() == 2,
        "Dangling BRep - Wrong number of solid polyhedra" );
    geode::OpenGeodeModelException::test(
        mappings.corner_vertices_mapping.size() == 2,
        "Dangling BRep - Wrong number of mapped corners" );
    geode::OpenGeodeModelException::test(
        mappings.line_edges_mapping.size() == 0,
        "Dangling BRep - Line not on solid edges should not be mapped" );
    geode::OpenGeodeModelException::test(
        mappings.surface_polygons_mapping.size() == 0,
        "Dangling BRep - Surface not on solid facets should not be mapped" );
}

void run_test_unlinked_vertices()
{
    geode::Section section;
    geode::SectionBuilder section_builder{ section };
    const auto& line = section.line( section_builder.add_line() );
    auto line_builder = section_builder.line_mesh_builder( line );
    line_builder->create_point( geode::Point2D{ { 0, 0 } } );
    line_builder->create_point( geode::Point2D{ { 1, 0 } } );
    line_builder->create_point( geode::Point2D{ { 2, 0 } } );
    line_builder->create_edge( 0, 1 );
    line_builder->create_edge( 1, 2 );
    const auto& surface = section.surface( section_builder.add_surface() );
    auto surface_builder = section_builder.surface_mesh_builder( surface );
    surface_builder->create_point( geode::Point2D{ { 0, 1 } } );
    surface_builder->create_point( geode::Point2D{ { 1, 1 } } );
    surface_builder->create_point( geode::Point2D{ { 0, 2 } } );
    surface_builder->create_polygon( { 0, 1, 2 } );
    const auto [curve, curve_mappings] =
        geode::convert_section_into_curve( section );
    geode::OpenGeodeModelException::test( curve->nb_vertices() == 3,
        "Unlinked vertices - Wrong number of curve vertices" );
    geode::OpenGeodeModelException::test(
        curve->edge_vertex( { 0, 0 } ) != curve->edge_vertex( { 0, 1 } ),
        "Unlinked vertices - Degenerated curve edge" );
    const auto [surface_mesh, surface_mappings] =
        geode::convert_section_into_surface( section );
    geode::OpenGeodeModelException::test( surface_mesh->nb_vertices() == 3,
        "Unlinked vertices - Wrong number of surface vertices" );

    geode::BRep brep;
    geode::BRepBuilder brep_builder{ brep };
    const auto& block =
        brep.block( brep_builder.add_block( geode::MeshFactory::default_impl(
            geode::TetrahedralSolid3D::type_name_static() ) ) );
    auto block_builder =
        brep_builder.block_mesh_builder< geode::TetrahedralSolid3D >( block );
    block_builder->create_point( geode::Point3D{ { 0, 0, 0 } } );
    block_builder->create_point( geode::Point3D{ { 1, 0, 0 } } );
    block_builder->create_point( geode::Point3D{ { 0, 1, 0 } } );
    block_builder->create_point( geode::Point3D{ { 0, 0, 1 } } );
    block_builder->create_tetrahedron( { 0, 1, 2, 3 } );
    const auto [solid, solid_mappings] = geode::convert_brep_into_solid( brep );
    geode::OpenGeodeModelException::test( solid->nb_vertices() == 4,
        "Unlinked vertices - Wrong number of solid vertices" );
    geode::OpenGeodeModelException::test(
        solid_mappings.unique_vertices_mapping.size() == 0,
        "Unlinked vertices - Unlinked vertices should not be mapped" );
}

void run_test_block_boundaries()
{
    const auto model_filename =
        absl::StrCat( geode::DATA_PATH, "test_mesh3.og_brep" );
    const auto model =
        geode::load_one( geode::load_brep( model_filename ), model_filename );
    for( const auto& block : model.blocks() )
    {
        const auto [skin, mappings] =
            geode::convert_block_boundaries_into_surface( model, block );
        geode::index_t nb_polygons{ 0 };
        absl::flat_hash_set< geode::index_t > unique_vertices;
        for( const auto& surface : model.boundaries( block ) )
        {
            const auto& mesh = surface.mesh();
            nb_polygons += mesh.nb_polygons();
            for( const auto p : geode::Range{ mesh.nb_polygons() } )
            {
                const auto polygon = mappings.surface_polygons_mapping.in2out(
                    { surface.id(), p } );
                absl::flat_hash_set< geode::index_t > expected;
                absl::flat_hash_set< geode::index_t > found;
                for( const auto v : geode::LRange{ 3 } )
                {
                    const auto unique_vertex =
                        model.unique_vertex( { surface.component_id(),
                            mesh.polygon_vertex( { p, v } ) } );
                    unique_vertices.insert( unique_vertex );
                    expected.insert( mappings.unique_vertices_mapping.in2out(
                        unique_vertex ) );
                    found.insert( skin->polygon_vertex( { polygon, v } ) );
                }
                geode::OpenGeodeModelException::test( expected == found,
                    "Block boundaries - Wrong polygon vertices" );
            }
        }
        geode::OpenGeodeModelException::test(
            skin->nb_polygons() == nb_polygons,
            "Block boundaries - Wrong number of polygons" );
        geode::OpenGeodeModelException::test(
            skin->nb_vertices() == unique_vertices.size()
                && mappings.unique_vertices_mapping.size()
                       == unique_vertices.size(),
            "Block boundaries - Wrong number of vertices" );
        geode::OpenGeodeModelException::test(
            mappings.line_edges_mapping.size() == 0
                && mappings.corner_vertices_mapping.size() == 0
                && mappings.solid_polyhedra_mapping.size() == 0,
            "Block boundaries - Unexpected mappings" );
        for( const auto p : geode::Range{ skin->nb_polygons() } )
        {
            for( const auto e : geode::LRange{ 3 } )
            {
                const auto adjacent = skin->polygon_adjacent_edge( { p, e } );
                geode::OpenGeodeModelException::test( adjacent.has_value(),
                    "Block boundaries - Skin is not closed" );
                const auto edge = skin->polygon_edge_vertices( { p, e } );
                const auto adjacent_edge =
                    skin->polygon_edge_vertices( adjacent.value() );
                geode::OpenGeodeModelException::test(
                    edge[0] == adjacent_edge[1] && edge[1] == adjacent_edge[0],
                    "Block boundaries - Inconsistent orientations" );
            }
        }
    }
}

void run_test_block_boundaries_not_triangles()
{
    geode::BRep brep;
    geode::BRepBuilder builder{ brep };
    const auto& block = brep.block( builder.add_block() );
    const auto& surface =
        brep.surface( builder.add_surface( geode::MeshFactory::default_impl(
            geode::PolygonalSurface3D::type_name_static() ) ) );
    builder.add_surface_block_boundary_relationship( surface, block );
    auto mesh_builder =
        builder.surface_mesh_builder< geode::PolygonalSurface3D >( surface );
    mesh_builder->create_point( geode::Point3D{ { 0, 0, 0 } } );
    mesh_builder->create_point( geode::Point3D{ { 1, 0, 0 } } );
    mesh_builder->create_point( geode::Point3D{ { 1, 1, 0 } } );
    mesh_builder->create_point( geode::Point3D{ { 0, 1, 0 } } );
    mesh_builder->create_polygon( { 0, 1, 2, 3 } );
    builder.create_unique_vertices( 4 );
    for( const auto v : geode::Range{ 4 } )
    {
        builder.set_unique_vertex( { surface.component_id(), v }, v );
    }
    bool thrown{ false };
    try
    {
        geode_unused(
            geode::convert_block_boundaries_into_surface( brep, block ) );
    }
    catch( const geode::OpenGeodeException& exception )
    {
        thrown = true;
        geode::OpenGeodeModelException::test(
            exception.type() == geode::OpenGeodeException::TYPE::data,
            "[Test] Block boundaries - Non triangle polygon should be a data "
            "error" );
    }
    geode::OpenGeodeModelException::test(
        thrown, "[Test] Block boundaries - Non triangle polygon should throw" );
}

void create_crs_section( geode::Section& section )
{
    // Two triangle Surfaces sharing a Line
    geode::SimplicialSectionCreator creator{ section,
        { geode::Point2D{ { 0, 0 } }, geode::Point2D{ { 1, 0 } },
            geode::Point2D{ { 1, 1 } }, geode::Point2D{ { 0, 1 } } } };
    const auto corners = creator.create_corners(
        std::vector< geode::CornerDefinition >{ { 0 }, { 1 }, { 2 }, { 3 } } );
    const auto lines = creator.create_lines(
        corners, std::vector< geode::LineDefinition >{ { { 0, 1 } },
                     { { 1, 2 } }, { { 2, 3 } }, { { 3, 0 } }, { { 0, 2 } } } );
    creator.create_surfaces(
        lines, std::vector< geode::SurfaceDefinition >{
                   { { 0, 1, 2 }, { 0, 1, 2 }, { 0, 1, 4 }, {}, {} },
                   { { 0, 2, 3 }, { 0, 1, 2 }, { 2, 3, 4 }, {}, {} } } );
}

void run_test_section_crss()
{
    geode::Section section;
    create_crs_section( section );
    geode::SectionBuilder builder{ section };
    model_crs_checks::add_model_crss( section, builder );
    model_crs_checks::check_mesh_crss(
        *std::get< 0 >( geode::convert_section_into_curve( section ) ),
        "Section into curve" );
    model_crs_checks::check_mesh_crss(
        *std::get< 0 >( geode::convert_section_into_surface( section ) ),
        "Section into surface" );
}

void run_test_section_crss_empty_components()
{
    geode::Section section;
    create_crs_section( section );
    geode::SectionBuilder builder{ section };
    model_crs_checks::add_model_crss( section, builder );
    // Empty components without the CRSs: they do not vote
    geode_unused( builder.add_line() );
    geode_unused( builder.add_surface() );
    model_crs_checks::check_mesh_crss(
        *std::get< 0 >( geode::convert_section_into_curve( section ) ),
        "Section with an empty Line into curve" );
    model_crs_checks::check_mesh_crss(
        *std::get< 0 >( geode::convert_section_into_surface( section ) ),
        "Section with an empty Surface into surface" );
}

void run_test_section_crss_other_active()
{
    geode::Section section;
    create_crs_section( section );
    geode::SectionBuilder builder{ section };
    model_crs_checks::add_model_crss( section, builder );
    model_crs_checks::set_model_main_active_crs( section, builder, "shifted" );
    model_crs_checks::check_mesh_crss_shifted_active(
        *std::get< 0 >( geode::convert_section_into_curve( section ) ),
        "Section with active shifted CRS into curve" );
    model_crs_checks::check_mesh_crss_shifted_active(
        *std::get< 0 >( geode::convert_section_into_surface( section ) ),
        "Section with active shifted CRS into surface" );
}

void run_test_brep_crss()
{
    // Two tetrahedron Blocks sharing a triangle Surface
    geode::BRep brep;
    geode::SimplicialBRepCreator creator{ brep,
        { geode::Point3D{ { 0, 0, 0 } }, geode::Point3D{ { 1, 0, 0 } },
            geode::Point3D{ { 0, 1, 0 } }, geode::Point3D{ { 0, 0, 1 } },
            geode::Point3D{ { 0, 0, -1 } } } };
    const auto corners = creator.create_corners(
        std::vector< geode::CornerDefinition >{ { 0 }, { 3 }, { 4 } } );
    const auto lines = creator.create_lines( corners,
        std::vector< geode::LineDefinition >{ { { 3, 0 } }, { { 0, 4 } } } );
    const auto surfaces = creator.create_surfaces(
        lines, std::vector< geode::SurfaceDefinition >{
                   { { 0, 1, 2 }, { 0, 1, 2 }, {}, {}, {} },
                   { { 0, 3, 4 }, { 0, 1, 2 }, {}, {}, {} } } );
    creator.create_blocks( surfaces,
        std::vector< geode::BlockDefinition >{
            { { 0, 1, 2, 3 }, { 0, 1, 2, 3 }, { 0, 1 }, {}, {}, {} },
            { { 0, 1, 2, 4 }, { 0, 2, 1, 3 }, { 0, 1 }, {}, {}, {} } } );
    geode::BRepBuilder builder{ brep };
    model_crs_checks::add_model_crss( brep, builder );
    model_crs_checks::check_mesh_crss(
        *std::get< 0 >( geode::convert_brep_into_curve( brep ) ),
        "BRep into curve" );
    model_crs_checks::check_mesh_crss(
        *std::get< 0 >( geode::convert_brep_into_surface( brep ) ),
        "BRep into surface" );
    model_crs_checks::check_mesh_crss(
        *std::get< 0 >( geode::convert_brep_into_solid( brep ) ),
        "BRep into solid" );
    for( const auto& block : brep.blocks() )
    {
        model_crs_checks::check_mesh_crss(
            *std::get< 0 >(
                geode::convert_block_boundaries_into_surface( brep, block ) ),
            "Block boundaries into surface" );
    }
}

void test()
{
    geode::OpenGeodeModelLibrary::initialize();
    run_test_brep();
    run_test_section();
    run_test_section_dangling_components();
    run_test_brep_dangling_components();
    run_test_unlinked_vertices();
    run_test_block_boundaries();
    run_test_block_boundaries_not_triangles();
    run_test_section_crss();
    run_test_section_crss_empty_components();
    run_test_section_crss_other_active();
    run_test_brep_crss();
}

OPENGEODE_TEST( "convert-to-mesh" )