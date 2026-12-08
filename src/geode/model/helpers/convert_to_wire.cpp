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

#include <geode/model/helpers/convert_to_wire.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>

#include <absl/algorithm/container.h>
#include <absl/container/flat_hash_set.h>

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/range.hpp>

#include <geode/geometry/distance.hpp>
#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/builder/vertex_set_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/core/vertex_set.hpp>

#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/representation/builder/wire_builder.hpp>
#include <geode/model/representation/core/wire.hpp>

namespace
{
    constexpr auto TRAJECTORY_CRS_NAME = "trajectory";

    template < typename Mesh >
    [[nodiscard]] const geode::CoordinateReferenceSystem3D& trajectory_crs(
        const Mesh& mesh )
    {
        const auto& crs_manager = mesh.coordinate_reference_system_manager3D();
        geode::OpenGeodeModelException::check_exception(
            crs_manager.coordinate_reference_system_exists(
                TRAJECTORY_CRS_NAME ),
            nullptr, geode::OpenGeodeException::TYPE::data,
            "[wire_trajectory_point] The Wire component has no 3D CRS \"",
            TRAJECTORY_CRS_NAME, "\"" );
        return crs_manager.find_coordinate_reference_system(
            TRAJECTORY_CRS_NAME );
    }

    /*!
     * A vertex of the chain: either a vertex of the curve or a vertex
     * inserted in an edge of the chain.
     */
    struct ChainVertex
    {
        geode::Point3D point;
        double abscissa;
        // Position along the chain (in the vertices of the curve) of the
        // curve vertex, or NO_ID for an inserted vertex.
        geode::index_t position;
        // For an inserted vertex: interpolation coefficient between the
        // curve vertices at positions edge_start and edge_start + 1.
        double lambda;
        // For an inserted vertex: position of the curve vertex starting the
        // edge holding it (the edge ends at edge_start + 1).
        geode::index_t edge_start;
        bool is_corner;
    };

    class ChainConverter
    {
    public:
        explicit ChainConverter( const geode::EdgedCurve3D& curve )
            : curve_( curve )
        {
            order_vertices();
        }

        void set_vertex_abscissas( absl::Span< const double > vertex_abscissas )
        {
            geode::OpenGeodeModelException::check_exception(
                vertex_abscissas.size() == ordered_.size(), nullptr,
                geode::OpenGeodeException::TYPE::data,
                "[convert_curve_into_wire] ", vertex_abscissas.size(),
                " vertex abscissas given for ", ordered_.size(),
                " curve vertices" );
            for( const auto position : geode::Range{ ordered_.size() } )
            {
                const auto abscissa = vertex_abscissas[ordered_[position]];
                geode::OpenGeodeModelException::check_exception(
                    std::isfinite( abscissa )
                        && ( position == 0
                             || abscissa > abscissas_[position - 1] ),
                    nullptr, geode::OpenGeodeException::TYPE::data,
                    "[convert_curve_into_wire] The vertex abscissas do not "
                    "strictly increase along the chain at curve vertex ",
                    ordered_[position], " (abscissa ", abscissa, ")" );
                abscissas_[position] = abscissa;
            }
        }

        [[nodiscard]] geode::Wire convert_vertices(
            absl::Span< const geode::index_t > corner_vertices )
        {
            std::vector< double > requested;
            requested.reserve( corner_vertices.size() );
            for( const auto vertex : corner_vertices )
            {
                geode::OpenGeodeModelException::check_exception(
                    vertex < curve_.nb_vertices(), nullptr,
                    geode::OpenGeodeException::TYPE::data,
                    "[convert_curve_into_wire] Corner vertex ", vertex,
                    " does not exist in the curve" );
                requested.push_back( abscissas_[position_[vertex]] );
            }
            return convert_abscissas( requested );
        }

        [[nodiscard]] geode::Wire convert_abscissas(
            absl::Span< const double > corner_abscissas )
        {
            build_chain( corner_abscissas );
            return build_wire();
        }

    private:
        void order_vertices()
        {
            const auto nb_vertices = curve_.nb_vertices();
            geode::OpenGeodeModelException::check_exception(
                nb_vertices > 1 && curve_.nb_edges() == nb_vertices - 1,
                nullptr, geode::OpenGeodeException::TYPE::data,
                "[convert_curve_into_wire] The curve is not a linear chain" );
            auto start = geode::NO_ID;
            for( const auto vertex : geode::Range{ nb_vertices } )
            {
                const auto degree = curve_.edges_around_vertex( vertex ).size();
                geode::OpenGeodeModelException::check_exception(
                    degree > 0 && degree < 3, nullptr,
                    geode::OpenGeodeException::TYPE::data,
                    "[convert_curve_into_wire] The curve is not a linear "
                    "chain: vertex ",
                    vertex, " has ", degree, " edges" );
                if( degree == 1 && start == geode::NO_ID )
                {
                    start = vertex;
                }
            }
            geode::OpenGeodeModelException::check_exception(
                start != geode::NO_ID, nullptr,
                geode::OpenGeodeException::TYPE::data,
                "[convert_curve_into_wire] The curve is not a linear chain: "
                "it is closed" );
            position_.assign( nb_vertices, geode::NO_ID );
            ordered_.reserve( nb_vertices );
            abscissas_.reserve( nb_vertices );
            auto current = start;
            auto previous_edge = geode::NO_ID;
            double abscissa{ 0 };
            while( true )
            {
                position_[current] = ordered_.size();
                ordered_.push_back( current );
                abscissas_.push_back( abscissa );
                auto next = geode::NO_ID;
                for( const auto& edge_vertex :
                    curve_.edges_around_vertex( current ) )
                {
                    if( edge_vertex.edge_id == previous_edge )
                    {
                        continue;
                    }
                    previous_edge = edge_vertex.edge_id;
                    next = curve_.edge_vertex( { edge_vertex.edge_id,
                        static_cast< geode::local_index_t >(
                            1 - edge_vertex.vertex_id ) } );
                    abscissa += curve_.edge_length( edge_vertex.edge_id );
                    break;
                }
                if( next == geode::NO_ID )
                {
                    break;
                }
                geode::OpenGeodeModelException::check_exception(
                    position_[next] == geode::NO_ID, nullptr,
                    geode::OpenGeodeException::TYPE::data,
                    "[convert_curve_into_wire] The curve is not a linear "
                    "chain: it is closed" );
                current = next;
            }
            geode::OpenGeodeModelException::check_exception(
                ordered_.size() == nb_vertices, nullptr,
                geode::OpenGeodeException::TYPE::data,
                "[convert_curve_into_wire] The curve is not a linear chain: "
                "it is not connected" );
        }

        void build_chain( absl::Span< const double > corner_abscissas )
        {
            const auto first = abscissas_.front();
            const auto last = abscissas_.back();
            std::vector< double > sorted;
            sorted.reserve( corner_abscissas.size() );
            for( const auto abscissa : corner_abscissas )
            {
                geode::OpenGeodeModelException::check_exception(
                    abscissa >= first - geode::GLOBAL_EPSILON
                        && abscissa <= last + geode::GLOBAL_EPSILON,
                    nullptr, geode::OpenGeodeException::TYPE::data,
                    "[convert_curve_into_wire] Corner abscissa ", abscissa,
                    " is outside the curve [", first, ", ", last, "]" );
                sorted.push_back( abscissa );
            }
            absl::c_sort( sorted );

            const auto nb_curve_vertices = ordered_.size();
            chain_.clear();
            chain_.reserve( nb_curve_vertices + sorted.size() );
            auto next_requested = sorted.begin();
            for( const auto position : geode::Range{ nb_curve_vertices } )
            {
                const auto abscissa = abscissas_[position];
                bool corner =
                    position == 0 || position + 1 == nb_curve_vertices;
                // requested abscissas before this vertex fall in the edge
                // that precedes it
                while( next_requested != sorted.end()
                       && *next_requested < abscissa - geode::GLOBAL_EPSILON )
                {
                    const auto previous = chain_.back().abscissa;
                    // Skip abscissas closer than epsilon to the previous
                    // inserted/curve vertex (they are snapped to it).
                    if( *next_requested > previous + geode::GLOBAL_EPSILON )
                    {
                        chain_.push_back( inserted_vertex(
                            position - 1, position, *next_requested ) );
                        chain_.back().is_corner = true;
                    }
                    else
                    {
                        chain_.back().is_corner = true;
                    }
                    ++next_requested;
                }
                // requested abscissas matching this vertex
                while( next_requested != sorted.end()
                       && *next_requested <= abscissa + geode::GLOBAL_EPSILON )
                {
                    corner = true;
                    ++next_requested;
                }
                chain_.push_back( curve_vertex( position, corner ) );
            }
        }

        [[nodiscard]] ChainVertex curve_vertex(
            geode::index_t position, bool corner ) const
        {
            return { curve_.point( ordered_[position] ), abscissas_[position],
                position, 0., geode::NO_ID, corner };
        }

        [[nodiscard]] ChainVertex inserted_vertex( geode::index_t previous,
            geode::index_t next,
            double abscissa ) const
        {
            const auto lambda = ( abscissa - abscissas_[previous] )
                                / ( abscissas_[next] - abscissas_[previous] );
            const auto& point0 = curve_.point( ordered_[previous] );
            const auto& point1 = curve_.point( ordered_[next] );
            return { point0 * ( 1. - lambda ) + point1 * lambda, abscissa,
                geode::NO_ID, lambda, previous, false };
        }

        /*!
         * Gather the curve vertex attributes on a temporary VertexSet indexed
         * like chain_, interpolating the inserted vertices.
         */
        [[nodiscard]] std::unique_ptr< geode::VertexSet >
            chain_attributes() const
        {
            auto chain_set = geode::VertexSet::create();
            auto chain_builder = geode::VertexSetBuilder::create( *chain_set );
            chain_builder->create_vertices( chain_.size() );
            auto& manager = chain_set->vertex_attribute_manager();
            std::vector< geode::index_t > old2new(
                curve_.nb_vertices(), geode::NO_ID );
            for( const auto vertex : geode::Range{ chain_.size() } )
            {
                if( chain_[vertex].position != geode::NO_ID )
                {
                    old2new[ordered_[chain_[vertex].position]] = vertex;
                }
            }
            manager.import( curve_.vertex_attribute_manager(), old2new );
            remove_coordinate_attributes( manager );
            flag_double_attributes_interpolable( manager );
            std::vector< geode::index_t > chain_index( ordered_.size() );
            for( const auto vertex : geode::Range{ chain_.size() } )
            {
                if( chain_[vertex].position != geode::NO_ID )
                {
                    chain_index[chain_[vertex].position] = vertex;
                }
            }
            for( const auto vertex : geode::Range{ chain_.size() } )
            {
                if( chain_[vertex].position == geode::NO_ID )
                {
                    const std::array< geode::index_t, 2 > indices{
                        chain_index[chain_[vertex].edge_start],
                        chain_index[chain_[vertex].edge_start + 1]
                    };
                    const std::array< double, 2 > lambdas{
                        1. - chain_[vertex].lambda, chain_[vertex].lambda
                    };
                    manager.interpolate_attribute_value(
                        { indices, lambdas }, vertex );
                }
            }
            return chain_set;
        }

        // The coordinates of the 3D curve are not well logs
        void remove_coordinate_attributes(
            geode::AttributeManager& manager ) const
        {
            const auto& crs_manager =
                curve_.coordinate_reference_system_manager3D();
            absl::flat_hash_set< std::string > names;
            for( const auto& crs_name :
                crs_manager.coordinate_reference_system_names() )
            {
                const auto& crs =
                    crs_manager.find_coordinate_reference_system( crs_name );
                if( const auto* attribute_crs = dynamic_cast<
                        const geode::AttributeCoordinateReferenceSystem3D* >(
                        &crs ) )
                {
                    names.emplace( attribute_crs->attribute_name() );
                }
            }
            for( const auto& id : manager.attribute_ids() )
            {
                const auto attribute = manager.find_generic_attribute( id );
                if( attribute->type() == typeid( geode::Point3D ).name()
                    && attribute->name().has_value()
                    && names.contains( std::string{ *attribute->name() } ) )
                {
                    manager.delete_attribute( id );
                }
            }
        }

        static void flag_double_attributes_interpolable(
            geode::AttributeManager& manager )
        {
            for( const auto& id : manager.attribute_ids() )
            {
                const auto attribute = manager.find_generic_attribute( id );
                if( attribute->type() == typeid( double ).name()
                    && !attribute->properties().interpolable )
                {
                    auto properties = attribute->properties();
                    properties.interpolable = true;
                    manager.set_attribute_properties( id, properties );
                }
            }
        }

        template < typename Mesh, typename Builder >
        static void set_trajectory( const Mesh& mesh,
            Builder& builder,
            const geode::VertexSet& chain_set,
            absl::Span< const geode::index_t > chain_vertices,
            const std::vector< ChainVertex >& chain )
        {
            std::vector< geode::index_t > old2new(
                chain_set.nb_vertices(), geode::NO_ID );
            for( const auto vertex : geode::Range{ chain_vertices.size() } )
            {
                old2new[chain_vertices[vertex]] = vertex;
            }
            mesh.vertex_attribute_manager().import(
                chain_set.vertex_attribute_manager(), old2new );
            auto crs_builder =
                builder.coordinate_reference_system_manager_builder3D();
            crs_builder.register_coordinate_reference_system(
                TRAJECTORY_CRS_NAME,
                std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
                    mesh.vertex_attribute_manager(), TRAJECTORY_CRS_NAME ) );
            auto& crs =
                crs_builder.coordinate_reference_system( TRAJECTORY_CRS_NAME );
            for( const auto vertex : geode::Range{ chain_vertices.size() } )
            {
                crs.set_point( vertex, chain[chain_vertices[vertex]].point );
            }
            crs_builder.set_active_coordinate_reference_system(
                TRAJECTORY_CRS_NAME );
        }

        [[nodiscard]] geode::Wire build_wire() const
        {
            const auto chain_set = chain_attributes();
            std::vector< geode::index_t > corner_chain_vertices;
            for( const auto vertex : geode::Range{ chain_.size() } )
            {
                if( chain_[vertex].is_corner )
                {
                    corner_chain_vertices.push_back( vertex );
                }
            }
            geode::Wire wire;
            geode::WireBuilder builder{ wire };
            const auto unique_vertex0 =
                builder.create_unique_vertices( chain_.size() );
            std::vector< geode::ComponentID > corner_ids;
            for( const auto corner_index :
                geode::Range{ corner_chain_vertices.size() } )
            {
                const auto chain_vertex = corner_chain_vertices[corner_index];
                const auto& corner = wire.corner( builder.add_corner() );
                corner_ids.push_back( corner.component_id() );
                auto mesh_builder = builder.corner_mesh_builder( corner );
                mesh_builder->create_point(
                    geode::Point1D{ { chain_[chain_vertex].abscissa } } );
                const std::array< geode::index_t, 1 > corner_chain_vertex{
                    chain_vertex
                };
                set_trajectory( corner.mesh(), *mesh_builder, *chain_set,
                    corner_chain_vertex, chain_ );
                builder.set_unique_vertex( { corner.component_id(), 0 },
                    unique_vertex0 + chain_vertex );
            }
            for( const auto line_index :
                geode::Range{ corner_chain_vertices.size() - 1 } )
            {
                const auto first = corner_chain_vertices[line_index];
                const auto last = corner_chain_vertices[line_index + 1];
                std::vector< geode::index_t > line_chain_vertices;
                for( const auto vertex : geode::Range{ first, last + 1 } )
                {
                    line_chain_vertices.push_back( vertex );
                }
                const auto& line = wire.line( builder.add_line() );
                builder.add_corner_line_boundary_relationship(
                    wire.corner( corner_ids[line_index].id ), line );
                builder.add_corner_line_boundary_relationship(
                    wire.corner( corner_ids[line_index + 1].id ), line );
                auto mesh_builder = builder.line_mesh_builder( line );
                for( const auto vertex : line_chain_vertices )
                {
                    mesh_builder->create_point(
                        geode::Point1D{ { chain_[vertex].abscissa } } );
                }
                for( const auto edge :
                    geode::Range{ line_chain_vertices.size() - 1 } )
                {
                    mesh_builder->create_edge( edge, edge + 1 );
                }
                set_trajectory( line.mesh(), *mesh_builder, *chain_set,
                    line_chain_vertices, chain_ );
                for( const auto vertex : geode::Indices{ line_chain_vertices } )
                {
                    builder.set_unique_vertex( { line.component_id(), vertex },
                        unique_vertex0 + line_chain_vertices[vertex] );
                }
            }
            return wire;
        }

    private:
        const geode::EdgedCurve3D& curve_;
        std::vector< geode::index_t > position_;
        std::vector< geode::index_t > ordered_;
        std::vector< double > abscissas_;
        std::vector< ChainVertex > chain_;
    };
} // namespace

namespace geode
{
    Wire convert_curve_into_wire(
        const EdgedCurve3D& curve, absl::Span< const index_t > corner_vertices )
    {
        ChainConverter converter{ curve };
        return converter.convert_vertices( corner_vertices );
    }

    Wire convert_curve_into_wire(
        const EdgedCurve3D& curve, absl::Span< const double > corner_abscissas )
    {
        ChainConverter converter{ curve };
        return converter.convert_abscissas( corner_abscissas );
    }

    Wire convert_curve_into_wire( const EdgedCurve3D& curve,
        absl::Span< const index_t > corner_vertices,
        absl::Span< const double > vertex_abscissas )
    {
        ChainConverter converter{ curve };
        converter.set_vertex_abscissas( vertex_abscissas );
        return converter.convert_vertices( corner_vertices );
    }

    Wire convert_curve_into_wire( const EdgedCurve3D& curve,
        absl::Span< const double > corner_abscissas,
        absl::Span< const double > vertex_abscissas )
    {
        ChainConverter converter{ curve };
        converter.set_vertex_abscissas( vertex_abscissas );
        return converter.convert_abscissas( corner_abscissas );
    }

    Point3D wire_trajectory_point( const Wire& wire, double abscissa )
    {
        for( const auto& line : wire.lines() )
        {
            const auto& mesh = line.mesh();
            for( const auto edge : Range{ mesh.nb_edges() } )
            {
                const auto vertex0 = mesh.edge_vertex( { edge, 0 } );
                const auto vertex1 = mesh.edge_vertex( { edge, 1 } );
                const auto abscissa0 = mesh.point( vertex0 ).value( 0 );
                const auto abscissa1 = mesh.point( vertex1 ).value( 0 );
                if( abscissa < std::min( abscissa0, abscissa1 ) - GLOBAL_EPSILON
                    || abscissa
                           > std::max( abscissa0, abscissa1 ) + GLOBAL_EPSILON )
                {
                    continue;
                }
                const auto& crs = trajectory_crs( mesh );
                const auto edge_length = abscissa1 - abscissa0;
                if( std::fabs( edge_length ) <= GLOBAL_EPSILON )
                {
                    return crs.point( vertex0 );
                }
                const auto lambda = std::clamp(
                    ( abscissa - abscissa0 ) / edge_length, 0., 1. );
                return crs.point( vertex0 ) * ( 1. - lambda )
                       + crs.point( vertex1 ) * lambda;
            }
        }
        for( const auto& corner : wire.corners() )
        {
            const auto& mesh = corner.mesh();
            if( mesh.nb_vertices() > 0
                && std::fabs( mesh.point( 0 ).value( 0 ) - abscissa )
                       <= GLOBAL_EPSILON )
            {
                return trajectory_crs( mesh ).point( 0 );
            }
        }
        throw OpenGeodeModelException{ nullptr, OpenGeodeException::TYPE::data,
            "[wire_trajectory_point] Abscissa ", abscissa,
            " is outside the Wire" };
    }
} // namespace geode
