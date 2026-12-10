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
#include <tuple>

#include <geode/basic/assert.hpp>
#include <geode/basic/range.hpp>
#include <geode/basic/types.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/builder/surface_mesh_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/core/surface_mesh.hpp>

#include <geode/model/helpers/component_mesh_point3d.hpp>
#include <geode/model/helpers/convert_to_wire.hpp>
#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/builder/section_builder.hpp>
#include <geode/model/representation/builder/wire_builder.hpp>
#include <geode/model/representation/core/section.hpp>
#include <geode/model/representation/core/wire.hpp>

#include <geode/tests/common.hpp>

namespace
{
    // Abscissas of the vertices: 0, 3, 7, 19, 22
    constexpr std::array< double, 5 > ABSCISSAS{ 0., 3., 7., 19., 22. };

    const std::array< geode::Point3D, 5 >& polyline()
    {
        static const std::array< geode::Point3D, 5 > points{
            geode::Point3D{ { 0., 0., 0. } },
            geode::Point3D{ { 3., 0., 0. } },
            geode::Point3D{ { 3., 4., 0. } },
            geode::Point3D{ { 3., 4., 12. } },
            geode::Point3D{ { 6., 4., 12. } },
        };
        return points;
    }

    template < typename Function >
    bool throws( Function&& function )
    {
        try
        {
            function();
        }
        catch( const geode::OpenGeodeException& )
        {
            return true;
        }
        return false;
    }

    // Curve point whose abscissa is the given one
    const geode::Point3D& curve_point( double abscissa )
    {
        for( const auto vertex : geode::Indices{ ABSCISSAS } )
        {
            if( std::fabs( ABSCISSAS[vertex] - abscissa )
                < geode::GLOBAL_EPSILON )
            {
                return polyline()[vertex];
            }
        }
        throw geode::OpenGeodeModelException{ nullptr,
            geode::OpenGeodeException::TYPE::internal, "Unknown abscissa ",
            abscissa };
    }

    template < typename Component >
    void check_wire_component( const Component& component )
    {
        const auto& mesh = component.mesh();
        for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
        {
            geode::OpenGeodeModelException::test(
                geode::component_mesh_vertex_point3d( component, vertex )
                    .inexact_equal(
                        curve_point( mesh.point( vertex ).value( 0 ) ) ),
                "Wrong 3D point of Wire component vertex ", vertex );
        }
        geode::OpenGeodeModelException::test( throws( [&component, &mesh] {
            std::ignore = geode::component_mesh_vertex_point3d(
                component, mesh.nb_vertices() );
        } ),
            "An out of range vertex should be rejected" );
    }

    void test_wire_round_trip()
    {
        auto curve = geode::EdgedCurve3D::create();
        auto builder = geode::EdgedCurveBuilder3D::create( *curve );
        for( const auto& point : polyline() )
        {
            builder->create_point( point );
        }
        for( const auto vertex : geode::Range{ 4 } )
        {
            builder->create_edge( vertex, vertex + 1 );
        }
        const std::array< geode::index_t, 1 > corner_vertices{ 2 };
        const auto wire =
            geode::convert_curve_into_wire( *curve, corner_vertices );
        geode::OpenGeodeModelException::test(
            wire.nb_corners() == 3 && wire.nb_lines() == 2,
            "Wrong Wire components" );
        for( const auto& corner : wire.corners() )
        {
            check_wire_component( corner );
        }
        for( const auto& line : wire.lines() )
        {
            check_wire_component( line );
        }
    }

    void test_wire_without_active_crs()
    {
        geode::Wire wire;
        geode::WireBuilder builder{ wire };
        const auto& corner = wire.corner( builder.add_corner() );
        builder.corner_mesh_builder( corner )->create_point(
            geode::Point1D{ { 1. } } );
        const auto& line = wire.line( builder.add_line() );
        auto line_builder = builder.line_mesh_builder( line );
        line_builder->create_point( geode::Point1D{ { 1. } } );
        line_builder->create_point( geode::Point1D{ { 2. } } );
        line_builder->create_edge( 0, 1 );
        geode::OpenGeodeModelException::test( throws( [&corner] {
            std::ignore = geode::component_mesh_vertex_point3d( corner, 0 );
        } ),
            "A Corner without active 3D CRS should be rejected" );
        geode::OpenGeodeModelException::test( throws( [&line] {
            std::ignore = geode::component_mesh_vertex_point3d( line, 1 );
        } ),
            "A Line without active 3D CRS should be rejected" );
    }

    template < typename MeshBuilder >
    void set_points3d( geode::AttributeManager& attribute_manager,
        MeshBuilder& builder,
        double z )
    {
        auto crs_builder =
            builder.coordinate_reference_system_manager_builder3D();
        crs_builder.register_coordinate_reference_system(
            geode::COMPONENT_MESH_3D_CRS_NAME,
            std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
                attribute_manager, geode::COMPONENT_MESH_3D_CRS_NAME ) );
        crs_builder.set_active_coordinate_reference_system(
            geode::COMPONENT_MESH_3D_CRS_NAME );
        auto& crs = crs_builder.active_coordinate_reference_system();
        for( const auto vertex :
            geode::Range{ attribute_manager.nb_elements() } )
        {
            crs.set_point( vertex,
                geode::Point3D{ { static_cast< double >( vertex ), 1., z } } );
        }
    }

    template < typename Component >
    void check_section_component( const Component& component, double z )
    {
        const auto nb_vertices = component.mesh().nb_vertices();
        for( const auto vertex : geode::Range{ nb_vertices } )
        {
            geode::OpenGeodeModelException::test(
                geode::component_mesh_vertex_point3d( component, vertex )
                    .inexact_equal( geode::Point3D{
                        { static_cast< double >( vertex ), 1., z } } ),
                "Wrong 3D point of Section component vertex ", vertex );
        }
        geode::OpenGeodeModelException::test(
            throws( [&component, nb_vertices] {
                std::ignore = geode::component_mesh_vertex_point3d(
                    component, nb_vertices );
            } ),
            "An out of range Section vertex should be rejected" );
    }

    void test_section()
    {
        geode::Section section;
        geode::SectionBuilder builder{ section };
        const auto& corner = section.corner( builder.add_corner() );
        const auto& line = section.line( builder.add_line() );
        const auto& surface = section.surface( builder.add_surface() );
        auto corner_builder = builder.corner_mesh_builder( corner );
        auto line_builder = builder.line_mesh_builder( line );
        auto surface_builder = builder.surface_mesh_builder( surface );
        corner_builder->create_point( geode::Point2D{ { 0., 0. } } );
        line_builder->create_point( geode::Point2D{ { 0., 0. } } );
        line_builder->create_point( geode::Point2D{ { 1., 0. } } );
        line_builder->create_edge( 0, 1 );
        surface_builder->create_point( geode::Point2D{ { 0., 0. } } );
        surface_builder->create_point( geode::Point2D{ { 1., 0. } } );
        surface_builder->create_point( geode::Point2D{ { 0., 1. } } );
        surface_builder->create_polygon( { 0, 1, 2 } );

        geode::OpenGeodeModelException::test( throws( [&corner] {
            std::ignore = geode::component_mesh_vertex_point3d( corner, 0 );
        } ),
            "A Corner2D without active 3D CRS should be rejected" );
        geode::OpenGeodeModelException::test( throws( [&line] {
            std::ignore = geode::component_mesh_vertex_point3d( line, 0 );
        } ),
            "A Line2D without active 3D CRS should be rejected" );
        geode::OpenGeodeModelException::test( throws( [&surface] {
            std::ignore = geode::component_mesh_vertex_point3d( surface, 0 );
        } ),
            "A Surface2D without active 3D CRS should be rejected" );

        set_points3d(
            corner.mesh().vertex_attribute_manager(), *corner_builder, 1. );
        set_points3d(
            line.mesh().vertex_attribute_manager(), *line_builder, 2. );
        set_points3d(
            surface.mesh().vertex_attribute_manager(), *surface_builder, 3. );
        check_section_component( corner, 1. );
        check_section_component( line, 2. );
        check_section_component( surface, 3. );
    }
} // namespace

void test()
{
    geode::OpenGeodeModelLibrary::initialize();
    test_wire_round_trip();
    test_wire_without_active_crs();
    test_section();
}

OPENGEODE_TEST( "component-mesh-point3d" )
