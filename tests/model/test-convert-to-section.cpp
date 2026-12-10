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
#include <cmath>
#include <memory>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include <absl/container/flat_hash_set.h>

#include <geode/basic/assert.hpp>
#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/range.hpp>
#include <geode/basic/uuid.hpp>
#include <geode/basic/variable_attribute.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/polygonal_surface_builder.hpp>
#include <geode/mesh/builder/triangulated_surface_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/core/polygonal_surface.hpp>
#include <geode/mesh/core/triangulated_surface.hpp>

#include <geode/model/helpers/component_mesh_point3d.hpp>
#include <geode/model/helpers/convert_to_section.hpp>
#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/core/section.hpp>

#include <geode/tests/common.hpp>

namespace
{
    constexpr std::string_view OTHER_CRS_NAME{ "other_3D" };

    template < typename Function >
    bool throws( Function&& function )
    {
        try
        {
            std::forward< Function >( function )();
        }
        catch( const geode::OpenGeodeException& )
        {
            return true;
        }
        return false;
    }

    // 3D position of a vertex of the grids, in the active 3D CRS
    geode::Point3D position3d( const geode::Point2D& point )
    {
        return geode::Point3D{ { point.value( 0 ), 5., point.value( 1 ) } };
    }

    // 3D position of a vertex in the inactive 3D CRS
    geode::Point3D other3d( geode::index_t vertex )
    {
        return geode::Point3D{ { 0., 0., static_cast< double >( vertex ) } };
    }

    double value( geode::index_t vertex )
    {
        return 10. * vertex;
    }

    void register_crs( const geode::SurfaceMesh2D& surface,
        geode::SurfaceMeshBuilder2D& builder,
        std::string_view name )
    {
        auto crs_builder =
            builder.coordinate_reference_system_manager_builder3D();
        crs_builder.register_coordinate_reference_system( name,
            std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
                surface.vertex_attribute_manager(), name ) );
    }

    void add_vertex_data( const geode::SurfaceMesh2D& surface,
        geode::SurfaceMeshBuilder2D& builder )
    {
        register_crs( surface, builder, geode::COMPONENT_MESH_3D_CRS_NAME );
        register_crs( surface, builder, OTHER_CRS_NAME );
        auto crs_builder =
            builder.coordinate_reference_system_manager_builder3D();
        auto& active = crs_builder.coordinate_reference_system(
            geode::COMPONENT_MESH_3D_CRS_NAME );
        auto& other = crs_builder.coordinate_reference_system( OTHER_CRS_NAME );
        crs_builder.set_active_coordinate_reference_system(
            geode::COMPONENT_MESH_3D_CRS_NAME );
        auto& manager = surface.vertex_attribute_manager();
        geode::AttributeValues< double > values;
        values.default_value = -1.;
        const auto value_id =
            manager.create_attribute< geode::VariableAttribute, double >(
                "value", values, {} );
        auto attribute =
            manager.find_attribute< geode::VariableAttribute, double >(
                value_id );
        for( const auto vertex : geode::Range{ surface.nb_vertices() } )
        {
            active.set_point( vertex, position3d( surface.point( vertex ) ) );
            other.set_point( vertex, other3d( vertex ) );
            attribute->set_value( vertex, value( vertex ) );
        }
    }

    // 3x3 vertices grid: vertex = 3 * j + i at (i, j), 8 triangles, with a
    // 3D CRS and a double attribute
    std::unique_ptr< geode::TriangulatedSurface2D > create_triangle_grid()
    {
        auto surface = geode::TriangulatedSurface2D::create();
        auto builder = geode::TriangulatedSurfaceBuilder2D::create( *surface );
        for( const auto j : geode::Range{ 3 } )
        {
            for( const auto i : geode::Range{ 3 } )
            {
                builder->create_point(
                    geode::Point2D{ { static_cast< double >( i ),
                        static_cast< double >( j ) } } );
            }
        }
        for( const auto j : geode::Range{ 2 } )
        {
            for( const auto i : geode::Range{ 2 } )
            {
                const auto vertex = ( 3 * j ) + i;
                builder->create_triangle( { vertex, vertex + 1, vertex + 4 } );
                builder->create_triangle( { vertex, vertex + 4, vertex + 3 } );
            }
        }
        builder->compute_polygon_adjacencies();
        add_vertex_data( *surface, *builder );
        return surface;
    }

    // 4x4 vertices grid: vertex = 4 * j + i at (i, j), 8 quads around a
    // central hole, without CRS or attribute
    std::unique_ptr< geode::PolygonalSurface2D > create_holed_grid()
    {
        auto surface = geode::PolygonalSurface2D::create();
        auto builder = geode::PolygonalSurfaceBuilder2D::create( *surface );
        for( const auto j : geode::Range{ 4 } )
        {
            for( const auto i : geode::Range{ 4 } )
            {
                builder->create_point(
                    geode::Point2D{ { static_cast< double >( i ),
                        static_cast< double >( j ) } } );
            }
        }
        for( const auto j : geode::Range{ 3 } )
        {
            for( const auto i : geode::Range{ 3 } )
            {
                if( i == 1 && j == 1 )
                {
                    continue;
                }
                const auto vertex = ( 4 * j ) + i;
                builder->create_polygon(
                    { vertex, vertex + 1, vertex + 5, vertex + 4 } );
            }
        }
        return surface;
    }

    void check_near( const geode::Point3D& point,
        const geode::Point3D& answer,
        std::string_view what )
    {
        geode::OpenGeodeModelException::test( point.inexact_equal( answer ),
            "Wrong ", what, ": ", point.string(), " instead of ",
            answer.string() );
    }

    template < typename Mesh >
    void check_mesh_crs( const Mesh& mesh )
    {
        const auto& crs_manager = mesh.coordinate_reference_system_manager3D();
        geode::OpenGeodeModelException::test(
            crs_manager.nb_coordinate_reference_systems() == 2,
            "Component mesh should have the two 3D CRSs of the surface" );
        geode::OpenGeodeModelException::test(
            crs_manager.coordinate_reference_system_exists( OTHER_CRS_NAME ),
            "Component mesh should have the other 3D CRS" );
        geode::OpenGeodeModelException::test(
            crs_manager.active_coordinate_reference_system_name()
                == geode::COMPONENT_MESH_3D_CRS_NAME,
            "The position_3D CRS should be active" );
        const auto& manager = mesh.vertex_attribute_manager();
        for( const auto& name :
            { std::string{ "points" }, std::string{ "value" },
                std::string{ geode::COMPONENT_MESH_3D_CRS_NAME },
                std::string{ OTHER_CRS_NAME } } )
        {
            const auto ids = manager.attribute_ids_matching_name( name );
            geode::OpenGeodeModelException::test(
                ids.has_value() && ids->size() == 1, "Attribute ", name,
                " should exist once on a component mesh" );
        }
    }

    template < typename Component >
    void check_component_vertices( const geode::Section& section,
        const geode::SurfaceMesh2D& surface,
        const Component& component )
    {
        const auto& mesh = component.mesh();
        check_mesh_crs( mesh );
        geode::AttributeManager& manager = mesh.vertex_attribute_manager();
        const auto value_ids = manager.attribute_ids_matching_name( "value" );
        geode::OpenGeodeModelException::test(
            value_ids.has_value() && value_ids->size() == 1,
            "Attribute value should exist once on a component mesh" );
        const auto attribute =
            manager.find_attribute< geode::VariableAttribute, double >(
                value_ids->front() );
        const auto& other =
            mesh.coordinate_reference_system_manager3D()
                .find_coordinate_reference_system( OTHER_CRS_NAME );
        for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
        {
            const auto unique_vertex =
                section.unique_vertex( { component.component_id(), vertex } );
            geode::OpenGeodeModelException::test(
                unique_vertex < surface.nb_vertices(),
                "Every component vertex should have a unique vertex" );
            geode::OpenGeodeModelException::test(
                mesh.point( vertex ).inexact_equal(
                    surface.point( unique_vertex ) ),
                "Wrong 2D point" );
            check_near(
                geode::component_mesh_vertex_point3d( component, vertex ),
                position3d( surface.point( unique_vertex ) ), "3D point" );
            check_near( other.point( vertex ), other3d( unique_vertex ),
                "inactive 3D point" );
            geode::OpenGeodeModelException::test(
                std::fabs( attribute->value( vertex ) - value( unique_vertex ) )
                    < geode::GLOBAL_EPSILON,
                "Wrong attribute value" );
        }
    }

    void check_vertices(
        const geode::Section& section, const geode::SurfaceMesh2D& surface )
    {
        for( const auto& corner : section.corners() )
        {
            check_component_vertices( section, surface, corner );
        }
        for( const auto& line : section.lines() )
        {
            check_component_vertices( section, surface, line );
        }
        for( const auto& model_surface : section.surfaces() )
        {
            check_component_vertices( section, surface, model_surface );
        }
    }

    const geode::Surface2D& single_surface( const geode::Section& section )
    {
        geode::OpenGeodeModelException::test(
            section.nb_surfaces() == 1, "Section should have one Surface" );
        return *section.surfaces().begin();
    }

    void check_lines_on_surface( const geode::Section& section )
    {
        const auto& surface = single_surface( section );
        for( const auto& line : section.lines() )
        {
            geode::OpenGeodeModelException::test(
                section.is_boundary( line, surface ),
                "Every Line should be a boundary of the Surface" );
        }
        geode::OpenGeodeModelException::test(
            section.nb_boundaries( surface.id() ) == section.nb_lines(),
            "The Surface boundaries should be the Lines" );
    }

    void test_single_loop()
    {
        const auto grid = create_triangle_grid();
        const auto section = geode::convert_surface_into_section( *grid, {} );
        geode::OpenGeodeModelException::test(
            section.nb_corners() == 1 && section.nb_lines() == 1,
            "Single loop: 1 Corner and 1 Line expected" );
        geode::OpenGeodeModelException::test(
            section.nb_unique_vertices() == grid->nb_vertices(),
            "One unique vertex per surface vertex expected" );
        const auto& surface = single_surface( section );
        geode::OpenGeodeModelException::test(
            surface.mesh().type_name()
                == geode::TriangulatedSurface2D::type_name_static(),
            "The Surface mesh should be triangulated" );
        geode::OpenGeodeModelException::test(
            surface.mesh().nb_polygons() == grid->nb_polygons(),
            "The Surface mesh should copy the polygons" );
        const auto& corner = *section.corners().begin();
        const auto& line = *section.lines().begin();
        geode::OpenGeodeModelException::test(
            section.unique_vertex( { corner.component_id(), 0 } ) == 0,
            "The Corner should be on the lowest border vertex" );
        geode::OpenGeodeModelException::test(
            section.is_closed( line ), "The single Line should be closed" );
        geode::OpenGeodeModelException::test(
            section.nb_boundaries( line.id() ) == 1
                && section.is_boundary( corner, line ),
            "The closed Line should have its Corner as boundary once" );
        const auto& line_mesh = line.mesh();
        geode::OpenGeodeModelException::test(
            line_mesh.nb_vertices() == 9 && line_mesh.nb_edges() == 8,
            "The closed Line should have 8 edges and 9 vertices" );
        geode::OpenGeodeModelException::test(
            section.unique_vertex( { line.component_id(), 0 } ) == 0
                && section.unique_vertex( { line.component_id(), 8 } ) == 0,
            "The closed Line should start and end on the Corner" );
        check_lines_on_surface( section );
        check_vertices( section, *grid );
    }

    void test_corner_vertices()
    {
        const auto grid = create_triangle_grid();
        const std::array< geode::index_t, 5 > corners{ 8, 2, 0, 6, 2 };
        const auto section =
            geode::convert_surface_into_section( *grid, corners );
        geode::OpenGeodeModelException::test(
            section.nb_corners() == 4 && section.nb_lines() == 4,
            "Square: 4 Corners and 4 Lines expected" );
        absl::flat_hash_set< geode::index_t > corner_vertices;
        for( const auto& corner : section.corners() )
        {
            corner_vertices.insert(
                section.unique_vertex( { corner.component_id(), 0 } ) );
        }
        geode::OpenGeodeModelException::test(
            corner_vertices
                == absl::flat_hash_set< geode::index_t >{ 0, 2, 6, 8 },
            "Corners should be on the given vertices" );
        for( const auto& line : section.lines() )
        {
            geode::OpenGeodeModelException::test(
                line.mesh().nb_vertices() == 3 && !section.is_closed( line ),
                "Each side should be an open Line of 2 edges" );
            const auto first =
                section.unique_vertex( { line.component_id(), 0 } );
            const auto last =
                section.unique_vertex( { line.component_id(), 2 } );
            for( const auto& corner : section.corners() )
            {
                const auto vertex =
                    section.unique_vertex( { corner.component_id(), 0 } );
                geode::OpenGeodeModelException::test(
                    section.is_boundary( corner, line )
                        == ( vertex == first || vertex == last ),
                    "Wrong Corner-Line boundary relationship" );
            }
        }
        check_lines_on_surface( section );
        check_vertices( section, *grid );
    }

    void test_hole()
    {
        const auto grid = create_holed_grid();
        const auto section = geode::convert_surface_into_section( *grid, {} );
        geode::OpenGeodeModelException::test(
            section.nb_corners() == 2 && section.nb_lines() == 2,
            "Holed surface: 2 Corners and 2 Lines expected" );
        const auto& surface = single_surface( section );
        geode::OpenGeodeModelException::test(
            surface.mesh().type_name()
                == geode::PolygonalSurface2D::type_name_static(),
            "The Surface mesh should be polygonal" );
        absl::flat_hash_set< geode::index_t > corner_vertices;
        for( const auto& corner : section.corners() )
        {
            corner_vertices.insert(
                section.unique_vertex( { corner.component_id(), 0 } ) );
            geode::OpenGeodeModelException::test(
                corner.mesh()
                        .coordinate_reference_system_manager3D()
                        .nb_coordinate_reference_systems()
                    == 0,
                "No 3D CRS should be created" );
        }
        geode::OpenGeodeModelException::test(
            corner_vertices == absl::flat_hash_set< geode::index_t >{ 0, 5 },
            "Corners should be on the lowest vertex of each loop" );
        for( const auto& line : section.lines() )
        {
            geode::OpenGeodeModelException::test(
                section.is_closed( line ), "Each loop Line should be closed" );
            const auto nb_vertices = line.mesh().nb_vertices();
            geode::OpenGeodeModelException::test(
                nb_vertices == 13 || nb_vertices == 5,
                "Wrong number of vertices on a loop Line" );
            for( const auto vertex : geode::Range{ nb_vertices } )
            {
                const auto unique_vertex =
                    section.unique_vertex( { line.component_id(), vertex } );
                geode::OpenGeodeModelException::test(
                    line.mesh().point( vertex ).inexact_equal(
                        grid->point( unique_vertex ) ),
                    "Wrong Line point" );
            }
        }
        check_lines_on_surface( section );
    }

    void test_pinch()
    {
        // Two triangles sharing vertex 0 only
        auto surface = geode::TriangulatedSurface2D::create();
        auto builder = geode::TriangulatedSurfaceBuilder2D::create( *surface );
        builder->create_point( geode::Point2D{ { 0., 0. } } );
        builder->create_point( geode::Point2D{ { 1., 0. } } );
        builder->create_point( geode::Point2D{ { 1., 1. } } );
        builder->create_point( geode::Point2D{ { -1., 0. } } );
        builder->create_point( geode::Point2D{ { -1., -1. } } );
        builder->create_triangle( { 0, 1, 2 } );
        builder->create_triangle( { 0, 3, 4 } );
        add_vertex_data( *surface, *builder );
        const auto section =
            geode::convert_surface_into_section( *surface, {} );
        geode::OpenGeodeModelException::test(
            section.nb_corners() == 1 && section.nb_lines() == 2,
            "Pinched surface: 1 Corner and 2 Lines expected" );
        const auto& corner = *section.corners().begin();
        geode::OpenGeodeModelException::test(
            section.unique_vertex( { corner.component_id(), 0 } ) == 0,
            "The Corner should be on the pinch vertex" );
        for( const auto& line : section.lines() )
        {
            geode::OpenGeodeModelException::test(
                section.is_closed( line ) && section.is_boundary( corner, line )
                    && line.mesh().nb_edges() == 3,
                "Each triangle border should be a closed Line on the pinch "
                "Corner" );
        }
        check_lines_on_surface( section );
        check_vertices( section, *surface );
    }

    void test_errors()
    {
        const auto empty = geode::TriangulatedSurface2D::create();
        geode::OpenGeodeModelException::test( throws( [&empty] {
            std::ignore = geode::convert_surface_into_section( *empty, {} );
        } ),
            "An empty surface should be rejected" );

        const auto grid = create_triangle_grid();
        const std::array< geode::index_t, 1 > out_of_range{ 9 };
        geode::OpenGeodeModelException::test( throws( [&grid, &out_of_range] {
            std::ignore =
                geode::convert_surface_into_section( *grid, out_of_range );
        } ),
            "An out-of-range Corner vertex should be rejected" );
        const std::array< geode::index_t, 1 > interior{ 4 };
        geode::OpenGeodeModelException::test( throws( [&grid, &interior] {
            std::ignore =
                geode::convert_surface_into_section( *grid, interior );
        } ),
            "An interior Corner vertex should be rejected" );

        auto disconnected = geode::TriangulatedSurface2D::create();
        {
            auto builder =
                geode::TriangulatedSurfaceBuilder2D::create( *disconnected );
            builder->create_point( geode::Point2D{ { 0., 0. } } );
            builder->create_point( geode::Point2D{ { 1., 0. } } );
            builder->create_point( geode::Point2D{ { 0., 1. } } );
            builder->create_point( geode::Point2D{ { 5., 0. } } );
            builder->create_point( geode::Point2D{ { 6., 0. } } );
            builder->create_point( geode::Point2D{ { 5., 1. } } );
            builder->create_triangle( { 0, 1, 2 } );
            builder->create_triangle( { 3, 4, 5 } );
        }
        geode::OpenGeodeModelException::test( throws( [&disconnected] {
            std::ignore =
                geode::convert_surface_into_section( *disconnected, {} );
        } ),
            "A disconnected surface should be rejected" );

        auto isolated = geode::TriangulatedSurface2D::create();
        {
            auto builder =
                geode::TriangulatedSurfaceBuilder2D::create( *isolated );
            builder->create_point( geode::Point2D{ { 0., 0. } } );
            builder->create_point( geode::Point2D{ { 1., 0. } } );
            builder->create_point( geode::Point2D{ { 0., 1. } } );
            builder->create_point( geode::Point2D{ { 5., 5. } } );
            builder->create_triangle( { 0, 1, 2 } );
        }
        geode::OpenGeodeModelException::test( throws( [&isolated] {
            std::ignore = geode::convert_surface_into_section( *isolated, {} );
        } ),
            "A surface with an isolated vertex should be rejected" );

        auto non_manifold = geode::TriangulatedSurface2D::create();
        {
            auto builder =
                geode::TriangulatedSurfaceBuilder2D::create( *non_manifold );
            builder->create_point( geode::Point2D{ { 0., 0. } } );
            builder->create_point( geode::Point2D{ { 1., 0. } } );
            builder->create_point( geode::Point2D{ { 0., 1. } } );
            builder->create_point( geode::Point2D{ { 0., -1. } } );
            builder->create_point( geode::Point2D{ { 1., 1. } } );
            builder->create_triangle( { 0, 1, 2 } );
            builder->create_triangle( { 1, 0, 3 } );
            builder->create_triangle( { 0, 1, 4 } );
        }
        geode::OpenGeodeModelException::test( throws( [&non_manifold] {
            std::ignore =
                geode::convert_surface_into_section( *non_manifold, {} );
        } ),
            "A surface with a non-manifold edge should be rejected" );
    }
} // namespace

void test()
{
    geode::OpenGeodeModelLibrary::initialize();
    test_single_loop();
    test_corner_vertices();
    test_hole();
    test_pinch();
    test_errors();
}

OPENGEODE_TEST( "convert-to-section" )
