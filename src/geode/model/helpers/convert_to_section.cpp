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

#include <geode/model/helpers/convert_to_section.hpp>

#include <algorithm>
#include <array>
#include <memory>
#include <queue>
#include <utility>
#include <vector>

#include <absl/algorithm/container.h>
#include <absl/container/flat_hash_map.h>
#include <absl/container/inlined_vector.h>

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/mapping.hpp>
#include <geode/basic/range.hpp>
#include <geode/basic/uuid.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/builder/surface_mesh_builder.hpp>
#include <geode/mesh/builder/vertex_set_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/core/surface_mesh.hpp>
#include <geode/mesh/core/vertex_set.hpp>
#include <geode/mesh/helpers/internal/copy.hpp>

#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/builder/section_builder.hpp>
#include <geode/model/representation/core/section.hpp>

namespace
{
    using VertexPair = std::array< geode::index_t, 2 >;
    // Typical number of polygons around a vertex (inline storage size)
    constexpr geode::index_t TYPICAL_NB_POLYGONS_AROUND_VERTEX{ 6 };

    class SurfaceConverter
    {
    public:
        explicit SurfaceConverter( const geode::SurfaceMesh2D& surface )
            : surface_( surface )
        {
            compute_edges();
            check_connectivity();
        }

        [[nodiscard]] geode::Section convert(
            absl::Span< const geode::index_t > corner_vertices )
        {
            find_corners( corner_vertices );
            build_chains();
            return build_section();
        }

    private:
        void compute_edges()
        {
            const auto nb_vertices = surface_.nb_vertices();
            geode::OpenGeodeModelException::check_exception(
                surface_.nb_polygons() > 0, nullptr,
                geode::OpenGeodeException::TYPE::data,
                "[convert_surface_into_section] The surface has no polygon" );
            vertex_polygons_.resize( nb_vertices );
            absl::flat_hash_map< VertexPair, geode::index_t > edge_counts;
            std::vector< VertexPair > polygon_edges;
            for( const auto polygon : geode::Range{ surface_.nb_polygons() } )
            {
                for( const auto edge :
                    geode::LRange{ surface_.nb_polygon_edges( polygon ) } )
                {
                    const geode::PolygonEdge polygon_edge{ polygon, edge };
                    const VertexPair vertices{ surface_.polygon_edge_vertex(
                                                   polygon_edge, 0 ),
                        surface_.polygon_edge_vertex( polygon_edge, 1 ) };
                    vertex_polygons_[vertices[0]].push_back( polygon );
                    polygon_edges.push_back( vertices );
                    edge_counts[sorted( vertices )]++;
                }
            }
            for( const auto vertex : geode::Range{ nb_vertices } )
            {
                geode::OpenGeodeModelException::check_exception(
                    !vertex_polygons_[vertex].empty(), nullptr,
                    geode::OpenGeodeException::TYPE::data,
                    "[convert_surface_into_section] Vertex ", vertex,
                    " is isolated (in no polygon)" );
            }
            vertex_border_edges_.resize( nb_vertices );
            for( const auto& vertices : polygon_edges )
            {
                const auto count = edge_counts.at( sorted( vertices ) );
                geode::OpenGeodeModelException::check_exception( count < 3,
                    nullptr, geode::OpenGeodeException::TYPE::data,
                    "[convert_surface_into_section] The edge between "
                    "vertices ",
                    vertices[0], " and ", vertices[1], " is shared by ", count,
                    " polygons (non-manifold edge)" );
                if( count == 1 )
                {
                    const auto border_edge = border_edges_.size();
                    border_edges_.push_back( vertices );
                    vertex_border_edges_[vertices[0]].push_back( border_edge );
                    vertex_border_edges_[vertices[1]].push_back( border_edge );
                }
            }
        }

        [[nodiscard]] static VertexPair sorted( const VertexPair& vertices )
        {
            return { std::min( vertices[0], vertices[1] ),
                std::max( vertices[0], vertices[1] ) };
        }

        void check_connectivity() const
        {
            std::vector< bool > visited( surface_.nb_polygons(), false );
            std::queue< geode::index_t > to_visit;
            to_visit.push( 0 );
            visited[0] = true;
            geode::index_t nb_visited{ 1 };
            while( !to_visit.empty() )
            {
                const auto polygon = to_visit.front();
                to_visit.pop();
                for( const auto vertex : surface_.polygon_vertices( polygon ) )
                {
                    for( const auto neighbor : vertex_polygons_[vertex] )
                    {
                        if( !visited[neighbor] )
                        {
                            visited[neighbor] = true;
                            nb_visited++;
                            to_visit.push( neighbor );
                        }
                    }
                }
            }
            geode::OpenGeodeModelException::check_exception(
                nb_visited == surface_.nb_polygons(), nullptr,
                geode::OpenGeodeException::TYPE::data,
                "[convert_surface_into_section] The surface is not "
                "connected" );
        }

        void find_corners( absl::Span< const geode::index_t > corner_vertices )
        {
            is_corner_.assign( surface_.nb_vertices(), false );
            for( const auto vertex : corner_vertices )
            {
                geode::OpenGeodeModelException::check_exception(
                    vertex < surface_.nb_vertices(), nullptr,
                    geode::OpenGeodeException::TYPE::data,
                    "[convert_surface_into_section] Corner vertex ", vertex,
                    " does not exist in the surface" );
                geode::OpenGeodeModelException::check_exception(
                    !vertex_border_edges_[vertex].empty(), nullptr,
                    geode::OpenGeodeException::TYPE::data,
                    "[convert_surface_into_section] Corner vertex ", vertex,
                    " is not on the surface border" );
                is_corner_[vertex] = true;
            }
            for( const auto vertex : geode::Range{ surface_.nb_vertices() } )
            {
                // Pinch point: several border loops meet at this vertex
                const auto nb_border_edges =
                    vertex_border_edges_[vertex].size();
                if( nb_border_edges != 0 && nb_border_edges != 2 )
                {
                    is_corner_[vertex] = true;
                }
                if( is_corner_[vertex] )
                {
                    corners_.push_back( vertex );
                }
            }
        }

        [[nodiscard]] geode::index_t other_vertex(
            geode::index_t edge, geode::index_t vertex ) const
        {
            const auto& vertices = border_edges_[edge];
            return vertices[0] == vertex ? vertices[1] : vertices[0];
        }

        /*!
         * Next border edge after the given one at a vertex with two border
         * edges.
         */
        [[nodiscard]] geode::index_t next_edge(
            geode::index_t edge, geode::index_t vertex ) const
        {
            const auto& edges = vertex_border_edges_[vertex];
            return edges[0] == edge ? edges[1] : edges[0];
        }

        /*!
         * Walk along the border from a Corner through the given border edge
         * until the next Corner (possibly the same one for a closed Line).
         */
        void walk_chain( geode::index_t corner, geode::index_t first_edge )
        {
            std::vector< geode::index_t > chain{ corner };
            auto edge = first_edge;
            auto vertex = corner;
            while( true )
            {
                visited_edges_[edge] = true;
                vertex = other_vertex( edge, vertex );
                chain.push_back( vertex );
                if( is_corner_[vertex] )
                {
                    break;
                }
                edge = next_edge( edge, vertex );
            }
            chains_.push_back( std::move( chain ) );
        }

        void walk_chains_from( geode::index_t corner )
        {
            for( const auto edge : vertex_border_edges_[corner] )
            {
                if( !visited_edges_[edge] )
                {
                    walk_chain( corner, edge );
                }
            }
        }

        /*!
         * Lowest vertex index of a border loop holding no Corner, given one of
         * its edges.
         */
        [[nodiscard]] geode::index_t loop_lowest_vertex(
            geode::index_t first_edge ) const
        {
            const auto start = border_edges_[first_edge][0];
            auto lowest = start;
            auto edge = first_edge;
            auto vertex = other_vertex( edge, start );
            while( vertex != start )
            {
                lowest = std::min( lowest, vertex );
                edge = next_edge( edge, vertex );
                vertex = other_vertex( edge, vertex );
            }
            return lowest;
        }

        void build_chains()
        {
            visited_edges_.assign( border_edges_.size(), false );
            for( const auto corner : corners_ )
            {
                walk_chains_from( corner );
            }
            for( const auto edge : geode::Indices{ border_edges_ } )
            {
                if( visited_edges_[edge] )
                {
                    continue;
                }
                const auto corner = loop_lowest_vertex( edge );
                is_corner_[corner] = true;
                corners_.push_back( corner );
                walk_chains_from( corner );
            }
        }

        /*!
         * Surface vertex attributes to copy onto the Corner and Line meshes:
         * every transferable attribute except those storing the surface
         * CRSs (the CRSs are copied by
         * internal::copy_coordinate_reference_systems).
         */
        [[nodiscard]] std::unique_ptr< geode::VertexSet >
            vertex_attributes() const
        {
            auto vertex_set = geode::VertexSet::create();
            auto builder = geode::VertexSetBuilder::create( *vertex_set );
            builder->create_vertices( surface_.nb_vertices() );
            std::vector< geode::index_t > identity( surface_.nb_vertices() );
            absl::c_iota( identity, 0 );
            auto& manager = vertex_set->vertex_attribute_manager();
            manager.import( surface_.vertex_attribute_manager(), identity );
            remove_coordinate_attributes< 1 >( manager );
            remove_coordinate_attributes< 2 >( manager );
            remove_coordinate_attributes< 3 >( manager );
            return vertex_set;
        }

        template < geode::index_t dimension >
        void remove_coordinate_attributes(
            geode::AttributeManager& manager ) const
        {
            const auto& crs_manager =
                geode::internal::coordinate_reference_system_manager<
                    dimension >( surface_ );
            for( const auto& crs_name :
                crs_manager.coordinate_reference_system_names() )
            {
                const auto& crs =
                    crs_manager.find_coordinate_reference_system( crs_name );
                if( const auto* attribute_crs = dynamic_cast< const geode::
                            AttributeCoordinateReferenceSystem< dimension >* >(
                        &crs ) )
                {
                    manager.delete_attribute( attribute_crs->attribute_id() );
                }
            }
        }

        /*!
         * Copy the surface vertex attributes and CRSs onto a Corner or Line
         * mesh whose vertex i comes from the surface vertex vertices[i].
         */
        template < typename Mesh, typename Builder >
        void transfer_vertex_data( const Mesh& mesh,
            Builder& builder,
            const geode::VertexSet& attributes,
            absl::Span< const geode::index_t > vertices ) const
        {
            geode::GenericMapping< geode::index_t > old2new;
            for( const auto vertex : geode::Indices{ vertices } )
            {
                old2new.map( vertices[vertex], vertex );
            }
            mesh.vertex_attribute_manager().import(
                attributes.vertex_attribute_manager(), old2new );
            geode::internal::copy_coordinate_reference_systems(
                surface_, mesh, builder, vertices );
        }

        /*!
         * Section under construction and data shared by its components.
         */
        struct SectionBuild
        {
            SectionBuild( geode::Section& section_in,
                geode::SectionBuilder& builder_in,
                const geode::VertexSet& attributes_in,
                geode::index_t unique_vertex0_in )
                : section( section_in ),
                  builder( builder_in ),
                  attributes( attributes_in ),
                  unique_vertex0( unique_vertex0_in )
            {
            }

            geode::Section& section;
            geode::SectionBuilder& builder;
            const geode::VertexSet& attributes;
            geode::index_t unique_vertex0;
            geode::uuid surface_id;
            absl::flat_hash_map< geode::index_t, geode::uuid > corner_ids;
        };

        void create_surface( SectionBuild& build ) const
        {
            build.surface_id =
                build.builder.add_surface( surface_.impl_name() );
            const auto& surface = build.section.surface( build.surface_id );
            auto mesh_builder = build.builder.surface_mesh_builder( surface );
            mesh_builder->copy( surface_ );
            mesh_builder->compute_polygon_adjacencies();
            for( const auto vertex : geode::Range{ surface_.nb_vertices() } )
            {
                build.builder.set_unique_vertex(
                    { surface.component_id(), vertex },
                    build.unique_vertex0 + vertex );
            }
        }

        void create_corner( SectionBuild& build, geode::index_t vertex ) const
        {
            const auto& corner =
                build.section.corner( build.builder.add_corner() );
            build.corner_ids.emplace( vertex, corner.id() );
            auto mesh_builder = build.builder.corner_mesh_builder( corner );
            mesh_builder->create_point( surface_.point( vertex ) );
            const std::array< geode::index_t, 1 > corner_vertex{ vertex };
            transfer_vertex_data(
                corner.mesh(), *mesh_builder, build.attributes, corner_vertex );
            build.builder.set_unique_vertex(
                { corner.component_id(), 0 }, build.unique_vertex0 + vertex );
        }

        void create_line( SectionBuild& build,
            absl::Span< const geode::index_t > chain ) const
        {
            const auto& section = build.section;
            auto& builder = build.builder;
            const auto& line = section.line( builder.add_line() );
            builder.add_corner_line_boundary_relationship(
                section.corner( build.corner_ids.at( chain.front() ) ), line );
            if( chain.back() != chain.front() )
            {
                builder.add_corner_line_boundary_relationship(
                    section.corner( build.corner_ids.at( chain.back() ) ),
                    line );
            }
            builder.add_line_surface_boundary_relationship(
                line, section.surface( build.surface_id ) );
            auto mesh_builder = builder.line_mesh_builder( line );
            for( const auto vertex : chain )
            {
                mesh_builder->create_point( surface_.point( vertex ) );
            }
            for( const auto edge : geode::Range{ chain.size() - 1 } )
            {
                mesh_builder->create_edge( edge, edge + 1 );
            }
            transfer_vertex_data(
                line.mesh(), *mesh_builder, build.attributes, chain );
            for( const auto vertex : geode::Indices{ chain } )
            {
                builder.set_unique_vertex( { line.component_id(), vertex },
                    build.unique_vertex0 + chain[vertex] );
            }
        }

        [[nodiscard]] geode::Section build_section() const
        {
            geode::Section section;
            geode::SectionBuilder builder{ section };
            const auto attributes = vertex_attributes();
            SectionBuild build{ section, builder, *attributes,
                builder.create_unique_vertices( surface_.nb_vertices() ) };
            create_surface( build );
            for( const auto vertex : corners_ )
            {
                create_corner( build, vertex );
            }
            for( const auto& chain : chains_ )
            {
                create_line( build, chain );
            }
            return section;
        }

    private:
        const geode::SurfaceMesh2D& surface_;
        std::vector< absl::InlinedVector< geode::index_t,
            TYPICAL_NB_POLYGONS_AROUND_VERTEX > >
            vertex_polygons_;
        std::vector< VertexPair > border_edges_;
        std::vector< absl::InlinedVector< geode::index_t, 2 > >
            vertex_border_edges_;
        std::vector< bool > is_corner_;
        std::vector< geode::index_t > corners_;
        std::vector< bool > visited_edges_;
        std::vector< std::vector< geode::index_t > > chains_;
    };
} // namespace

namespace geode
{
    Section convert_surface_into_section( const SurfaceMesh2D& surface,
        absl::Span< const index_t > corner_vertices )
    {
        SurfaceConverter converter{ surface };
        return converter.convert( corner_vertices );
    }
} // namespace geode
