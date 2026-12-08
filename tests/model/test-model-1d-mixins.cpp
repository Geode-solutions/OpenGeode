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

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/point_set.hpp>

#include <geode/model/common.hpp>
#include <geode/model/mixin/builder/corners_builder.hpp>
#include <geode/model/mixin/builder/lines_builder.hpp>
#include <geode/model/mixin/builder/topology_builder.hpp>
#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/corners.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/lines.hpp>
#include <geode/model/mixin/core/topology.hpp>
#include <geode/model/mixin/core/vertex_identifier.hpp>

#include <geode/tests/common.hpp>

class Provider1D : public geode::Topology,
                   public geode::Corners1D,
                   public geode::Lines1D
{
};

class Provider1DBuilder : public geode::TopologyBuilder,
                          public geode::CornersBuilder1D,
                          public geode::LinesBuilder1D
{
public:
    explicit Provider1DBuilder( Provider1D& provider )
        : geode::TopologyBuilder( provider ),
          geode::CornersBuilder1D( provider ),
          geode::LinesBuilder1D( provider ),
          provider_( provider )
    {
    }

    const geode::uuid& add_corner()
    {
        const auto& id = create_corner();
        register_mesh_component( provider_.corner( id ) );
        return id;
    }

    const geode::uuid& add_line()
    {
        const auto& id = create_line();
        register_mesh_component( provider_.line( id ) );
        return id;
    }

private:
    Provider1D& provider_;
};

void test()
{
    geode::OpenGeodeModelLibrary::initialize();
    Provider1D provider;
    Provider1DBuilder builder{ provider };

    const auto corner0 = builder.add_corner();
    const auto corner1 = builder.add_corner();
    const auto line_id = builder.add_line();
    geode::OpenGeodeModelException::test(
        provider.nb_corners() == 2 && provider.nb_lines() == 1,
        "Wrong number of 1D components" );

    builder.corner_mesh_builder( provider.corner( corner0 ) )
        ->create_point( geode::Point1D{ { 0. } } );
    builder.corner_mesh_builder( provider.corner( corner1 ) )
        ->create_point( geode::Point1D{ { 10. } } );
    auto line_builder = builder.line_mesh_builder( provider.line( line_id ) );
    line_builder->create_point( geode::Point1D{ { 0. } } );
    line_builder->create_point( geode::Point1D{ { 4. } } );
    line_builder->create_point( geode::Point1D{ { 10. } } );
    line_builder->create_edge( 0, 1 );
    line_builder->create_edge( 1, 2 );

    builder.create_unique_vertices( 3 );
    const auto& line = provider.line( line_id );
    builder.set_unique_vertex(
        { provider.corner( corner0 ).component_id(), 0 }, 0 );
    builder.set_unique_vertex(
        { provider.corner( corner1 ).component_id(), 0 }, 2 );
    builder.set_unique_vertex( { line.component_id(), 0 }, 0 );
    builder.set_unique_vertex( { line.component_id(), 1 }, 1 );
    builder.set_unique_vertex( { line.component_id(), 2 }, 2 );

    geode::OpenGeodeModelException::test(
        provider.nb_unique_vertices() == 3, "Wrong number of unique vertices" );
    geode::OpenGeodeModelException::test(
        provider.unique_vertex( { line.component_id(), 2 } )
            == provider.unique_vertex(
                { provider.corner( corner1 ).component_id(), 0 } ),
        "Line end and Corner should share their unique vertex" );
    geode::OpenGeodeModelException::test(
        provider.component_mesh_vertices( 0 ).size() == 2
            && provider.component_mesh_vertices( 1 ).size() == 1,
        "Wrong component mesh vertices" );
    geode::OpenGeodeModelException::test(
        provider.has_component_mesh_vertices(
            0, geode::Corner1D::component_type_static() )
            && provider.has_component_mesh_vertices(
                0, geode::Line1D::component_type_static() )
            && !provider.has_component_mesh_vertices(
                1, geode::Corner1D::component_type_static() ),
        "Wrong component types on unique vertices" );
}

OPENGEODE_TEST( "model-1d-mixins" )
