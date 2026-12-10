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
#include <tuple>
#include <vector>

#include <absl/algorithm/container.h>
#include <absl/container/flat_hash_set.h>

#include <geode/basic/assert.hpp>
#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/range.hpp>
#include <geode/basic/uuid.hpp>
#include <geode/basic/variable_attribute.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/core/coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/point_set.hpp>

#include <geode/model/helpers/component_mesh_point3d.hpp>
#include <geode/model/helpers/convert_to_wire.hpp>
#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/representation/core/wire.hpp>

#include <geode/tests/common.hpp>

namespace
{
    // Abscissas of the vertices: 0, 3, 7, 19, 22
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

    constexpr std::array< double, 5 > ABSCISSAS{ 0., 3., 7., 19., 22. };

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

    std::unique_ptr< geode::EdgedCurve3D > create_curve()
    {
        auto curve = geode::EdgedCurve3D::create();
        auto builder = geode::EdgedCurveBuilder3D::create( *curve );
        for( const auto& point : polyline() )
        {
            builder->create_point( point );
        }
        // edges are not created in chain order
        builder->create_edge( 3, 4 );
        builder->create_edge( 0, 1 );
        builder->create_edge( 2, 3 );
        builder->create_edge( 1, 2 );
        auto& manager = curve->vertex_attribute_manager();
        geode::AttributeValues< double > gamma_values;
        gamma_values.default_value = 0.;
        // not interpolable on the curve: convert_curve_into_wire flags it
        const auto gamma_id =
            manager.create_attribute< geode::VariableAttribute, double >(
                "gamma", gamma_values, {} );
        geode::AttributeValues< int > code_values;
        code_values.default_value = -1;
        const auto code_id =
            manager.create_attribute< geode::VariableAttribute, int >(
                "code", code_values, {} );
        auto gamma = manager.find_attribute< geode::VariableAttribute, double >(
            gamma_id );
        auto code =
            manager.find_attribute< geode::VariableAttribute, int >( code_id );
        for( const auto vertex : geode::Range{ curve->nb_vertices() } )
        {
            gamma->set_value( vertex, 10. * vertex );
            code->set_value( vertex, 100 + static_cast< int >( vertex ) );
        }
        return curve;
    }

    void check_near( double value, double answer, std::string_view what )
    {
        geode::OpenGeodeModelException::test(
            std::fabs( value - answer ) < 1e-9, "Wrong ", what );
    }

    template < typename T >
    std::shared_ptr< geode::VariableAttribute< T > > attribute_by_name(
        geode::AttributeManager& manager, std::string_view name )
    {
        const auto ids = manager.attribute_ids_matching_name( name );
        geode::OpenGeodeModelException::test(
            ids.has_value() && ids->size() == 1, "Attribute ", name,
            " should exist once" );
        return manager.find_attribute< geode::VariableAttribute, T >(
            ids->front() );
    }

    template < typename Mesh >
    void check_vertex( const Mesh& mesh,
        geode::index_t vertex,
        double abscissa,
        const geode::Point3D& point,
        double gamma,
        int code )
    {
        check_near( mesh.point( vertex ).value( 0 ), abscissa, "abscissa" );
        const auto& crs_manager = mesh.coordinate_reference_system_manager3D();
        geode::OpenGeodeModelException::test(
            crs_manager.active_coordinate_reference_system_name()
                == geode::COMPONENT_MESH_3D_CRS_NAME,
            "The position_3D CRS should be active" );
        geode::OpenGeodeModelException::test(
            crs_manager.active_coordinate_reference_system()
                .point( vertex )
                .inexact_equal( point ),
            "Wrong trajectory point" );
        auto& manager = mesh.vertex_attribute_manager();
        const auto gamma_attribute =
            attribute_by_name< double >( manager, "gamma" );
        check_near(
            gamma_attribute->value( vertex ), gamma, "interpolated attribute" );
        geode::OpenGeodeModelException::test(
            gamma_attribute->properties().interpolable,
            "A double attribute should be interpolable on the Wire meshes" );
        geode::OpenGeodeModelException::test(
            attribute_by_name< int >( manager, "code" )->value( vertex )
                == code,
            "Wrong int attribute" );
    }

    std::vector< const geode::Line1D* > sorted_lines( const geode::Wire& wire )
    {
        std::vector< const geode::Line1D* > lines;
        for( const auto& line : wire.lines() )
        {
            lines.push_back( &line );
        }
        absl::c_sort( lines, []( const auto* line0, const auto* line1 ) {
            return line0->mesh().point( 0 ).value( 0 )
                   < line1->mesh().point( 0 ).value( 0 );
        } );
        return lines;
    }

    std::vector< const geode::Corner1D* > sorted_corners(
        const geode::Wire& wire )
    {
        std::vector< const geode::Corner1D* > corners;
        for( const auto& corner : wire.corners() )
        {
            corners.push_back( &corner );
        }
        absl::c_sort( corners, []( const auto* corner0, const auto* corner1 ) {
            return corner0->mesh().point( 0 ).value( 0 )
                   < corner1->mesh().point( 0 ).value( 0 );
        } );
        return corners;
    }

    void check_topology(
        const geode::Wire& wire, geode::index_t nb_chain_vertices )
    {
        const auto lines = sorted_lines( wire );
        const auto corners = sorted_corners( wire );
        geode::OpenGeodeModelException::test(
            corners.size() == lines.size() + 1,
            "A chain has one more Corner than Lines" );
        for( const auto line_id : geode::Range{ lines.size() } )
        {
            const auto& mesh = lines[line_id]->mesh();
            const auto last = mesh.nb_vertices() - 1;
            geode::OpenGeodeModelException::test(
                mesh.nb_edges() == last, "Wrong number of line edges" );
            absl::flat_hash_set< geode::uuid > boundaries;
            for( const auto& corner : wire.boundaries( *lines[line_id] ) )
            {
                boundaries.insert( corner.id() );
            }
            geode::OpenGeodeModelException::test(
                boundaries.size() == 2
                    && boundaries.contains( corners[line_id]->id() )
                    && boundaries.contains( corners[line_id + 1]->id() ),
                "Wrong Line boundaries" );
            geode::OpenGeodeModelException::test(
                wire.unique_vertex( { corners[line_id]->component_id(), 0 } )
                    == wire.unique_vertex(
                        { lines[line_id]->component_id(), 0 } ),
                "Wrong first unique vertex of a Line" );
            geode::OpenGeodeModelException::test(
                wire.unique_vertex(
                    { corners[line_id + 1]->component_id(), 0 } )
                    == wire.unique_vertex(
                        { lines[line_id]->component_id(), last } ),
                "Wrong last unique vertex of a Line" );
        }
        geode::OpenGeodeModelException::test(
            wire.nb_unique_vertices() == nb_chain_vertices,
            "Wrong number of unique vertices" );
        for( const auto& corner : corners )
        {
            geode::OpenGeodeModelException::test(
                wire.unique_vertex( { corner->component_id(), 0 } )
                    != geode::NO_ID,
                "A Corner vertex has no unique vertex" );
        }
        absl::flat_hash_set< geode::index_t > interior_unique_vertices;
        for( const auto& line : lines )
        {
            for( const auto vertex :
                geode::Range{ line->mesh().nb_vertices() } )
            {
                const auto unique_vertex =
                    wire.unique_vertex( { line->component_id(), vertex } );
                geode::OpenGeodeModelException::test(
                    unique_vertex != geode::NO_ID,
                    "A Line vertex has no unique vertex" );
                const auto nb_links =
                    wire.component_mesh_vertices( unique_vertex ).size();
                if( vertex == 0 || vertex + 1 == line->mesh().nb_vertices() )
                {
                    geode::OpenGeodeModelException::test( nb_links >= 2,
                        "A Line end should be linked to its Corner" );
                    continue;
                }
                geode::OpenGeodeModelException::test(
                    nb_links == 1, "An interior vertex should be linked once" );
                geode::OpenGeodeModelException::test(
                    interior_unique_vertices.insert( unique_vertex ).second,
                    "Interior vertices should have distinct unique vertices" );
            }
        }
    }

    void test_corner_vertices()
    {
        const auto curve = create_curve();
        // unsorted, duplicated and chain ends
        const std::array< geode::index_t, 4 > corner_vertices{ 2, 2, 0, 4 };
        const auto wire =
            geode::convert_curve_into_wire( *curve, corner_vertices );
        geode::OpenGeodeModelException::test(
            wire.nb_corners() == 3, "Wrong nb corners" );
        geode::OpenGeodeModelException::test(
            wire.nb_lines() == 2, "Wrong nb lines" );
        check_topology( wire, 5 );

        const auto corners = sorted_corners( wire );
        for( const auto corner_id : geode::Range{ 3 } )
        {
            const auto vertex = 2 * corner_id;
            check_vertex( corners[corner_id]->mesh(), 0, ABSCISSAS[vertex],
                polyline()[vertex], 10. * vertex, 100 + vertex );
        }
        const auto lines = sorted_lines( wire );
        // the 3D coordinates of the curve must not leak as a log attribute
        geode::index_t nb_point3d{ 0 };
        auto& line_manager = lines[0]->mesh().vertex_attribute_manager();
        for( const auto& id : line_manager.attribute_ids() )
        {
            nb_point3d += line_manager.find_generic_attribute( id )->type()
                                  == typeid( geode::Point3D ).name()
                              ? 1
                              : 0;
        }
        geode::OpenGeodeModelException::test( nb_point3d == 1,
            "Only the position_3D CRS should hold 3D points on a Line" );
        for( const auto line_id : geode::Range{ 2 } )
        {
            const auto& mesh = lines[line_id]->mesh();
            geode::OpenGeodeModelException::test(
                mesh.nb_vertices() == 3, "Wrong line size" );
            for( const auto line_vertex : geode::Range{ 3 } )
            {
                const auto vertex = 2 * line_id + line_vertex;
                check_vertex( mesh, line_vertex, ABSCISSAS[vertex],
                    polyline()[vertex], 10. * vertex, 100 + vertex );
            }
        }
    }

    void test_corner_abscissas()
    {
        const auto curve = create_curve();
        // unsorted, duplicated, chain ends, a value snapped on vertex 1 and
        // another one on the inserted vertex
        const std::array< double, 7 > abscissas{ 19., 5., 5., 0., 22.,
            3. + 1e-8, 5. + 1e-8 };
        const auto wire = geode::convert_curve_into_wire( *curve, abscissas );
        geode::OpenGeodeModelException::test(
            wire.nb_corners() == 5, "Wrong nb corners" );
        geode::OpenGeodeModelException::test(
            wire.nb_lines() == 4, "Wrong nb lines" );
        check_topology( wire, 6 );

        const auto lines = sorted_lines( wire );
        const std::array< geode::index_t, 4 > nb_vertices{ 2, 2, 3, 2 };
        for( const auto line_id : geode::Range{ 4 } )
        {
            geode::OpenGeodeModelException::test(
                lines[line_id]->mesh().nb_vertices() == nb_vertices[line_id],
                "Wrong line size" );
        }
        // Vertex inserted in the middle of edge (1, 2)
        const geode::Point3D middle{ { 3., 2., 0. } };
        check_vertex( lines[1]->mesh(), 1, 5., middle, 15., -1 );
        check_vertex( lines[2]->mesh(), 0, 5., middle, 15., -1 );
        check_vertex( lines[2]->mesh(), 1, 7., polyline()[2], 20., 102 );
        check_vertex( lines[2]->mesh(), 2, 19., polyline()[3], 30., 103 );
        const auto corners = sorted_corners( wire );
        check_vertex( corners[2]->mesh(), 0, 5., middle, 15., -1 );
        check_vertex( corners[1]->mesh(), 0, 3., polyline()[1], 10., 101 );
    }

    void test_several_abscissas_in_one_edge()
    {
        const auto curve = create_curve();
        // edge (1, 2) spans abscissas 3 to 7: gamma 10 to 20
        const std::array< double, 2 > abscissas{ 4., 6. };
        const auto wire = geode::convert_curve_into_wire( *curve, abscissas );
        geode::OpenGeodeModelException::test(
            wire.nb_corners() == 4 && wire.nb_lines() == 3,
            "Wrong number of components" );
        check_topology( wire, 7 );
        const auto lines = sorted_lines( wire );
        // line 0: 0, 3, 4 ; line 1: 4, 6 ; line 2: 6, 7, 19, 22
        geode::OpenGeodeModelException::test(
            lines[0]->mesh().nb_vertices() == 3
                && lines[1]->mesh().nb_vertices() == 2
                && lines[2]->mesh().nb_vertices() == 4,
            "Wrong line sizes" );
        const geode::Point3D first{ { 3., 1., 0. } };
        const geode::Point3D second{ { 3., 3., 0. } };
        check_vertex( lines[0]->mesh(), 2, 4., first, 12.5, -1 );
        check_vertex( lines[1]->mesh(), 0, 4., first, 12.5, -1 );
        check_vertex( lines[1]->mesh(), 1, 6., second, 17.5, -1 );
        check_vertex( lines[2]->mesh(), 0, 6., second, 17.5, -1 );
        check_vertex( lines[2]->mesh(), 1, 7., polyline()[2], 20., 102 );
    }

    void test_errors()
    {
        const auto curve = create_curve();
        const std::array< double, 1 > too_far{ 22.5 };
        geode::OpenGeodeModelException::test( throws( [&curve, &too_far] {
            std::ignore = geode::convert_curve_into_wire( *curve, too_far );
        } ),
            "An abscissa after the end should be rejected" );
        const std::array< double, 1 > negative{ -1. };
        geode::OpenGeodeModelException::test( throws( [&curve, &negative] {
            std::ignore = geode::convert_curve_into_wire( *curve, negative );
        } ),
            "A negative abscissa should be rejected" );
        const std::array< geode::index_t, 1 > unknown{ 5 };
        geode::OpenGeodeModelException::test( throws( [&curve, &unknown] {
            std::ignore = geode::convert_curve_into_wire( *curve, unknown );
        } ),
            "An unknown vertex should be rejected" );

        // vertex 2 has three edges
        auto branching = create_curve();
        auto builder = geode::EdgedCurveBuilder3D::create( *branching );
        builder->create_point( geode::Point3D{ { 0., 4., 0. } } );
        builder->create_edge( 2, 5 );
        geode::OpenGeodeModelException::test( throws( [&branching] {
            std::ignore = geode::convert_curve_into_wire(
                *branching, absl::Span< const double >{} );
        } ),
            "A branching curve should be rejected" );

        // two disconnected chains
        auto disconnected = geode::EdgedCurve3D::create();
        auto disconnected_builder =
            geode::EdgedCurveBuilder3D::create( *disconnected );
        for( const auto vertex : geode::Range{ 4 } )
        {
            disconnected_builder->create_point(
                geode::Point3D{ { static_cast< double >( vertex ), 0., 0. } } );
        }
        disconnected_builder->create_edge( 0, 1 );
        disconnected_builder->create_edge( 2, 3 );
        geode::OpenGeodeModelException::test( throws( [&disconnected] {
            std::ignore = geode::convert_curve_into_wire(
                *disconnected, absl::Span< const double >{} );
        } ),
            "A disconnected curve should be rejected" );

        // closed curve
        auto closed = geode::EdgedCurve3D::create();
        auto closed_builder = geode::EdgedCurveBuilder3D::create( *closed );
        for( const auto vertex : geode::Range{ 3 } )
        {
            closed_builder->create_point(
                geode::Point3D{ { static_cast< double >( vertex ), 0., 0. } } );
        }
        closed_builder->create_edge( 0, 1 );
        closed_builder->create_edge( 1, 2 );
        closed_builder->create_edge( 2, 0 );
        geode::OpenGeodeModelException::test( throws( [&closed] {
            std::ignore = geode::convert_curve_into_wire(
                *closed, absl::Span< const double >{} );
        } ),
            "A closed curve should be rejected" );
    }

    // Measured depths of the vertices of polyline(), longer than the 3D
    // length as on a curved hole
    constexpr std::array< double, 5 > MEASURED_DEPTHS{ 10., 14., 20., 35.,
        40. };

    // Same chain as create_curve(), but the curve vertices 1 and 2 are
    // swapped so that vertex indices differ from chain positions.
    std::unique_ptr< geode::EdgedCurve3D > create_swapped_curve()
    {
        auto curve = geode::EdgedCurve3D::create();
        auto builder = geode::EdgedCurveBuilder3D::create( *curve );
        for( const auto vertex : { 0, 2, 1, 3, 4 } )
        {
            builder->create_point( polyline()[vertex] );
        }
        builder->create_edge( 0, 2 );
        builder->create_edge( 2, 1 );
        builder->create_edge( 1, 3 );
        builder->create_edge( 3, 4 );
        return curve;
    }

    void check_trajectory_point(
        const geode::Wire& wire, double abscissa, const geode::Point3D& answer )
    {
        geode::OpenGeodeModelException::test(
            geode::wire_trajectory_point( wire, abscissa )
                .inexact_equal( answer ),
            "Wrong trajectory point at abscissa ", abscissa );
    }

    void test_vertex_abscissas()
    {
        const auto curve = create_curve();
        // split at 17: middle of edge (1, 2) in measured depth
        const std::array< double, 1 > corner_abscissas{ 17. };
        const auto wire = geode::convert_curve_into_wire(
            *curve, corner_abscissas, MEASURED_DEPTHS );
        geode::OpenGeodeModelException::test(
            wire.nb_corners() == 3 && wire.nb_lines() == 2,
            "Wrong number of components with vertex abscissas" );
        check_topology( wire, 6 );
        const auto lines = sorted_lines( wire );
        const geode::Point3D middle{ { 3., 2., 0. } };
        check_vertex( lines[0]->mesh(), 0, 10., polyline()[0], 0., 100 );
        check_vertex( lines[0]->mesh(), 1, 14., polyline()[1], 10., 101 );
        check_vertex( lines[0]->mesh(), 2, 17., middle, 15., -1 );
        check_vertex( lines[1]->mesh(), 0, 17., middle, 15., -1 );
        for( const auto vertex : geode::Range{ 2, 5 } )
        {
            check_vertex( lines[1]->mesh(), vertex - 1, MEASURED_DEPTHS[vertex],
                polyline()[vertex], 10. * vertex,
                100 + static_cast< int >( vertex ) );
        }
        const auto corners = sorted_corners( wire );
        check_vertex( corners[1]->mesh(), 0, 17., middle, 15., -1 );

        check_trajectory_point( wire, 17., middle );
        check_trajectory_point( wire, 10., polyline()[0] );
        check_trajectory_point( wire, 40., polyline()[4] );
        check_trajectory_point(
            wire, 37.5, geode::Point3D{ { 4.5, 4., 12. } } );
        check_trajectory_point( wire, 27.5, geode::Point3D{ { 3., 4., 6. } } );

        const std::array< geode::index_t, 1 > corner_vertices{ 2 };
        const auto by_vertex = geode::convert_curve_into_wire(
            *curve, corner_vertices, MEASURED_DEPTHS );
        const auto vertex_corners = sorted_corners( by_vertex );
        geode::OpenGeodeModelException::test( vertex_corners.size() == 3,
            "Wrong number of Corners with vertex abscissas" );
        check_vertex(
            vertex_corners[1]->mesh(), 0, 20., polyline()[2], 20., 102 );

        // vertex abscissas are indexed by curve vertex, not by chain position
        const auto swapped = create_swapped_curve();
        const std::array< double, 5 > swapped_depths{ 10., 20., 14., 35., 40. };
        const auto swapped_wire = geode::convert_curve_into_wire(
            *swapped, corner_abscissas, swapped_depths );
        check_trajectory_point( swapped_wire, 17., middle );
        check_trajectory_point( swapped_wire, 14., polyline()[1] );
    }

    void test_vertex_abscissas_errors()
    {
        const auto curve = create_curve();
        const std::array< double, 4 > wrong_size{ 0., 1., 2., 3. };
        geode::OpenGeodeModelException::test( throws( [&curve, &wrong_size] {
            std::ignore = geode::convert_curve_into_wire(
                *curve, absl::Span< const double >{}, wrong_size );
        } ),
            "Vertex abscissas of a wrong size should be rejected" );
        const std::array< double, 5 > not_increasing{ 10., 14., 14., 35., 40. };
        geode::OpenGeodeModelException::test(
            throws( [&curve, &not_increasing] {
                std::ignore = geode::convert_curve_into_wire(
                    *curve, absl::Span< const double >{}, not_increasing );
            } ),
            "Non-increasing vertex abscissas should be rejected" );
        const std::array< double, 5 > decreasing{ 40., 35., 20., 14., 10. };
        geode::OpenGeodeModelException::test( throws( [&curve, &decreasing] {
            std::ignore = geode::convert_curve_into_wire(
                *curve, absl::Span< const geode::index_t >{}, decreasing );
        } ),
            "Decreasing vertex abscissas should be rejected" );
        const std::array< double, 1 > before_start{ 5. };
        geode::OpenGeodeModelException::test( throws( [&curve, &before_start] {
            std::ignore = geode::convert_curve_into_wire(
                *curve, before_start, MEASURED_DEPTHS );
        } ),
            "A Corner abscissa before the first vertex abscissa should be "
            "rejected" );

        const auto wire = geode::convert_curve_into_wire(
            *curve, absl::Span< const double >{}, MEASURED_DEPTHS );
        geode::OpenGeodeModelException::test( throws( [&wire] {
            std::ignore = geode::wire_trajectory_point( wire, 9. );
        } ),
            "An abscissa before the Wire should be rejected" );
        geode::OpenGeodeModelException::test( throws( [&wire] {
            std::ignore = geode::wire_trajectory_point( wire, 41. );
        } ),
            "An abscissa after the Wire should be rejected" );
    }

    void test_wire_clone_keeps_trajectory()
    {
        const auto curve = create_curve();
        const std::array< double, 1 > corner_abscissas{ 17. };
        const auto wire = geode::convert_curve_into_wire(
            *curve, corner_abscissas, MEASURED_DEPTHS );
        const auto clone = wire.clone();
        check_topology( clone, 6 );
        const auto lines = sorted_lines( clone );
        const geode::Point3D middle{ { 3., 2., 0. } };
        check_vertex( lines[0]->mesh(), 2, 17., middle, 15., -1 );
        check_vertex( lines[1]->mesh(), 0, 17., middle, 15., -1 );
        check_vertex(
            sorted_corners( clone )[1]->mesh(), 0, 17., middle, 15., -1 );
        check_trajectory_point( clone, 17., middle );
        check_trajectory_point(
            clone, 37.5, geode::Point3D{ { 4.5, 4., 12. } } );
        check_trajectory_point( clone, 27.5, geode::Point3D{ { 3., 4., 6. } } );
    }

    void test_trajectory_point_polyline_length()
    {
        const auto curve = create_curve();
        const auto wire = geode::convert_curve_into_wire(
            *curve, absl::Span< const double >{} );
        check_trajectory_point( wire, 5., geode::Point3D{ { 3., 2., 0. } } );
        check_trajectory_point( wire, 22., polyline()[4] );
    }
} // namespace

void test()
{
    geode::OpenGeodeModelLibrary::initialize();
    test_corner_vertices();
    test_corner_abscissas();
    test_several_abscissas_in_one_edge();
    test_errors();
    test_vertex_abscissas();
    test_vertex_abscissas_errors();
    test_trajectory_point_polyline_length();
    test_wire_clone_keeps_trajectory();
}

OPENGEODE_TEST( "convert-to-wire" )
