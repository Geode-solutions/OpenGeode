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
#include <string>

#include <absl/container/flat_hash_set.h>
#include <absl/strings/str_cat.h>

#include <geode/basic/assert.hpp>
#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/detail/count_range_elements.hpp>
#include <geode/basic/range.hpp>
#include <geode/basic/uuid.hpp>

#include <geode/geometry/bounding_box.hpp>
#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/geode/geode_edged_curve.hpp>
#include <geode/mesh/core/geode/geode_point_set.hpp>
#include <geode/mesh/core/point_set.hpp>

#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/corner_collection.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/line_collection.hpp>
#include <geode/model/mixin/core/model_boundary.hpp>
#include <geode/model/representation/builder/wire_builder.hpp>
#include <geode/model/representation/core/detail/clone.hpp>
#include <geode/model/representation/core/wire.hpp>
#include <geode/model/representation/io/wire_input.hpp>
#include <geode/model/representation/io/wire_output.hpp>

#include <geode/tests/common.hpp>

namespace
{
    constexpr geode::index_t NB_CORNERS{ 3 };
    constexpr geode::index_t NB_LINES{ 2 };

    struct WireUuids
    {
        std::array< geode::uuid, NB_CORNERS > corners;
        std::array< geode::uuid, NB_LINES > lines;
        std::array< geode::uuid, 2 > model_boundaries;
        std::array< geode::uuid, 2 > corner_collections;
        std::array< geode::uuid, 2 > line_collections;
    };

    WireUuids add_components(
        const geode::Wire& wire, geode::WireBuilder& builder )
    {
        WireUuids uuids;
        for( const auto corner : geode::Range{ NB_CORNERS } )
        {
            uuids.corners[corner] = builder.add_corner();
        }
        const auto& temp_corner = wire.corner( builder.add_corner(
            geode::OpenGeodePointSet1D::impl_name_static() ) );
        builder.remove_corner( temp_corner );
        for( const auto line : geode::Range{ NB_LINES } )
        {
            uuids.lines[line] = builder.add_line();
        }
        const auto& temp_line = wire.line( builder.add_line(
            geode::OpenGeodeEdgedCurve1D::impl_name_static() ) );
        builder.remove_line( temp_line );
        for( const auto idx : geode::Range{ 2 } )
        {
            uuids.model_boundaries[idx] = builder.add_model_boundary();
            builder.set_model_boundary_name(
                wire.model_boundary( uuids.model_boundaries[idx] ),
                absl::StrCat( "boundary", idx + 1 ) );
            uuids.corner_collections[idx] = builder.add_corner_collection();
            builder.set_corner_collection_name(
                wire.corner_collection( uuids.corner_collections[idx] ),
                absl::StrCat( "collection", idx + 1 ) );
            uuids.line_collections[idx] = builder.add_line_collection();
            builder.set_line_collection_name(
                wire.line_collection( uuids.line_collections[idx] ),
                absl::StrCat( "collection", idx + 1 ) );
        }
        const auto& temp_boundary =
            wire.model_boundary( builder.add_model_boundary() );
        builder.remove_model_boundary( temp_boundary );
        const auto& temp_corner_collection =
            wire.corner_collection( builder.add_corner_collection() );
        builder.remove_corner_collection( temp_corner_collection );
        const auto& temp_line_collection =
            wire.line_collection( builder.add_line_collection() );
        builder.remove_line_collection( temp_line_collection );

        geode::OpenGeodeModelException::test(
            wire.nb_corners() == NB_CORNERS, "Wire should have 3 corners" );
        geode::OpenGeodeModelException::test(
            geode::detail::count_range_elements( wire.corners() ) == NB_CORNERS,
            "Wire should have 3 corners" );
        geode::OpenGeodeModelException::test(
            wire.nb_lines() == NB_LINES, "Wire should have 2 lines" );
        geode::OpenGeodeModelException::test(
            geode::detail::count_range_elements( wire.lines() ) == NB_LINES,
            "Wire should have 2 lines" );
        geode::OpenGeodeModelException::test(
            wire.nb_model_boundaries() == 2, "Wire should have 2 boundaries" );
        geode::OpenGeodeModelException::test( wire.nb_corner_collections() == 2,
            "Wire should have 2 corner collections" );
        geode::OpenGeodeModelException::test( wire.nb_line_collections() == 2,
            "Wire should have 2 line collections" );
        geode::OpenGeodeModelException::test(
            wire.model_boundary( uuids.model_boundaries[0] ).name()
                == "boundary1",
            "Wrong ModelBoundary name" );
        geode::OpenGeodeModelException::test(
            wire.corner_collection( uuids.corner_collections[1] ).name()
                == "collection2",
            "Wrong CornerCollection name" );
        geode::OpenGeodeModelException::test(
            wire.line_collection( uuids.line_collections[1] ).name()
                == "collection2",
            "Wrong LineCollection name" );
        return uuids;
    }

    void test_registry( const geode::Wire& wire )
    {
        const auto& mesh_registry = wire.mesh_components();
        geode::OpenGeodeModelException::test(
            mesh_registry.size() == 2, "Wrong mesh registry size" );
        geode::OpenGeodeModelException::test(
            mesh_registry.at( geode::Corner1D::component_type_static() ).size()
                == NB_CORNERS,
            "Wrong Corner registry entry" );
        geode::OpenGeodeModelException::test(
            mesh_registry.at( geode::Line1D::component_type_static() ).size()
                == NB_LINES,
            "Wrong Line registry entry" );
        geode::OpenGeodeModelException::test(
            wire.collection_components().size() == 3,
            "Wrong collection registry size" );
    }

    // The Wire is c0 --l0-- c1 --l1-- c2, with curvilinear abscissa
    // 0, 5 and 12
    void set_geometry( const geode::Wire& wire,
        geode::WireBuilder& builder,
        const WireUuids& uuids )
    {
        const std::array< double, NB_CORNERS > abscissa{ 0., 5., 12. };
        for( const auto corner : geode::Range{ NB_CORNERS } )
        {
            builder.corner_mesh_builder( wire.corner( uuids.corners[corner] ) )
                ->create_point( geode::Point1D{ { abscissa[corner] } } );
        }
        for( const auto line : geode::Range{ NB_LINES } )
        {
            auto line_builder =
                builder.line_mesh_builder( wire.line( uuids.lines[line] ) );
            line_builder->create_point( geode::Point1D{ { abscissa[line] } } );
            line_builder->create_point(
                geode::Point1D{ { abscissa[line + 1] } } );
            line_builder->create_edge( 0, 1 );
        }
        builder.create_unique_vertices( NB_CORNERS );
        for( const auto corner : geode::Range{ NB_CORNERS } )
        {
            builder.set_unique_vertex(
                { wire.corner( uuids.corners[corner] ).component_id(), 0 },
                corner );
        }
        for( const auto line : geode::Range{ NB_LINES } )
        {
            builder.set_unique_vertex(
                { wire.line( uuids.lines[line] ).component_id(), 0 }, line );
            builder.set_unique_vertex(
                { wire.line( uuids.lines[line] ).component_id(), 1 },
                line + 1 );
        }
    }

    void add_relations( const geode::Wire& wire,
        geode::WireBuilder& builder,
        const WireUuids& uuids )
    {
        for( const auto line : geode::Range{ NB_LINES } )
        {
            builder.add_corner_line_boundary_relationship(
                wire.corner( uuids.corners[line] ),
                wire.line( uuids.lines[line] ) );
            builder.add_corner_line_boundary_relationship(
                wire.corner( uuids.corners[line + 1] ),
                wire.line( uuids.lines[line] ) );
        }
        builder.add_corner_in_model_boundary( wire.corner( uuids.corners[0] ),
            wire.model_boundary( uuids.model_boundaries[0] ) );
        builder.add_corner_in_model_boundary(
            wire.corner( uuids.corners[NB_CORNERS - 1] ),
            wire.model_boundary( uuids.model_boundaries[1] ) );
        builder.add_corner_in_corner_collection(
            wire.corner( uuids.corners[0] ),
            wire.corner_collection( uuids.corner_collections[0] ) );
        builder.add_corner_in_corner_collection(
            wire.corner( uuids.corners[2] ),
            wire.corner_collection( uuids.corner_collections[0] ) );
        builder.add_corner_in_corner_collection(
            wire.corner( uuids.corners[1] ),
            wire.corner_collection( uuids.corner_collections[1] ) );
        builder.add_line_in_line_collection( wire.line( uuids.lines[0] ),
            wire.line_collection( uuids.line_collections[0] ) );
        builder.add_line_in_line_collection( wire.line( uuids.lines[1] ),
            wire.line_collection( uuids.line_collections[0] ) );
    }

    void test_ranges( const geode::Wire& wire, const WireUuids& uuids )
    {
        const auto& line0 = wire.line( uuids.lines[0] );
        const auto& line1 = wire.line( uuids.lines[1] );
        const auto& middle = wire.corner( uuids.corners[1] );

        geode::index_t nb_boundaries{ 0 };
        for( const auto& boundary : wire.boundaries( line0 ) )
        {
            geode::OpenGeodeModelException::test(
                boundary.id() == uuids.corners[0]
                    || boundary.id() == uuids.corners[1],
                "Wrong boundary Corner of the first Line" );
            nb_boundaries++;
        }
        geode::OpenGeodeModelException::test(
            nb_boundaries == 2, "The first Line should have 2 boundaries" );
        geode::OpenGeodeModelException::test(
            wire.nb_boundaries( line1.id() ) == 2,
            "The second Line should have 2 boundaries" );

        geode::OpenGeodeModelException::test(
            geode::detail::count_range_elements( wire.incidences( middle ) )
                == 2,
            "The middle Corner should be incident to 2 Lines" );
        geode::OpenGeodeModelException::test(
            wire.nb_incidences( uuids.corners[0] ) == 1,
            "The first Corner should be incident to 1 Line" );
        for( const auto& line :
            wire.incidences( wire.corner( uuids.corners[2] ) ) )
        {
            geode::OpenGeodeModelException::test( line.id() == uuids.lines[1],
                "The last Corner should be incident to the last Line" );
        }

        geode::OpenGeodeModelException::test(
            wire.is_boundary( middle, line0 )
                && wire.is_boundary( middle, line1 ),
            "The middle Corner should be boundary of both Lines" );
        geode::OpenGeodeModelException::test(
            !wire.is_boundary( wire.corner( uuids.corners[0] ), line1 ),
            "The first Corner should not be boundary of the last Line" );

        // model boundaries: the end Corners of the chain
        const std::array< geode::uuid, 2 > boundary_corners{ uuids.corners[0],
            uuids.corners[NB_CORNERS - 1] };
        for( const auto boundary_id : geode::Range{ 2 } )
        {
            const auto& boundary =
                wire.model_boundary( uuids.model_boundaries[boundary_id] );
            geode::index_t nb_items{ 0 };
            for( const auto& item : wire.model_boundary_items( boundary ) )
            {
                geode::OpenGeodeModelException::test(
                    item.id() == boundary_corners[boundary_id],
                    "Wrong ModelBoundary item" );
                geode::OpenGeodeModelException::test(
                    wire.is_model_boundary_item( item, boundary ),
                    "Corner should be a ModelBoundary item" );
                nb_items++;
            }
            geode::OpenGeodeModelException::test(
                nb_items == 1, "ModelBoundary should have 1 Corner" );
        }
        geode::OpenGeodeModelException::test(
            !wire.is_model_boundary_item(
                middle, wire.model_boundary( uuids.model_boundaries[0] ) ),
            "The middle Corner should not be in the first ModelBoundary" );
        geode::OpenGeodeModelException::test(
            wire.nb_collections( uuids.corners[0] ) == 2,
            "Corner 0 should be in a ModelBoundary and a CornerCollection" );
        geode::OpenGeodeModelException::test(
            wire.nb_collections( uuids.lines[0] ) == 1,
            "Line 0 should only be in a LineCollection" );

        // corner collections
        const auto& collection0 =
            wire.corner_collection( uuids.corner_collections[0] );
        geode::OpenGeodeModelException::test(
            geode::detail::count_range_elements(
                wire.corner_collection_items( collection0 ) )
                == 2,
            "CornerCollection 0 should have 2 Corners" );
        geode::OpenGeodeModelException::test(
            wire.is_corner_collection_item(
                wire.corner( uuids.corners[2] ), collection0 )
                && !wire.is_corner_collection_item( middle, collection0 ),
            "Wrong CornerCollection items" );
        geode::OpenGeodeModelException::test(
            geode::detail::count_range_elements( wire.corner_collection_items(
                wire.corner_collection( uuids.corner_collections[1] ) ) )
                == 1,
            "CornerCollection 1 should have 1 Corner" );

        // line collections
        const auto& line_collection =
            wire.line_collection( uuids.line_collections[0] );
        geode::OpenGeodeModelException::test(
            geode::detail::count_range_elements(
                wire.line_collection_items( line_collection ) )
                == 2,
            "LineCollection 0 should have 2 Lines" );
        geode::OpenGeodeModelException::test(
            wire.is_line_collection_item( line0, line_collection ),
            "Line 0 should be in LineCollection 0" );
        geode::OpenGeodeModelException::test(
            geode::detail::count_range_elements( wire.line_collection_items(
                wire.line_collection( uuids.line_collections[1] ) ) )
                == 0,
            "LineCollection 1 should be empty" );
    }

    void test_internal_corners()
    {
        geode::Wire wire;
        geode::WireBuilder builder{ wire };
        const auto& corner = wire.corner( builder.add_corner() );
        const auto& line = wire.line( builder.add_line() );
        builder.add_corner_line_internal_relationship( corner, line );
        geode::OpenGeodeModelException::test(
            wire.is_internal( corner, line ), "Corner should be internal" );
        geode::OpenGeodeModelException::test(
            wire.nb_internal_corners( line ) == 1,
            "Line should have 1 internal Corner" );
        for( const auto& internal : wire.internal_corners( line ) )
        {
            geode::OpenGeodeModelException::test(
                internal.id() == corner.id(), "Wrong internal Corner" );
        }
        geode::OpenGeodeModelException::test(
            wire.nb_embedding_lines( corner ) == 1,
            "Corner should be embedded in 1 Line" );
        for( const auto& embedding : wire.embedding_lines( corner ) )
        {
            geode::OpenGeodeModelException::test(
                embedding.id() == line.id(), "Wrong embedding Line" );
        }
    }

    void test_component( const geode::Wire& wire, const WireUuids& uuids )
    {
        geode::OpenGeodeModelException::test(
            wire.component( uuids.corners[0] ).id() == uuids.corners[0],
            "Wrong Corner returned by component()" );
        geode::OpenGeodeModelException::test(
            wire.component( uuids.lines[1] ).id() == uuids.lines[1],
            "Wrong Line returned by component()" );
        geode::OpenGeodeModelException::test(
            wire.component( uuids.model_boundaries[0] ).id()
                == uuids.model_boundaries[0],
            "Wrong ModelBoundary returned by component()" );
        geode::OpenGeodeModelException::test(
            wire.component( uuids.line_collections[0] ).id()
                == uuids.line_collections[0],
            "Wrong LineCollection returned by component()" );
    }

    void test_bounding_box( const geode::Wire& wire )
    {
        const auto box = wire.bounding_box();
        geode::OpenGeodeModelException::test(
            box.min() == geode::Point1D{ { 0. } }
                && box.max() == geode::Point1D{ { 12. } },
            "Wrong Wire bounding box: ", box.string() );
        geode::Wire empty;
        bool raised{ false };
        try
        {
            geode_unused( empty.bounding_box() );
        }
        catch( const geode::OpenGeodeException& )
        {
            raised = true;
        }
        geode::OpenGeodeModelException::test(
            raised, "Empty Wire bounding box should raise" );
    }

    void test_active_bounding_box()
    {
        geode::Wire wire;
        geode::WireBuilder builder{ wire };
        const auto& corner = wire.corner( builder.add_corner() );
        builder.corner_mesh_builder( corner )->create_point(
            geode::Point1D{ { -5. } } );
        const auto& line = wire.line( builder.add_line() );
        builder.line_mesh_builder( line )->create_point(
            geode::Point1D{ { 2. } } );
        builder.set_corner_active( corner, false );
        const auto box = wire.active_components_bounding_box();
        geode::OpenGeodeModelException::test(
            box.min() == geode::Point1D{ { 2. } }
                && box.max() == geode::Point1D{ { 2. } },
            "Wrong Wire active components bounding box: ", box.string() );
    }

    void test_set_point( const geode::Wire& wire,
        geode::WireBuilder& builder,
        const WireUuids& uuids )
    {
        builder.set_point( 1, geode::Point1D{ { 6. } } );
        geode::OpenGeodeModelException::test(
            wire.corner( uuids.corners[1] ).mesh().point( 0 )
                    == geode::Point1D{ { 6. } }
                && wire.line( uuids.lines[0] ).mesh().point( 1 )
                       == geode::Point1D{ { 6. } }
                && wire.line( uuids.lines[1] ).mesh().point( 0 )
                       == geode::Point1D{ { 6. } },
            "set_point should move all the meshes vertices sharing the unique "
            "vertex" );
        builder.set_point( 1, geode::Point1D{ { 5. } } );
    }

    template < typename Items >
    void test_items( const geode::BijectiveMapping< geode::uuid >& item_mapping,
        const Items& items,
        const Items& other_items,
        const std::string& message )
    {
        absl::flat_hash_set< geode::uuid > expected;
        for( const auto& item : items )
        {
            expected.insert( item_mapping.in2out( item.id() ) );
        }
        geode::index_t nb_other{ 0 };
        for( const auto& item : other_items )
        {
            geode::OpenGeodeModelException::test(
                expected.contains( item.id() ), message );
            nb_other++;
        }
        geode::OpenGeodeModelException::test(
            nb_other == expected.size(), message );
    }

    void test_structure( const geode::Wire& wire,
        const geode::Wire& other,
        const geode::ModelCopyMapping& mappings )
    {
        const auto& corner_map =
            mappings.at( geode::Corner1D::component_type_static() );
        const auto& line_map =
            mappings.at( geode::Line1D::component_type_static() );
        for( const auto& corner : wire.corners() )
        {
            const auto& new_corner =
                other.corner( corner_map.in2out( corner.id() ) );
            geode::OpenGeodeModelException::test(
                wire.nb_incidences( corner.id() )
                    == other.nb_incidences( new_corner.id() ),
                "Corner incidences differ" );
            geode::OpenGeodeModelException::test(
                wire.nb_collections( corner.id() )
                    == other.nb_collections( new_corner.id() ),
                "Corner collections differ" );
            for( const auto& line : wire.lines() )
            {
                const auto& new_line =
                    other.line( line_map.in2out( line.id() ) );
                geode::OpenGeodeModelException::test(
                    wire.is_boundary( corner, line )
                        == other.is_boundary( new_corner, new_line ),
                    "Corner/Line boundary relation differs" );
            }
        }
        for( const auto& line : wire.lines() )
        {
            geode::OpenGeodeModelException::test(
                wire.nb_collections( line.id() )
                    == other.nb_collections( line_map.in2out( line.id() ) ),
                "Line collections differ" );
        }
        for( const auto& boundary : wire.model_boundaries() )
        {
            const auto& new_boundary = other.model_boundary(
                mappings.at( geode::ModelBoundary1D::component_type_static() )
                    .in2out( boundary.id() ) );
            geode::OpenGeodeModelException::test(
                boundary.name() == new_boundary.name(),
                "ModelBoundary names differ" );
            test_items( corner_map, wire.model_boundary_items( boundary ),
                other.model_boundary_items( new_boundary ),
                "ModelBoundary items differ" );
        }
        for( const auto& collection : wire.corner_collections() )
        {
            const auto& new_collection = other.corner_collection( mappings
                    .at( geode::CornerCollection1D::component_type_static() )
                    .in2out( collection.id() ) );
            geode::OpenGeodeModelException::test(
                collection.name() == new_collection.name(),
                "CornerCollection names differ" );
            test_items( corner_map, wire.corner_collection_items( collection ),
                other.corner_collection_items( new_collection ),
                "CornerCollection items differ" );
        }
        for( const auto& collection : wire.line_collections() )
        {
            const auto& new_collection = other.line_collection(
                mappings.at( geode::LineCollection1D::component_type_static() )
                    .in2out( collection.id() ) );
            geode::OpenGeodeModelException::test(
                collection.name() == new_collection.name(),
                "LineCollection names differ" );
            test_items( line_map, wire.line_collection_items( collection ),
                other.line_collection_items( new_collection ),
                "LineCollection items differ" );
        }
    }

    void test_equal( const geode::Wire& wire, const geode::Wire& other )
    {
        geode::OpenGeodeModelException::test(
            wire.nb_corners() == other.nb_corners()
                && wire.nb_lines() == other.nb_lines()
                && wire.nb_model_boundaries() == other.nb_model_boundaries()
                && wire.nb_corner_collections() == other.nb_corner_collections()
                && wire.nb_line_collections() == other.nb_line_collections()
                && wire.nb_unique_vertices() == other.nb_unique_vertices(),
            "Wires should have the same number of components" );
        for( const auto& corner : wire.corners() )
        {
            const auto& other_corner = other.corner( corner.id() );
            geode::OpenGeodeModelException::test(
                corner.mesh().point( 0 ) == other_corner.mesh().point( 0 ),
                "Corner geometry differs" );
            geode::OpenGeodeModelException::test(
                wire.nb_incidences( corner.id() )
                    == other.nb_incidences( corner.id() ),
                "Corner incidences differ" );
        }
        for( const auto& line : wire.lines() )
        {
            const auto& other_line = other.line( line.id() );
            geode::OpenGeodeModelException::test(
                line.mesh().nb_vertices() == other_line.mesh().nb_vertices()
                    && line.mesh().nb_edges() == other_line.mesh().nb_edges(),
                "Line mesh differs" );
            geode::OpenGeodeModelException::test(
                wire.nb_boundaries( line.id() )
                    == other.nb_boundaries( line.id() ),
                "Line boundaries differ" );
            geode::OpenGeodeModelException::test(
                wire.nb_collections( line.id() )
                    == other.nb_collections( line.id() ),
                "Line collections differ" );
            for( const auto vertex : geode::Range{ line.mesh().nb_vertices() } )
            {
                const geode::ComponentMeshVertex cmv{ line.component_id(),
                    vertex };
                geode::OpenGeodeModelException::test(
                    wire.unique_vertex( cmv ) == other.unique_vertex( cmv ),
                    "Line unique vertices differ" );
            }
        }
    }

    constexpr auto CRS_NAME = "trajectory";

    geode::Point3D trajectory_point( geode::index_t vertex )
    {
        const auto value = static_cast< double >( vertex );
        return geode::Point3D{ { 1. + value, 2. * value, -3. * value } };
    }

    // Add a 3D "trajectory" CRS to the first Line of the Wire
    void add_trajectory( const geode::Wire& wire,
        geode::WireBuilder& builder,
        const WireUuids& uuids )
    {
        const auto& line = wire.line( uuids.lines[0] );
        auto line_builder = builder.line_mesh_builder( line );
        auto crs_builder =
            line_builder->coordinate_reference_system_manager_builder3D();
        crs_builder.register_coordinate_reference_system( CRS_NAME,
            std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
                line.mesh().vertex_attribute_manager(), CRS_NAME ) );
        auto& crs = crs_builder.coordinate_reference_system( CRS_NAME );
        for( const auto vertex : geode::Range{ line.mesh().nb_vertices() } )
        {
            crs.set_point( vertex, trajectory_point( vertex ) );
        }
        crs_builder.set_active_coordinate_reference_system( CRS_NAME );
    }

    void test_io_equal( const geode::Wire& wire,
        const geode::Wire& other,
        const WireUuids& uuids )
    {
        test_equal( wire, other );
        geode::OpenGeodeModelException::test(
            wire.id() == other.id(), "Wire identifier should be kept" );
        for( const auto corner : geode::Range{ NB_CORNERS } )
        {
            geode::OpenGeodeModelException::test(
                other.corner( uuids.corners[corner] ).mesh().point( 0 )
                    == wire.corner( uuids.corners[corner] ).mesh().point( 0 ),
                "Corner point lost in the roundtrip" );
        }
        for( const auto line : geode::Range{ NB_LINES } )
        {
            const auto& other_line = other.line( uuids.lines[line] );
            geode::OpenGeodeModelException::test(
                other_line.mesh().nb_edges() == 1
                    && other_line.mesh().point( 0 )
                           == geode::Point1D{ { wire.line( uuids.lines[line] )
                                   .mesh()
                                   .point( 0 )
                                   .value( 0 ) } },
                "Line mesh lost in the roundtrip" );
            geode::OpenGeodeModelException::test(
                other.is_boundary(
                    other.corner( uuids.corners[line] ), other_line )
                    && other.is_boundary(
                        other.corner( uuids.corners[line + 1] ), other_line ),
                "Line boundaries lost in the roundtrip" );
        }
        for( const auto idx : geode::Range{ 2 } )
        {
            const auto& boundary =
                other.model_boundary( uuids.model_boundaries[idx] );
            geode::OpenGeodeModelException::test(
                boundary.name() == absl::StrCat( "boundary", idx + 1 ),
                "ModelBoundary name lost in the roundtrip" );
            geode::OpenGeodeModelException::test(
                other.is_model_boundary_item(
                    other.corner( uuids.corners[idx * ( NB_CORNERS - 1 )] ),
                    boundary ),
                "ModelBoundary item lost in the roundtrip" );
            geode::OpenGeodeModelException::test(
                other.corner_collection( uuids.corner_collections[idx] ).name()
                    == absl::StrCat( "collection", idx + 1 ),
                "CornerCollection name lost in the roundtrip" );
            geode::OpenGeodeModelException::test(
                other.line_collection( uuids.line_collections[idx] ).name()
                    == absl::StrCat( "collection", idx + 1 ),
                "LineCollection name lost in the roundtrip" );
        }
        const auto& corner_collection =
            other.corner_collection( uuids.corner_collections[0] );
        geode::OpenGeodeModelException::test(
            geode::detail::count_range_elements(
                other.corner_collection_items( corner_collection ) )
                    == 2
                && other.is_corner_collection_item(
                    other.corner( uuids.corners[2] ), corner_collection )
                && !other.is_corner_collection_item(
                    other.corner( uuids.corners[1] ), corner_collection ),
            "CornerCollection items lost in the roundtrip" );
        const auto& line_collection =
            other.line_collection( uuids.line_collections[0] );
        geode::OpenGeodeModelException::test(
            geode::detail::count_range_elements(
                other.line_collection_items( line_collection ) )
                    == 2
                && other.is_line_collection_item(
                    other.line( uuids.lines[1] ), line_collection ),
            "LineCollection items lost in the roundtrip" );

        const auto& mesh = other.line( uuids.lines[0] ).mesh();
        const auto& manager = mesh.coordinate_reference_system_manager3D();
        geode::OpenGeodeModelException::test(
            manager.coordinate_reference_system_exists( CRS_NAME )
                && manager.active_coordinate_reference_system_name()
                       == CRS_NAME,
            "Extra 3D CRS lost in the roundtrip" );
        const auto& crs = manager.active_coordinate_reference_system();
        for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
        {
            geode::OpenGeodeModelException::test(
                crs.point( vertex ).inexact_equal( trajectory_point( vertex ) ),
                "Wrong 3D CRS point after the roundtrip" );
        }
        geode::OpenGeodeModelException::test(
            !other.line( uuids.lines[1] )
                .mesh()
                .coordinate_reference_system_manager3D()
                .coordinate_reference_system_exists( CRS_NAME ),
            "The second Line should not have a 3D CRS" );
    }

    void test_io( const geode::Wire& wire, const WireUuids& uuids )
    {
        geode::OpenGeodeModelException::test(
            geode::is_wire_saveable( wire, "wire.og_wire" )
                && !geode::is_wire_saveable( wire, "wire.og_brep" ),
            "Wire should be saveable only in og_wire" );
        const auto filename =
            absl::StrCat( "test_wire.", wire.native_extension() );
        geode::save_wire( wire, filename );
        geode::OpenGeodeModelException::test(
            geode::is_wire_loadable( filename ).value() == 1.,
            "Saved Wire should be loadable" );
        geode::OpenGeodeModelException::test(
            geode::wire_additional_files( filename ).mandatory_files.empty(),
            "Wire should not need additional files" );
        const auto reloaded =
            geode::load_one( geode::load_wire( filename ), filename );
        test_io_equal( wire, reloaded, uuids );

        const auto filename2 =
            absl::StrCat( "test_wire2.", wire.native_extension() );
        geode::save_wire( reloaded, filename2 );
        const auto reloaded2 =
            geode::load_one( geode::load_wire( filename2 ), filename2 );
        test_io_equal( wire, reloaded2, uuids );

        // wire.og_wire in tests/data was generated by this test
        const auto reference = absl::StrCat( geode::DATA_PATH, "wire.og_wire" );
        const auto loaded =
            geode::load_one( geode::load_wire( reference ), reference );
        geode::OpenGeodeModelException::test(
            loaded.nb_corners() == NB_CORNERS && loaded.nb_lines() == NB_LINES
                && loaded.nb_model_boundaries() == 2
                && loaded.nb_corner_collections() == 2
                && loaded.nb_line_collections() == 2,
            "Wrong components in the reference Wire file" );
        geode::OpenGeodeModelException::test(
            loaded.bounding_box().max() == geode::Point1D{ { 12. } },
            "Wrong geometry in the reference Wire file" );
        for( const auto& line : loaded.lines() )
        {
            geode::OpenGeodeModelException::test( line.mesh().nb_edges() == 1,
                "Wrong Line mesh in the reference Wire file" );
        }
        for( const auto& boundary : loaded.model_boundaries() )
        {
            for( const auto& corner : loaded.model_boundary_items( boundary ) )
            {
                geode::OpenGeodeModelException::test(
                    loaded.nb_incidences( corner.id() ) == 1,
                    "ModelBoundary items of the reference Wire file should be "
                    "its end Corners" );
            }
        }
    }

    void test_clone( const geode::Wire& wire )
    {
        const auto clone = wire.clone();
        test_equal( wire, clone );
        test_structure(
            wire, clone, geode::detail::wire_clone_mapping( wire ) );
        geode::OpenGeodeModelException::test(
            clone.id() == wire.id(), "Clone should keep the Wire identifier" );
    }

    void test_copy( const geode::Wire& wire )
    {
        geode::Wire copy;
        geode::WireBuilder builder{ copy };
        const auto mappings = builder.copy( wire );
        geode::OpenGeodeModelException::test(
            copy.nb_corners() == NB_CORNERS && copy.nb_lines() == NB_LINES,
            "Copy should have the same components" );
        for( const auto& line : wire.lines() )
        {
            const auto& new_line =
                copy.line( mappings.at( geode::Line1D::component_type_static() )
                        .in2out( line.id() ) );
            geode::OpenGeodeModelException::test(
                copy.nb_boundaries( new_line.id() ) == 2,
                "Copied Line should have 2 boundaries" );
        }
        test_structure( wire, copy, mappings );
        geode::OpenGeodeModelException::test(
            copy.nb_unique_vertices() == wire.nb_unique_vertices(),
            "Copy should have the same unique vertices" );

        const auto added_mappings = builder.copy_components( wire );
        builder.copy_relationships( added_mappings, wire );
        geode::OpenGeodeModelException::test(
            copy.nb_corners() == 2 * NB_CORNERS
                && copy.nb_lines() == 2 * NB_LINES
                && copy.nb_model_boundaries() == 4,
            "Wire should have twice the components after copy_components" );

        bool raised{ false };
        try
        {
            geode_unused( builder.copy( wire ) );
        }
        catch( const geode::OpenGeodeException& )
        {
            raised = true;
        }
        geode::OpenGeodeModelException::test(
            raised, "Copy in a non empty Wire should raise" );
    }

    void test_move( const geode::Wire& wire )
    {
        auto clone = wire.clone();
        geode::Wire moved{ std::move( clone ) };
        test_equal( wire, moved );
        geode::Wire assigned;
        assigned = std::move( moved );
        test_equal( wire, assigned );
    }

    void test()
    {
        geode::OpenGeodeModelLibrary::initialize();
        geode::Wire wire;
        geode::WireBuilder builder{ wire };
        geode::OpenGeodeModelException::test(
            geode::Wire::dim == 1 && wire.native_extension() == "og_wire",
            "Wrong Wire dimension or native extension" );

        test_internal_corners();
        test_active_bounding_box();

        const auto uuids = add_components( wire, builder );
        test_registry( wire );
        set_geometry( wire, builder, uuids );
        add_relations( wire, builder, uuids );
        test_ranges( wire, uuids );
        test_component( wire, uuids );
        test_bounding_box( wire );
        test_set_point( wire, builder, uuids );
        add_trajectory( wire, builder, uuids );
        test_io( wire, uuids );
        test_clone( wire );
        test_copy( wire );
        test_move( wire );
    }
} // namespace

OPENGEODE_TEST( "wire" )
