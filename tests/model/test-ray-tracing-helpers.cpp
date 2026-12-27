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

#include <array>
#include <string_view>

#include <absl/algorithm/container.h>
#include <absl/strings/match.h>

#include <geode/basic/assert.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/logger_client.hpp>
#include <geode/basic/logger_manager.hpp>

#include <geode/geometry/aabb.hpp>
#include <geode/geometry/basic_objects/infinite_line.hpp>
#include <geode/geometry/bounding_box.hpp>

#include <geode/mesh/builder/solid_mesh_builder.hpp>
#include <geode/mesh/builder/surface_mesh_builder.hpp>
#include <geode/mesh/core/solid_mesh.hpp>
#include <geode/mesh/core/surface_mesh.hpp>
#include <geode/mesh/helpers/aabb_surface_helpers.hpp>

#include <geode/model/helpers/aabb_model_helpers.hpp>
#include <geode/model/helpers/ray_tracing.hpp>
#include <geode/model/mixin/core/block.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/builder/brep_builder.hpp>
#include <geode/model/representation/core/brep.hpp>
#include <geode/model/representation/core/section.hpp>
#include <geode/model/representation/io/brep_input.hpp>
#include <geode/model/representation/io/section_input.hpp>

#include <geode/tests/common.hpp>

namespace
{
    class EmptyMeshesClient : public geode::LoggerClient
    {
    public:
        void trace( const std::string& message ) override
        {
            count( message, nb_others_ );
        }

        void debug( const std::string& message ) override
        {
            count( message, nb_debugs_ );
        }

        void info( const std::string& message ) override
        {
            count( message, nb_others_ );
        }

        void warning( const std::string& message ) override
        {
            count( message, nb_warnings_ );
        }

        void error( const std::string& message ) override
        {
            count( message, nb_others_ );
        }

        void critical( const std::string& message ) override
        {
            count( message, nb_others_ );
        }

        void check( geode::index_t nb_debugs, std::string_view context ) const
        {
            geode::OpenGeodeModelException::test( nb_warnings_ == 0, context,
                ": empty meshes should not be logged as a warning" );
            geode::OpenGeodeModelException::test( nb_debugs_ == nb_debugs,
                context, ": empty meshes logged ", nb_debugs_,
                " times at debug level instead of ", nb_debugs );
            geode::OpenGeodeModelException::test( nb_others_ == 0, context,
                ": empty meshes should only be logged at debug level" );
        }

    private:
        static void count(
            const std::string& message, geode::index_t& nb_messages )
        {
            if( absl::StrContains( message, "components have empty meshes" ) )
            {
                nb_messages++;
            }
        }

    private:
        geode::index_t nb_debugs_{ 0 };
        geode::index_t nb_warnings_{ 0 };
        geode::index_t nb_others_{ 0 };
    };
} // namespace

void test_empty_components_log_level()
{
    const auto brep_filename =
        absl::StrCat( geode::DATA_PATH, "box_brep.og_brep" );
    auto brep =
        geode::load_one( geode::load_brep( brep_filename ), brep_filename );
    geode::BRepBuilder builder{ brep };
    // The Block of the file has no mesh, give it one
    const auto& block = *brep.blocks().begin();
    const auto mesh_builder = builder.block_mesh_builder( block );
    mesh_builder->create_point( geode::Point3D{ { 0., 0., 0. } } );
    mesh_builder->create_point( geode::Point3D{ { 1., 0., 0. } } );
    mesh_builder->create_point( geode::Point3D{ { 0., 1., 0. } } );
    mesh_builder->create_point( geode::Point3D{ { 0., 0., 1. } } );
    mesh_builder->create_polyhedron( { 0, 1, 2, 3 },
        { { 1, 3, 2 }, { 0, 2, 3 }, { 3, 1, 0 }, { 0, 1, 2 } } );
    const auto empty_block_id = builder.add_block();

    const auto& client = dynamic_cast< const EmptyMeshesClient& >(
        geode::LoggerManager::register_client(
            std::make_unique< EmptyMeshesClient >() ) );
    const auto check_trees = [&brep, &block, &empty_block_id, &client](
                                 geode::index_t nb_debugs_by_call ) {
        const auto [tree, mapping] = geode::create_blocks_aabb_tree( brep );
        client.check( nb_debugs_by_call, "create_blocks_aabb_tree" );
        geode::OpenGeodeModelException::test(
            mapping.size() == 1 && mapping[0] == block.id(),
            "Block without mesh should not be in the AABB tree" );

        const auto trees = geode::create_block_meshes_aabb_trees( brep );
        client.check( 2 * nb_debugs_by_call, "create_block_meshes_aabb_trees" );
        geode::OpenGeodeModelException::test(
            trees.mesh_tree_ids_.size() == 1
                && trees.mesh_tree_ids_.contains( block.id() )
                && !trees.mesh_tree_ids_.contains( empty_block_id ),
            "Block without mesh should not be in the AABB trees" );
    };

    {
        // Default level of the Logger, the tests are run at trace level
        const geode::detail::ScopedLoggerLevel scoped_level{
            geode::Logger::LEVEL::info
        };
        check_trees( 0 );
    }
    {
        const geode::detail::ScopedLoggerLevel scoped_level{
            geode::Logger::LEVEL::debug
        };
        check_trees( 1 );
    }
}

void test_surface_without_polygon()
{
    const auto brep_filename =
        absl::StrCat( geode::DATA_PATH, "box_brep.og_brep" );
    auto brep =
        geode::load_one( geode::load_brep( brep_filename ), brep_filename );
    const auto nb_surfaces = brep.nb_surfaces();
    geode::BRepBuilder builder{ brep };
    // A boundary surface with vertices but without any polygon
    const auto surface_id = builder.add_surface();
    const auto& surface = brep.surface( surface_id );
    builder.surface_mesh_builder( surface )->create_point(
        geode::Point3D{ { 100., 100., 100. } } );
    const auto& block = *brep.blocks().begin();
    builder.add_surface_block_boundary_relationship( surface, block );

    const auto trees = geode::create_surface_meshes_aabb_trees( brep );
    geode::OpenGeodeModelException::test(
        trees.mesh_trees_.size() == nb_surfaces,
        "Surface without polygon should not be in the AABB trees" );
    geode::OpenGeodeModelException::test(
        !trees.mesh_tree_ids_.contains( surface_id ),
        "Surface without polygon should not be in the AABB trees" );

    geode::BRepRayTracing brep_ray_tracing{ brep };
    const geode::Point3D center{ { 20., 20., 20. } };
    geode::OpenGeodeModelException::test(
        brep_ray_tracing.is_point_inside_block( center, block ), "Point [",
        center.string(),
        "] should be inside the block with a surface without polygon." );
    const auto intersections =
        brep_ray_tracing.find_intersections_with_boundaries(
            geode::InfiniteLine3D{ geode::Vector3D{ { 1., 0., 0. } }, center },
            block );
    geode::OpenGeodeModelException::test(
        intersections.at( surface_id ).empty(),
        "Surface without polygon should not have intersections" );

    const auto empty_tree = geode::create_aabb_tree( surface.mesh() );
    geode::OpenGeodeModelException::test(
        !geode::is_point_inside_closed_surface(
            center, surface.mesh(), empty_tree ),
        "Point should be outside a surface without polygon" );
}

/*!
 * Points in, on and around the 40x40x40 box: the rays of most of them miss
 * several boundary Surfaces
 */
void test_points_around_block()
{
    const auto brep_filename =
        absl::StrCat( geode::DATA_PATH, "box_brep.og_brep" );
    const auto brep =
        geode::load_one( geode::load_brep( brep_filename ), brep_filename );
    const auto& block = *brep.blocks().begin();
    geode::BRepRayTracing brep_ray_tracing{ brep };
    const std::array< double, 7 > coordinates{ -15., 0., 7., 20., 33., 40.,
        55. };
    const auto position = []( double value ) {
        if( value == 0. || value == 40. )
        {
            return geode::RayTracingResult::POSITION::on_border;
        }
        return value > 0. && value < 40.
                   ? geode::RayTracingResult::POSITION::inside
                   : geode::RayTracingResult::POSITION::outside;
    };
    for( const auto x : coordinates )
    {
        for( const auto y : coordinates )
        {
            for( const auto z : coordinates )
            {
                const std::array< geode::RayTracingResult::POSITION, 3 >
                    positions{ position( x ), position( y ), position( z ) };
                auto expected = geode::RayTracingResult::POSITION::inside;
                if( absl::c_linear_search( positions,
                        geode::RayTracingResult::POSITION::outside ) )
                {
                    expected = geode::RayTracingResult::POSITION::outside;
                }
                else if( absl::c_linear_search( positions,
                             geode::RayTracingResult::POSITION::on_border ) )
                {
                    expected = geode::RayTracingResult::POSITION::on_border;
                }
                const geode::Point3D point{ { x, y, z } };
                geode::OpenGeodeModelException::test(
                    brep_ray_tracing.is_point_inside_block( point, block )
                            .position
                        == expected,
                    "Wrong position of point [", point.string(),
                    "] relatively to the block" );
            }
        }
    }
}

void test()
{
    geode::OpenGeodeModelLibrary::initialize();
    test_points_around_block();
    test_surface_without_polygon();
    test_empty_components_log_level();

    // load a 40x40x40 aligned cubic box brep
    const auto brep_filename =
        absl::StrCat( geode::DATA_PATH, "box_brep.og_brep" );
    auto brep =
        geode::load_one( geode::load_brep( brep_filename ), brep_filename );
    geode::Point3D center{ { 20., 20., 20. } };

    //  get the block
    geode::BRepRayTracing brep_ray_tracing{ brep };
    const auto block_id = brep_ray_tracing.block_containing_point( center );
    geode::OpenGeodeModelException::test(
        block_id.has_value(), "Failed to recover block_containing_point." );

    // test point inside/outside the block
    geode::Point3D inside{ { 0.00001, 0.00001, 0.00001 } };
    geode::Point3D outside{ { -0.00001, 0.00001, 0.00001 } };
    geode::OpenGeodeModelException::test(
        brep_ray_tracing.is_point_inside_block(
            inside, brep.block( block_id.value() ) ),
        "Point [", inside.string(), "] should be inside the block." );

    geode::OpenGeodeModelException::test(
        !brep_ray_tracing.is_point_inside_block(
            outside, brep.block( block_id.value() ) ),
        "Point [", outside.string(), "] should be outside the block." );

    // load a section with various surfaces to test 2D
    const auto section_filename =
        absl::StrCat( geode::DATA_PATH, "fractures.og_sctn" );
    auto section = geode::load_one(
        geode::load_section( section_filename ), section_filename );
    geode::Point2D section_center{ { 230., 240. } };

    geode::SectionRayTracing section_ray_tracing{ section };
    const auto surface_id =
        section_ray_tracing.surface_containing_point( section_center );
    geode::OpenGeodeModelException::test(
        surface_id.has_value(), "Failed to recover surface_containing_point." );
    geode::OpenGeodeModelException::test(
        surface_id.value()
            == geode::uuid{ "00000000-9fa8-42a9-8000-00001948ab25" },
        "surface_containing_point recovered surface ", surface_id->string(),
        " instead of 00000000-9fa8-42a9-8000-00001948ab25" );

    geode::Point2D inside_1{ { 230., 220. } };
    geode::Point2D inside_2{ { 250., 230. } };
    const auto& surface_2 = section.surface(
        geode::uuid{ "00000000-af68-436b-8000-00002d626514" } );
    geode::OpenGeodeModelException::test(
        section_ray_tracing.is_point_inside_surface(
            inside_1, section.surface( surface_id.value() ) )
            && !section_ray_tracing.is_point_inside_surface(
                inside_1, surface_2 ),
        "Point [", inside_1.string(), "] should be inside surface ",
        surface_id->string(), " but not inside surface ",
        surface_2.id().string() );

    geode::OpenGeodeModelException::test(
        !section_ray_tracing.is_point_inside_surface(
            inside_2, section.surface( surface_id.value() ) )
            && section_ray_tracing.is_point_inside_surface(
                inside_2, surface_2 ),
        "Point [", inside_2.string(), "] should be inside surface ",
        surface_2.id().string(), " but not inside surface ",
        surface_id->string() );
}

OPENGEODE_TEST( "ray-tracing-helpers" )