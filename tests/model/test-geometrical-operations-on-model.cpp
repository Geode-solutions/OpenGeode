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

#include <cmath>
#include <functional>
#include <string_view>

#include <geode/basic/assert.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/range.hpp>

#include <geode/geometry/bounding_box.hpp>
#include <geode/geometry/point.hpp>
#include <geode/geometry/vector.hpp>

#include <geode/geometry/coordinate_system.hpp>

#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/builder/regular_grid_solid_builder.hpp>
#include <geode/mesh/builder/regular_grid_surface_builder.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/core/regular_grid_solid.hpp>
#include <geode/mesh/core/regular_grid_surface.hpp>
#include <geode/mesh/core/solid_mesh.hpp>
#include <geode/mesh/core/surface_mesh.hpp>

#include <geode/model/helpers/geometrical_operations_on_model.hpp>
#include <geode/model/mixin/core/block.hpp>
#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/builder/brep_builder.hpp>
#include <geode/model/representation/builder/section_builder.hpp>
#include <geode/model/representation/core/brep.hpp>
#include <geode/model/representation/core/section.hpp>
#include <geode/model/representation/io/brep_input.hpp>
#include <geode/model/representation/io/section_input.hpp>

#include <geode/tests/common.hpp>

namespace
{
    constexpr double Z_SCALE{ 10 };
    constexpr double X_SLOPE{ 0.1 };
    constexpr double Y_SLOPE{ 0.2 };

    template < typename Model >
    const geode::Point< Model::dim >& cmv_point(
        const Model& model, const geode::ComponentMeshVertex& cmv )
    {
        const auto& type = cmv.component_id.type;
        const auto& component = cmv.component_id.id;
        if( type == geode::Corner< Model::dim >::component_type_static() )
        {
            return model.corner( component ).mesh().point( cmv.vertex );
        }
        if( type == geode::Line< Model::dim >::component_type_static() )
        {
            return model.line( component ).mesh().point( cmv.vertex );
        }
        if( type == geode::Surface< Model::dim >::component_type_static() )
        {
            return model.surface( component ).mesh().point( cmv.vertex );
        }
        if constexpr( Model::dim == 3 )
        {
            if( type == geode::Block3D::component_type_static() )
            {
                return model.block( component ).mesh().point( cmv.vertex );
            }
        }
        throw geode::OpenGeodeModelException{ cmv.component_id,
            geode::OpenGeodeException::TYPE::internal,
            "[Test] Unknown component type" };
    }

    template < typename Model >
    void check_unique_vertices( const Model& model )
    {
        for( const auto unique_vertex :
            geode::Range{ model.nb_unique_vertices() } )
        {
            const auto& cmvs = model.component_mesh_vertices( unique_vertex );
            if( cmvs.empty() )
            {
                continue;
            }
            const auto& point = model.point( unique_vertex );
            geode::OpenGeodeModelException::test(
                point == cmv_point( model, cmvs.front() ),
                "[Test] Unique vertex ", unique_vertex,
                " point should be the point of its first component mesh "
                "vertex" );
            for( const auto& cmv : cmvs )
            {
                geode::OpenGeodeModelException::test(
                    cmv_point( model, cmv ) == point, "[Test] Unique vertex ",
                    unique_vertex,
                    " has component mesh vertices at different positions" );
            }
        }
    }

    template < geode::index_t dimension, typename Range >
    void add_transformed_points( geode::BoundingBox< dimension >& box,
        const Range& components,
        const std::function< geode::Point< dimension >(
            const geode::Point< dimension >& ) >& transform )
    {
        for( const auto& component : components )
        {
            const auto& mesh = component.mesh();
            for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
            {
                box.add_point( transform( mesh.point( vertex ) ) );
            }
        }
    }

    template < typename Model >
    geode::BoundingBox< Model::dim > expected_bounding_box( const Model& model,
        const std::function< geode::Point< Model::dim >(
            const geode::Point< Model::dim >& ) >& transform )
    {
        geode::BoundingBox< Model::dim > box;
        add_transformed_points< Model::dim >( box, model.corners(), transform );
        add_transformed_points< Model::dim >( box, model.lines(), transform );
        add_transformed_points< Model::dim >(
            box, model.surfaces(), transform );
        if constexpr( Model::dim == 3 )
        {
            add_transformed_points< Model::dim >(
                box, model.blocks(), transform );
        }
        return box;
    }

    template < geode::index_t dimension >
    void check_bounding_box( const geode::BoundingBox< dimension >& box,
        const geode::BoundingBox< dimension >& expected,
        std::string_view operation )
    {
        geode::OpenGeodeModelException::test(
            box.min().inexact_equal( expected.min() )
                && box.max().inexact_equal( expected.max() ),
            "[Test] Wrong bounding box after ", operation, ": ",
            box.min().string(), " - ", box.max().string(), " instead of ",
            expected.min().string(), " - ", expected.max().string() );
    }

    template < typename Model >
    void check_isolated_unique_vertex(
        const Model& model, geode::index_t unique_vertex )
    {
        bool thrown{ false };
        try
        {
            geode_unused( model.point( unique_vertex ) );
        }
        catch( const geode::OpenGeodeException& exception )
        {
            thrown = true;
            geode::OpenGeodeModelException::test(
                exception.type() == geode::OpenGeodeException::TYPE::data,
                "[Test] Point of an isolated unique vertex should be a data "
                "error" );
        }
        geode::OpenGeodeModelException::test(
            thrown, "[Test] Point of an isolated unique vertex should throw" );
    }

    void test_brep( std::string_view file )
    {
        geode::Logger::info( "[Test] Transforming ", file );
        const auto filename = absl::StrCat( geode::DATA_PATH, file );
        auto brep = geode::load_one( geode::load_brep( filename ), filename );
        geode::BRepBuilder builder{ brep };
        const auto isolated = builder.create_unique_vertex();
        const auto& free_corner = brep.corner( builder.add_corner() );
        const geode::Point3D free_point{ { 1, 2, 3 } };
        builder.corner_mesh_builder( free_corner )->create_point( free_point );
        geode::OpenGeodeModelException::test(
            brep.unique_vertex( { free_corner.component_id(), 0 } )
                == geode::NO_ID,
            "[Test] The free corner vertex should have no unique vertex" );
        check_unique_vertices( brep );
        check_isolated_unique_vertex( brep, isolated );

        const geode::Vector3D translation{ { 1, -2, 3.5 } };
        const auto box = brep.bounding_box();
        geode::BoundingBox3D translated_box;
        translated_box.add_point( box.min() + translation );
        translated_box.add_point( box.max() + translation );
        translate_brep( brep, builder, translation );
        check_unique_vertices( brep );
        check_bounding_box( brep.bounding_box(), translated_box, "translate" );
        geode::OpenGeodeModelException::test(
            free_corner.mesh().point( 0 ) == free_point + translation,
            "[Test] Free corner vertex should be translated" );

        const std::array< double, 3 > scale{ 1, 1, Z_SCALE };
        const auto expected_rescaled = expected_bounding_box< geode::BRep >(
            brep, [&scale]( const geode::Point3D& point ) {
                return geode::Point3D{ { point.value( 0 ) * scale[0],
                    point.value( 1 ) * scale[1],
                    point.value( 2 ) * scale[2] } };
            } );
        const auto box_before_rescale = brep.bounding_box();
        rescale_brep( brep, builder, scale );
        check_unique_vertices( brep );
        const auto rescaled_box = brep.bounding_box();
        check_bounding_box( rescaled_box, expected_rescaled, "rescale" );
        geode::OpenGeodeModelException::test(
            std::abs( rescaled_box.max().value( 2 )
                      - ( Z_SCALE * box_before_rescale.max().value( 2 ) ) )
                < geode::GLOBAL_EPSILON,
            "[Test] Wrong max z after rescale" );

        const std::function< geode::Point3D( const geode::Point3D& ) >
            z_function = []( const geode::Point3D& point ) {
                return geode::Point3D{ { point.value( 0 ), point.value( 1 ),
                    point.value( 2 ) + ( X_SLOPE * point.value( 0 ) )
                        - ( Y_SLOPE * point.value( 1 ) ) } };
            };
        const auto expected_z = expected_bounding_box( brep, z_function );
        transform_brep( brep, builder, z_function );
        check_unique_vertices( brep );
        check_bounding_box( brep.bounding_box(), expected_z, "z-function" );

        check_isolated_unique_vertex( brep, isolated );
    }

    void test_section()
    {
        const auto filename = absl::StrCat( geode::DATA_PATH, "quad.og_sctn" );
        auto section =
            geode::load_one( geode::load_section( filename ), filename );
        geode::SectionBuilder builder{ section };
        const auto isolated = builder.create_unique_vertex();
        check_unique_vertices( section );
        check_isolated_unique_vertex( section, isolated );

        const geode::Vector2D translation{ { -1.5, 2 } };
        const auto box = section.bounding_box();
        geode::BoundingBox2D translated_box;
        translated_box.add_point( box.min() + translation );
        translated_box.add_point( box.max() + translation );
        translate_section( section, builder, translation );
        check_unique_vertices( section );
        check_bounding_box(
            section.bounding_box(), translated_box, "translate" );

        const std::array< double, 2 > scale{ 1, Z_SCALE };
        const auto expected_rescaled = expected_bounding_box< geode::Section >(
            section, [&scale]( const geode::Point2D& point ) {
                return geode::Point2D{ { point.value( 0 ) * scale[0],
                    point.value( 1 ) * scale[1] } };
            } );
        rescale_section( section, builder, scale );
        check_unique_vertices( section );
        check_bounding_box(
            section.bounding_box(), expected_rescaled, "rescale" );

        const std::function< geode::Point2D( const geode::Point2D& ) >
            y_function = []( const geode::Point2D& point ) {
                return geode::Point2D{ { point.value( 0 ),
                    point.value( 1 ) + ( X_SLOPE * point.value( 0 ) ) } };
            };
        const auto expected_y = expected_bounding_box( section, y_function );
        transform_section( section, builder, y_function );
        check_unique_vertices( section );
        check_bounding_box( section.bounding_box(), expected_y, "y-function" );

        check_isolated_unique_vertex( section, isolated );
    }

    template < geode::index_t dimension >
    geode::Point< dimension > rescaled( const geode::Point< dimension >& point,
        const std::array< double, dimension >& scale )
    {
        auto result = point;
        for( const auto d : geode::LRange{ dimension } )
        {
            result.set_value( d, point.value( d ) * scale[d] );
        }
        return result;
    }

    template < geode::index_t dimension >
    void check_grid( const geode::RegularGrid< dimension >& grid,
        const geode::Point< dimension >& origin,
        const std::array< double, dimension >& cells_length,
        std::string_view operation )
    {
        geode::OpenGeodeModelException::test(
            grid.grid_coordinate_system().origin().inexact_equal( origin ),
            "[Test] Wrong grid origin after ", operation, ": ",
            grid.grid_coordinate_system().origin().string(), " instead of ",
            origin.string() );
        for( const auto d : geode::LRange{ dimension } )
        {
            geode::OpenGeodeModelException::test(
                std::abs( grid.cell_length_in_direction( d ) - cells_length[d] )
                    < geode::GLOBAL_EPSILON,
                "[Test] Wrong grid cell length in direction ", d, " after ",
                operation );
        }
        for( const auto vertex : geode::Range{ grid.nb_vertices() } )
        {
            const auto grid_point =
                grid.grid_point( grid.vertex_indices( vertex ) );
            geode::OpenGeodeModelException::test(
                grid_point.inexact_equal( grid.point( vertex ) ),
                "[Test] Grid point of vertex ", vertex,
                " does not match its mesh point after ", operation, ": ",
                grid_point.string(), " instead of ",
                grid.point( vertex ).string() );
        }
    }

    void test_grid_brep()
    {
        geode::Logger::info( "[Test] Transforming a BRep with a grid block" );
        geode::BRep brep;
        geode::BRepBuilder builder{ brep };
        const auto& block = brep.block( builder.add_block() );
        auto block_grid = geode::RegularGrid3D::create();
        geode::RegularGridBuilder3D::create( *block_grid )
            ->initialize_grid( geode::Point3D{}, { 2, 3, 4 }, 1 );
        builder.update_block_mesh( block, std::move( block_grid ) );
        const auto& grid =
            dynamic_cast< const geode::RegularGrid3D& >( block.mesh() );

        const geode::Vector3D translation{ { 1, -2, 3.5 } };
        translate_brep( brep, builder, translation );
        const geode::Point3D translated_origin{ { 1, -2, 3.5 } };
        check_grid< 3 >( grid, translated_origin, { 1, 1, 1 }, "translate" );

        const std::array< double, 3 > scale{ 2, 0.5, Z_SCALE };
        rescale_brep( brep, builder, scale );
        const auto rescaled_origin = rescaled< 3 >( translated_origin, scale );
        check_grid< 3 >( grid, rescaled_origin, scale, "rescale" );
        const geode::Grid3D::VertexIndices vertex{ 1, 2, 3 };
        const geode::Point3D expected_vertex_point{ { rescaled_origin.value( 0 )
                                                          + scale[0],
            rescaled_origin.value( 1 ) + ( 2 * scale[1] ),
            rescaled_origin.value( 2 ) + ( 3 * scale[2] ) } };
        geode::OpenGeodeModelException::test(
            grid.grid_point( vertex ).inexact_equal( expected_vertex_point ),
            "[Test] Wrong grid point after rescale" );

        // Affine shear: z += X_SLOPE * x
        transform_brep( brep, builder, []( const geode::Point3D& point ) {
            return geode::Point3D{ { point.value( 0 ), point.value( 1 ),
                point.value( 2 ) + ( X_SLOPE * point.value( 0 ) ) } };
        } );
        const geode::Point3D sheared_origin{ { rescaled_origin.value( 0 ),
            rescaled_origin.value( 1 ),
            rescaled_origin.value( 2 )
                + ( X_SLOPE * rescaled_origin.value( 0 ) ) } };
        const std::array< double, 3 > sheared_lengths{
            std::sqrt( ( scale[0] * scale[0] )
                       + ( X_SLOPE * X_SLOPE * scale[0] * scale[0] ) ),
            scale[1], scale[2]
        };
        check_grid< 3 >( grid, sheared_origin, sheared_lengths, "shear" );
    }

    void test_grid_section()
    {
        geode::Logger::info(
            "[Test] Transforming a Section with a grid surface" );
        geode::Section section;
        geode::SectionBuilder builder{ section };
        const auto& surface = section.surface( builder.add_surface() );
        const geode::Point2D origin{ { 1, 2 } };
        auto surface_grid = geode::RegularGrid2D::create();
        geode::RegularGridBuilder2D::create( *surface_grid )
            ->initialize_grid( origin, { 3, 4 }, 1 );
        builder.update_surface_mesh( surface, std::move( surface_grid ) );
        const auto& grid =
            dynamic_cast< const geode::RegularGrid2D& >( surface.mesh() );
        // Grid vertices linked to unique vertices take the transformed point
        // of their unique vertex
        const auto first_unique_vertex =
            builder.create_unique_vertices( grid.nb_vertices() );
        for( const auto vertex : geode::Range{ grid.nb_vertices() } )
        {
            builder.set_unique_vertex( { surface.component_id(), vertex },
                first_unique_vertex + vertex );
        }

        const geode::Vector2D translation{ { -1.5, 2 } };
        translate_section( section, builder, translation );
        check_unique_vertices( section );
        const auto translated_origin = origin + translation;
        check_grid< 2 >( grid, translated_origin, { 1, 1 }, "translate" );

        const std::array< double, 2 > scale{ 3, Z_SCALE };
        rescale_section( section, builder, scale );
        check_unique_vertices( section );
        const auto rescaled_origin = rescaled< 2 >( translated_origin, scale );
        check_grid< 2 >( grid, rescaled_origin, scale, "rescale" );
        const geode::Grid2D::VertexIndices vertex{ 3, 4 };
        const geode::Point2D expected_vertex_point{ { rescaled_origin.value( 0 )
                                                          + ( 3 * scale[0] ),
            rescaled_origin.value( 1 ) + ( 4 * scale[1] ) } };
        geode::OpenGeodeModelException::test(
            grid.grid_point( vertex ).inexact_equal( expected_vertex_point ),
            "[Test] Wrong grid point after rescale" );
    }
} // namespace

void test()
{
    geode::OpenGeodeModelLibrary::initialize();
    // Its Blocks have empty meshes
    test_brep( "layers.og_brep" );
    // Its Blocks have meshes
    test_brep( "test_mesh3.og_brep" );
    test_section();
    test_grid_brep();
    test_grid_section();
}

OPENGEODE_TEST( "geometrical-operations-on-model" )
