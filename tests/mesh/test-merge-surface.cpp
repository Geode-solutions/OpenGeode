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

#include <async++.h>

#include <geode/basic/assert.hpp>
#include <geode/basic/logger.hpp>

#include <geode/geometry/nn_search.hpp>
#include <geode/geometry/point.hpp>
#include <geode/geometry/vector.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/surface_mesh_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/surface_mesh.hpp>
#include <geode/mesh/core/triangulated_surface.hpp>
#include <geode/mesh/helpers/detail/surface_merger.hpp>
#include <geode/mesh/io/triangulated_surface_input.hpp>
#include <geode/mesh/io/triangulated_surface_output.hpp>

void test_create()
{
    std::vector< geode::Point2D > points{ geode::Point2D{ { 0, 0 } },
        geode::Point2D{ { 0, 1 } }, geode::Point2D{ { 0, 2 } },
        geode::Point2D{ { 1, 0 } }, geode::Point2D{ { 1, 1 } },
        geode::Point2D{ { 1, 2 } } };

    auto mesh0 = geode::SurfaceMesh2D::create();
    auto builder0 = geode::SurfaceMeshBuilder2D::create( *mesh0 );
    builder0->create_point( points[0] );
    builder0->create_point( points[1] );
    builder0->create_point( points[3] );
    builder0->create_point( points[4] );
    builder0->create_point( points[5] );
    builder0->create_polygon( { 0, 1, 3 } );
    builder0->create_polygon( { 0, 3, 2 } );
    builder0->create_polygon( { 1, 4, 3 } );
    builder0->compute_polygon_adjacencies();

    auto mesh1 = geode::SurfaceMesh2D::create();
    auto builder1 = geode::SurfaceMeshBuilder2D::create( *mesh1 );
    builder1->create_point( points[1] );
    builder1->create_point( points[2] );
    builder1->create_point( points[4] );
    builder1->create_point( points[5] );
    builder1->create_point( points[0] );
    builder1->create_point( points[3] );
    builder1->create_polygon( { 0, 3, 1 } );
    builder1->create_polygon( { 0, 2, 3 } );
    builder1->create_polygon( { 2, 0, 4 } );
    builder1->create_polygon( { 2, 4, 5 } );
    builder1->compute_polygon_adjacencies();

    std::vector< std::reference_wrapper< const geode::SurfaceMesh2D > > meshes{
        *mesh0, *mesh1
    };
    geode::detail::SurfaceMeshMerger2D merger{ meshes };
    const auto merged = merger.merge( geode::GLOBAL_EPSILON );
    geode::OpenGeodeMeshException::test(
        merged->nb_vertices() == 6, "Wrong number of vertices" );
    geode::OpenGeodeMeshException::test(
        merged->nb_polygons() == 4, "Wrong number of polygons" );
    for( const auto p : geode::Range{ merged->nb_polygons() } )
    {
        for( const auto e : geode::LRange{ 3 } )
        {
            const auto adj = merged->polygon_adjacent_edge( { p, e } );
            geode_unused( adj );
        }
    }

    geode::OpenGeodeMeshException::test(
        merged->polygon_adjacent( { 0, 0 } ) == 1,
        "Wrong adjacency for { 0, 0 }" );
    geode::OpenGeodeMeshException::test(
        merged->polygon_adjacent( { 0, 1 } ) == 2,
        "Wrong adjacency for { 0, 1 }" );
    geode::OpenGeodeMeshException::test(
        !merged->polygon_adjacent( { 0, 2 } ), "Wrong adjacency for { 0, 2 }" );

    geode::OpenGeodeMeshException::test(
        !merged->polygon_adjacent( { 1, 0 } ), "Wrong adjacency for { 1, 0 }" );
    geode::OpenGeodeMeshException::test(
        !merged->polygon_adjacent( { 1, 1 } ), "Wrong adjacency for { 1, 1 }" );
    geode::OpenGeodeMeshException::test(
        merged->polygon_adjacent( { 1, 2 } ) == 0,
        "Wrong adjacency for { 1, 2 }" );

    geode::OpenGeodeMeshException::test(
        merged->polygon_adjacent( { 2, 0 } ) == 0,
        "Wrong adjacency for { 2, 0 }" );
    geode::OpenGeodeMeshException::test(
        !merged->polygon_adjacent( { 2, 1 } ), "Wrong adjacency for { 2, 1 }" );
    geode::OpenGeodeMeshException::test(
        !merged->polygon_adjacent( { 2, 2 } ), "Wrong adjacency for { 2, 2 }" );

    geode::OpenGeodeMeshException::test(
        !merged->polygon_adjacent( { 3, 0 } ), "Wrong adjacency for { 3, 0 }" );
    geode::OpenGeodeMeshException::test(
        !merged->polygon_adjacent( { 3, 1 } ), "Wrong adjacency for { 3, 1 }" );
    geode::OpenGeodeMeshException::test(
        !merged->polygon_adjacent( { 3, 2 } ), "Wrong adjacency for { 3, 2 }" );
}

void test_import()
{
    const auto surface_filename =
        absl::StrCat( geode::DATA_PATH, "surface_degen.og_tsf3d" );
    auto surface = geode::load_one(
        geode::load_triangulated_surface< 3 >( surface_filename ),
        surface_filename );
    std::vector< std::reference_wrapper< const geode::SurfaceMesh3D > > meshes{
        *surface
    };
    geode::detail::SurfaceMeshMerger3D merger{ meshes };
    const auto merged = merger.merge( geode::GLOBAL_EPSILON );
    geode::save_triangulated_surface(
        *dynamic_cast< geode::TriangulatedSurface3D* >( merged.get() ),
        "output.og_tsf3d" );

    std::vector< geode::Point3D > points( merged->nb_vertices() );
    for( const auto v : geode::Range{ merged->nb_vertices() } )
    {
        points[v] = merged->point( v );
    }
    geode::NNSearch3D nns( points );
    const auto mappings = nns.colocated_index_mapping( geode::GLOBAL_EPSILON );
    geode::OpenGeodeMeshException::test( mappings.nb_colocated_points() == 0,
        "Should be no more colocated points" );
    for( const auto p : geode::Indices{ points } )
    {
        geode::OpenGeodeMeshException::test(
            mappings.colocated_mapping[p] < mappings.unique_points.size(),
            "Wrong value of colocated_mapping (bigger than unique "
            "points size)" );
        const auto& colocated_point =
            mappings.unique_points[mappings.colocated_mapping[p]];
        geode::OpenGeodeMeshException::test(
            points[p].inexact_equal( colocated_point ),
            "Colocated point is not close enough to original point" );
    }
    async::parallel_for(
        async::irange( geode::index_t{ 0 }, mappings.unique_points.size() ),
        [&mappings]( geode::index_t up0 ) {
            for( const auto up1 : geode::Indices{ mappings.unique_points } )
            {
                if( up1 <= up0 )
                {
                    continue;
                }
                geode::OpenGeodeMeshException::test(
                    !mappings.unique_points[up0].inexact_equal(
                        mappings.unique_points[up1] ),
                    "Colocated points are too close" );
            }
        } );
}

/*
 * A triangle with a 2D CRS "shifted", an active 3D CRS "elevation" and a CRS
 * "only2d" which is 2D or 3D depending on the mesh.
 */
std::unique_ptr< geode::SurfaceMesh2D > create_triangle_with_crss(
    absl::Span< const geode::Point2D > points, double offset, bool only2d )
{
    auto mesh = geode::SurfaceMesh2D::create();
    auto builder = geode::SurfaceMeshBuilder2D::create( *mesh );
    for( const auto& point : points )
    {
        builder->create_point( point );
    }
    builder->create_polygon( { 0, 1, 2 } );
    auto& attributes = mesh->vertex_attribute_manager();
    auto builder2d =
        builder->main_coordinate_reference_system_manager_builder();
    builder2d.register_coordinate_reference_system( "shifted",
        std::make_shared< geode::AttributeCoordinateReferenceSystem2D >(
            attributes, "shifted" ) );
    auto builder3d = builder->coordinate_reference_system_manager_builder3D();
    builder3d.register_coordinate_reference_system( "elevation",
        std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
            attributes, "elevation" ) );
    builder3d.set_active_coordinate_reference_system( "elevation" );
    if( only2d )
    {
        builder2d.register_coordinate_reference_system( "only2d",
            std::make_shared< geode::AttributeCoordinateReferenceSystem2D >(
                attributes, "only2d" ) );
    }
    else
    {
        builder3d.register_coordinate_reference_system( "only2d",
            std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
                attributes, "only2d" ) );
    }
    for( const auto vertex : geode::Range{ mesh->nb_vertices() } )
    {
        const auto& point = mesh->point( vertex );
        builder2d.coordinate_reference_system( "shifted" )
            .set_point( vertex, point + geode::Vector2D{ { offset, offset } } );
        builder3d.coordinate_reference_system( "elevation" )
            .set_point( vertex, geode::Point3D{ { point.value( 0 ),
                                    point.value( 1 ), offset + vertex } } );
    }
    return mesh;
}

template < geode::index_t dimension >
void check_merged_crs_flags( const geode::AttributeManager& attributes,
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
            "[Test] Wrong interpolable flag of merged ", dimension, "D CRS ",
            name );
    }
}

void test_merge_keeps_common_crss()
{
    const std::array mesh0_points{ geode::Point2D{ { 0, 0 } },
        geode::Point2D{ { 1, 0 } }, geode::Point2D{ { 0, 1 } } };
    const std::array mesh1_points{ geode::Point2D{ { 1, 0 } },
        geode::Point2D{ { 1, 1 } }, geode::Point2D{ { 0, 1 } } };
    const auto mesh0 = create_triangle_with_crss( mesh0_points, 10, true );
    const auto mesh1 = create_triangle_with_crss( mesh1_points, 20, false );
    std::vector< std::reference_wrapper< const geode::SurfaceMesh2D > > meshes{
        *mesh0, *mesh1
    };
    geode::detail::SurfaceMeshMerger2D merger{ meshes };
    const auto merged = merger.merge( geode::GLOBAL_EPSILON );
    geode::OpenGeodeMeshException::test(
        merged->nb_vertices() == 4, "[Test] Wrong number of merged vertices" );
    const auto& main = merged->main_coordinate_reference_system_manager();
    const auto& manager3d = merged->coordinate_reference_system_manager3D();
    geode::OpenGeodeMeshException::test(
        main.nb_coordinate_reference_systems() == 2
            && main.active_coordinate_reference_system_name() == "points"
            && main.coordinate_reference_system_exists( "shifted" ),
        "[Test] Merge should keep the 2D CRSs common to every mesh" );
    geode::OpenGeodeMeshException::test(
        manager3d.nb_coordinate_reference_systems() == 1
            && manager3d.active_coordinate_reference_system_name()
                   == "elevation",
        "[Test] Merge should keep the 3D CRSs common to every mesh" );
    for( const auto vertex : geode::Range{ merged->nb_vertices() } )
    {
        const auto& origin = merger.vertex_origins( vertex ).front();
        const auto& source = meshes[origin.mesh].get();
        geode::OpenGeodeMeshException::test(
            merged->point( vertex ) == source.point( origin.vertex )
                && main.find_coordinate_reference_system( "shifted" )
                           .point( vertex )
                       == source.main_coordinate_reference_system_manager()
                           .find_coordinate_reference_system( "shifted" )
                           .point( origin.vertex )
                && manager3d.active_coordinate_reference_system().point(
                       vertex )
                       == source.coordinate_reference_system_manager3D()
                           .active_coordinate_reference_system()
                           .point( origin.vertex ),
            "[Test] Merged vertex ", vertex,
            " should take the CRS values of its first source vertex" );
    }
    const geode::Point2D shared_point{ { 1, 0 } };
    for( const auto vertex : geode::Range{ merged->nb_vertices() } )
    {
        if( merged->point( vertex ) == shared_point )
        {
            geode::OpenGeodeMeshException::test(
                main.find_coordinate_reference_system( "shifted" )
                        .point( vertex )
                    == geode::Point2D{ { 11, 10 } },
                "[Test] Shared vertex should take the values of the first "
                "mesh" );
        }
    }
    check_merged_crs_flags( merged->vertex_attribute_manager(), main, true );
    check_merged_crs_flags(
        merged->vertex_attribute_manager(), manager3d, false );
}

void test_merge_other_active_crs()
{
    const std::array mesh0_points{ geode::Point2D{ { 0, 0 } },
        geode::Point2D{ { 1, 0 } }, geode::Point2D{ { 0, 1 } } };
    const std::array mesh1_points{ geode::Point2D{ { 1, 0 } },
        geode::Point2D{ { 1, 1 } }, geode::Point2D{ { 0, 1 } } };
    auto mesh0 = create_triangle_with_crss( mesh0_points, 10, true );
    auto mesh1 = create_triangle_with_crss( mesh1_points, 20, false );
    geode::SurfaceMeshBuilder2D::create( *mesh0 )
        ->main_coordinate_reference_system_manager_builder()
        .set_active_coordinate_reference_system( "shifted" );
    geode::SurfaceMeshBuilder2D::create( *mesh1 )
        ->main_coordinate_reference_system_manager_builder()
        .set_active_coordinate_reference_system( "shifted" );
    std::vector< std::reference_wrapper< const geode::SurfaceMesh2D > > meshes{
        *mesh0, *mesh1
    };
    geode::detail::SurfaceMeshMerger2D merger{ meshes };
    const auto merged = merger.merge( geode::GLOBAL_EPSILON );
    const auto& main = merged->main_coordinate_reference_system_manager();
    geode::OpenGeodeMeshException::test(
        main.nb_coordinate_reference_systems() == 2
            && main.active_coordinate_reference_system_name() == "shifted"
            && main.coordinate_reference_system_exists( "points" ),
        "[Test] Merge should keep both CRSs and the common source active "
        "CRS" );
    for( const auto vertex : geode::Range{ merged->nb_vertices() } )
    {
        const auto& origin = merger.vertex_origins( vertex ).front();
        const auto& source = meshes[origin.mesh].get();
        geode::OpenGeodeMeshException::test(
            merged->point( vertex ) == source.point( origin.vertex )
                && main.find_coordinate_reference_system( "points" )
                           .point( vertex )
                       == source.main_coordinate_reference_system_manager()
                           .find_coordinate_reference_system( "points" )
                           .point( origin.vertex ),
            "[Test] Merged vertex ", vertex,
            " should take the CRS values of its first source vertex" );
    }
    check_merged_crs_flags( merged->vertex_attribute_manager(), main, true );

    // Sources disagreeing on the active CRS: the merged points stay active
    geode::SurfaceMeshBuilder2D::create( *mesh1 )
        ->main_coordinate_reference_system_manager_builder()
        .set_active_coordinate_reference_system( "points" );
    geode::detail::SurfaceMeshMerger2D other_merger{ meshes };
    const auto other_merged = other_merger.merge( geode::GLOBAL_EPSILON );
    const auto& other_main =
        other_merged->main_coordinate_reference_system_manager();
    geode::OpenGeodeMeshException::test(
        other_main.nb_coordinate_reference_systems() == 2
            && other_main.active_coordinate_reference_system_name() == "points"
            && other_main.coordinate_reference_system_exists( "shifted" ),
        "[Test] Merge of sources with different active CRSs should keep the "
        "merged points active" );
    check_merged_crs_flags(
        other_merged->vertex_attribute_manager(), other_main, true );
}

void test()
{
    geode::OpenGeodeMeshLibrary::initialize();
    geode::Logger::set_level( geode::Logger::LEVEL::debug );
    test_create();
    test_import();
    test_merge_keeps_common_crss();
    test_merge_other_active_crs();
}

OPENGEODE_TEST( "merge-surface" )