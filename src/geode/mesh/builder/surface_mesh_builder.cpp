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

#include <geode/mesh/builder/surface_mesh_builder.hpp>

#include <absl/container/flat_hash_set.h>

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/permutation.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/mesh_builder_factory.hpp>
#include <geode/mesh/builder/surface_edges_builder.hpp>
#include <geode/mesh/core/detail/vertex_cycle.hpp>
#include <geode/mesh/core/geode/geode_regular_grid_surface.hpp>
#include <geode/mesh/core/surface_edges.hpp>
#include <geode/mesh/core/surface_mesh.hpp>

namespace
{
    template < geode::index_t dimension >
    void check_polygon_id( const geode::SurfaceMesh< dimension >& surface,
        const geode::index_t polygon_id )
    {
        geode_unused( surface );
        geode_unused( polygon_id );
        geode::OpenGeodeMeshException::check_assertion(
            polygon_id < surface.nb_polygons(),
            "[check_polygon_id] Trying to access an invalid polygon" );
    }

    template < geode::index_t dimension >
    void check_polygon_vertex_id(
        const geode::SurfaceMesh< dimension >& surface,
        const geode::index_t polygon_id,
        const geode::index_t vertex_id )
    {
        geode_unused( surface );
        geode_unused( polygon_id );
        geode_unused( vertex_id );
        geode::OpenGeodeMeshException::check_assertion(
            vertex_id < surface.nb_polygon_vertices( polygon_id ),
            "[check_polygon_vertex_id] Trying to access an invalid polygon "
            "local vertex" );
    }

    template < geode::index_t dimension >
    void check_polygon_edge_id( const geode::SurfaceMesh< dimension >& surface,
        const geode::index_t polygon_id,
        const geode::index_t edge_id )
    {
        geode_unused( surface );
        geode_unused( polygon_id );
        geode_unused( edge_id );
        geode::OpenGeodeMeshException::check_assertion(
            edge_id < surface.nb_polygon_edges( polygon_id ),
            "[check_polygon_edge_id] Trying to access an invalid polygon local "
            "edge" );
    }

    template < geode::index_t dimension >
    void check_no_polygon_to_delete(
        const geode::SurfaceMesh< dimension >& surface,
        absl::Span< const geode::index_t > vertices_old2new )
    {
        for( const auto p : geode::Range{ surface.nb_polygons() } )
        {
            for( const auto v :
                geode::LRange{ surface.nb_polygon_vertices( p ) } )
            {
                const auto new_vertex =
                    vertices_old2new[surface.polygon_vertex( { p, v } )];
                geode::OpenGeodeMeshException::check_exception(
                    new_vertex != geode::NO_ID,
                    surface.point( surface.polygon_vertex( { p, v } ) ),
                    geode::OpenGeodeException::TYPE::data,
                    "[SurfaceMesh::update_polygon_vertices] No polygon should "
                    "be removed" );
            }
        }
    }

    template < geode::index_t dimension >
    std::optional< geode::PolygonEdge > find_polygon_adjacent_edge(
        const geode::SurfaceMesh< dimension >& surface,
        const geode::PolygonEdge& polygon_edge,
        const std::array< geode::index_t, 2 >& vertices )
    {
        const auto polygon_adj = surface.polygon_adjacent( polygon_edge );
        if( !polygon_adj )
        {
            return std::nullopt;
        }
        const auto polygon_adj_id = polygon_adj.value();
        for( const auto e :
            geode::LRange{ surface.nb_polygon_edges( polygon_adj_id ) } )
        {
            std::optional< geode::PolygonEdge > adj_edge{ std::in_place,
                polygon_adj_id, e };
            const auto adj_v0 = surface.polygon_vertex(
                geode::PolygonVertex{ adj_edge.value() } );
            const auto adj_v1 =
                surface.polygon_edge_vertex( adj_edge.value(), 1 );
            if( ( vertices[0] == adj_v1 && vertices[1] == adj_v0 )
                || ( vertices[0] == adj_v0 && vertices[1] == adj_v1 ) )
            {
                return adj_edge;
            }
        }
        return std::nullopt;
    }

    template < geode::index_t dimension >
    void update_polygon_around( const geode::SurfaceMesh< dimension >& surface,
        geode::SurfaceMeshBuilder< dimension >& builder,
        absl::Span< const geode::index_t > old2new )
    {
        absl::flat_hash_set< geode::index_t > unlinked_vertices;
        for( const auto v : geode::Range{ surface.nb_vertices() } )
        {
            const auto polygon_vertex = surface.polygon_around_vertex( v );
            if( !polygon_vertex )
            {
                continue;
            }
            auto new_polygon_vertex = polygon_vertex.value();
            new_polygon_vertex.polygon_id = old2new[polygon_vertex->polygon_id];
            if( new_polygon_vertex.polygon_id == geode::NO_ID )
            {
                for( const auto& polygon : surface.polygons_around_vertex( v ) )
                {
                    const auto new_polygon = old2new[polygon.polygon_id];
                    if( new_polygon != geode::NO_ID )
                    {
                        new_polygon_vertex = { new_polygon, polygon.vertex_id };
                        break;
                    }
                }
            }
            if( new_polygon_vertex.polygon_id == geode::NO_ID )
            {
                builder.disassociate_polygon_vertex_to_vertex( v );
                unlinked_vertices.insert( v );
            }
            else
            {
                builder.associate_polygon_vertex_to_vertex(
                    new_polygon_vertex, v );
            }
        }
        if( !unlinked_vertices.empty() )
        {
            // A non-manifold vertex may still be used by a remaining polygon
            // not connected to its deleted polygons by adjacencies
            for( const auto p : geode::Indices{ old2new } )
            {
                const auto new_polygon = old2new[p];
                if( new_polygon == geode::NO_ID )
                {
                    continue;
                }
                for( const auto v :
                    geode::LRange{ surface.nb_polygon_vertices( p ) } )
                {
                    if( unlinked_vertices.erase(
                            surface.polygon_vertex( { p, v } ) )
                        != 0 )
                    {
                        builder.associate_polygon_vertex_to_vertex(
                            { new_polygon, v },
                            surface.polygon_vertex( { p, v } ) );
                    }
                }
                if( unlinked_vertices.empty() )
                {
                    break;
                }
            }
        }
        for( const auto p : geode::Indices{ old2new } )
        {
            if( p == old2new[p] )
            {
                continue;
            }
            for( const auto v : surface.polygon_vertices( p ) )
            {
                builder.reset_polygons_around_vertex( v );
            }
        }
    }

    template < geode::index_t dimension >
    std::optional< geode::PolygonEdge > non_manifold_polygon_adjacent_edge(
        const geode::SurfaceMesh< dimension >& surface,
        const geode::PolygonEdge& polygon_edge,
        const std::array< geode::index_t, 2 >& vertices )
    {
        auto adj_edge =
            find_polygon_adjacent_edge( surface, polygon_edge, vertices );
        if( !adj_edge )
        {
            return std::nullopt;
        }
        const auto polygon = surface.polygon_adjacent( adj_edge.value() );
        if( !polygon )
        {
            return std::nullopt;
        }
        // Non-manifold edge
        if( polygon != polygon_edge.polygon_id )
        {
            return adj_edge;
        }
        return std::nullopt;
    }

    template < geode::index_t dimension >
    void reset_polygons_around_edge_vertices(
        const geode::SurfaceMesh< dimension >& surface,
        geode::SurfaceMeshBuilder< dimension >& builder,
        const geode::PolygonEdge& edge )
    {
        for( const auto vertex : surface.polygon_edge_vertices( edge ) )
        {
            builder.reset_polygons_around_vertex( vertex );
        }
    }

    template < geode::index_t dimension >
    void copy_polygons( const geode::SurfaceMesh< dimension >& surface,
        geode::SurfaceMeshBuilder< dimension >& builder )
    {
        if constexpr( dimension == 2 )
        {
            if( surface.impl_name()
                == geode::OpenGeodeRegularGrid2D::impl_name_static() )
            {
                return;
            }
        }
        for( const auto p : geode::Range{ surface.nb_polygons() } )
        {
            absl::FixedArray< geode::index_t > vertices(
                surface.nb_polygon_vertices( p ) );
            for( const auto v :
                geode::LRange{ surface.nb_polygon_vertices( p ) } )
            {
                vertices[v] = surface.polygon_vertex( { p, v } );
            }
            builder.create_polygon( vertices );
        }
        for( const auto v : geode::Range{ surface.nb_vertices() } )
        {
            const auto polygon = surface.polygon_around_vertex( v );
            if( !polygon )
            {
                builder.disassociate_polygon_vertex_to_vertex( v );
            }
            else
            {
                builder.associate_polygon_vertex_to_vertex(
                    polygon.value(), v );
            }
        }
        for( const auto p : geode::Range{ surface.nb_polygons() } )
        {
            for( const auto e : geode::LRange{ surface.nb_polygon_edges( p ) } )
            {
                const geode::PolygonEdge edge{ p, e };
                if( const auto adj = surface.polygon_adjacent( edge ) )
                {
                    builder.set_polygon_adjacent( edge, adj.value() );
                }
            }
        }
    }

    template < geode::index_t dimension >
    geode::BijectiveMapping< geode::index_t > update_edge(
        const geode::SurfaceMesh< dimension >& surface,
        geode::SurfaceMeshBuilder< dimension >& builder,
        const geode::PolygonVertex& polygon_vertex,
        geode::index_t old_vertex_id,
        geode::index_t new_vertex_id )
    {
        geode::BijectiveMapping< geode::index_t > mapping;
        const auto previous_id = surface.polygon_vertex(
            surface.previous_polygon_vertex( polygon_vertex ) );
        const auto next_id = surface.polygon_vertex(
            surface.next_polygon_vertex( polygon_vertex ) );
        auto edges = builder.edges_builder();
        const auto first_mapping = edges.update_edge_vertex(
            { old_vertex_id, next_id }, 0, new_vertex_id );
        for( const auto& [old_edge_id, new_edge_id] :
            first_mapping.in2out_map() )
        {
            mapping.map( old_edge_id, new_edge_id );
        }
        const auto second_mapping = edges.update_edge_vertex(
            { previous_id, old_vertex_id }, 1, new_vertex_id );
        for( const auto& [old_edge_id2, new_edge_id2] :
            second_mapping.in2out_map() )
        {
            mapping.map( old_edge_id2, new_edge_id2 );
        }
        return mapping;
    }
} // namespace

namespace geode
{
    template < index_t dimension >
    SurfaceMeshBuilder< dimension >::SurfaceMeshBuilder(
        SurfaceMesh< dimension >& mesh )
        : VertexSetBuilder( mesh ),
          CoordinateReferenceSystemManagersBuilder< dimension >( mesh ),
          surface_mesh_( mesh )
    {
    }

    template < index_t dimension >
    SurfaceMeshBuilder< dimension >::~SurfaceMeshBuilder() = default;

    template < index_t dimension >
    std::unique_ptr< SurfaceMeshBuilder< dimension > >
        SurfaceMeshBuilder< dimension >::create(
            SurfaceMesh< dimension >& mesh )
    {
        return MeshBuilderFactory::create_mesh_builder<
            SurfaceMeshBuilder< dimension > >( mesh );
    }

    template < index_t dimension >
    index_t SurfaceMeshBuilder< dimension >::create_polygon(
        absl::Span< const index_t > vertices )
    {
        OpenGeodeMeshException::check_exception( !vertices.empty(), nullptr,
            OpenGeodeException::TYPE::data,
            "[SurfaceMeshBuilder::create_polygon] Cannot create a polygon "
            "without vertex" );
        OpenGeodeMeshException::check_exception( vertices.size() < NO_LID,
            nullptr, OpenGeodeException::TYPE::data,
            "[SurfaceMeshBuilder::create_polygon] Cannot create a polygon "
            "with ",
            vertices.size(), " vertices (maximum is ", NO_LID - 1, ")" );
        for( const auto vertex : vertices )
        {
            OpenGeodeMeshException::check_exception(
                vertex < surface_mesh_.nb_vertices(), nullptr,
                OpenGeodeException::TYPE::data,
                "[SurfaceMeshBuilder::create_polygon] Invalid vertex ", vertex,
                " (number of vertices: ", surface_mesh_.nb_vertices(), ")" );
        }
        const auto added_polygon = surface_mesh_.nb_polygons();
        // Called first so that specific checks (e.g. triangles) are done
        // before any modification of the mesh
        do_create_polygon( vertices );
        surface_mesh_.polygon_attribute_manager().resize( added_polygon + 1 );
        for( const auto v : LIndices{ vertices } )
        {
            associate_polygon_vertex_to_vertex(
                { added_polygon, v }, vertices[v] );
        }
        if( surface_mesh_.are_edges_enabled() )
        {
            auto edges = edges_builder();
            for( const auto e : Range{ vertices.size() - 1 } )
            {
                edges.find_or_create_edge( { vertices[e], vertices[e + 1] } );
            }
            edges.find_or_create_edge( { vertices.back(), vertices.front() } );
        }
        return added_polygon;
    }

    template < index_t dimension >
    void SurfaceMeshBuilder< dimension >::reset_polygons_around_vertex(
        index_t vertex_id )
    {
        surface_mesh_.reset_polygons_around_vertex(
            vertex_id, typename SurfaceMesh< dimension >::SurfaceMeshKey{} );
    }

    template < index_t dimension >
    void SurfaceMeshBuilder< dimension >::associate_polygon_vertex_to_vertex(
        const PolygonVertex& polygon_vertex, index_t vertex_id )
    {
        OpenGeodeMeshException::check_assertion(
            polygon_vertex.polygon_id != NO_ID,
            "[SurfaceMeshBuilder::associate_polygon_vertex_to_vertex] "
            "PolygonVertex invalid" );
        OpenGeodeMeshException::check_assertion(
            polygon_vertex.vertex_id != NO_LID,
            "[SurfaceMeshBuilder::associate_polygon_vertex_to_vertex] "
            "PolygonVertex invalid" );
        surface_mesh_.associate_polygon_vertex_to_vertex( polygon_vertex,
            vertex_id, typename SurfaceMesh< dimension >::SurfaceMeshKey{} );
    }

    template < index_t dimension >
    void SurfaceMeshBuilder< dimension >::disassociate_polygon_vertex_to_vertex(
        index_t vertex_id )
    {
        surface_mesh_.associate_polygon_vertex_to_vertex( PolygonVertex{},
            vertex_id, typename SurfaceMesh< dimension >::SurfaceMeshKey{} );
    }

    template < index_t dimension >
    geode::BijectiveMapping< index_t >
        SurfaceMeshBuilder< dimension >::replace_vertex(
            index_t old_vertex_id, index_t new_vertex_id )
    {
        geode::BijectiveMapping< index_t > edge_mapping;
        if( old_vertex_id == new_vertex_id )
        {
            return edge_mapping;
        }
        const auto& polygons_around =
            surface_mesh_.polygons_around_vertex( old_vertex_id );
        disassociate_polygon_vertex_to_vertex( old_vertex_id );
        for( const auto& polygon_around : polygons_around )
        {
            if( surface_mesh_.are_edges_enabled() )
            {
                const auto local_mapping = update_edge( surface_mesh_, *this,
                    polygon_around, old_vertex_id, new_vertex_id );
                for( const auto& [old_edge_id, new_edge_id] :
                    local_mapping.in2out_map() )
                {
                    edge_mapping.map( old_edge_id, new_edge_id );
                }
            }
            update_polygon_vertex( polygon_around, new_vertex_id );
        }
        reset_polygons_around_vertex( old_vertex_id );
        return edge_mapping;
    }

    template < index_t dimension >
    void SurfaceMeshBuilder< dimension >::replace_vertices(
        const GenericMapping< index_t >& vertices_mapping )
    {
        // Unlink all the sources first: a vertex may be both a source and a
        // target (e.g. a->b and b->c), it must not be unlinked after being
        // linked as a target
        for( const auto& [old_vertex_id, new_vertices] :
            vertices_mapping.in2out_map() )
        {
            if( new_vertices.size() == 1 && new_vertices[0] == old_vertex_id )
            {
                continue;
            }
            disassociate_polygon_vertex_to_vertex( old_vertex_id );
            reset_polygons_around_vertex( old_vertex_id );
        }
        for( const auto p : Range{ surface_mesh_.nb_polygons() } )
        {
            for( const auto v :
                LRange{ surface_mesh_.nb_polygon_vertices( p ) } )
            {
                const PolygonVertex polygon_vertex{ p, v };
                const auto old_vertex_id =
                    surface_mesh_.polygon_vertex( polygon_vertex );
                if( !vertices_mapping.has_mapping_input( old_vertex_id ) )
                {
                    continue;
                }
                const auto old2news = vertices_mapping.in2out( old_vertex_id );
                OpenGeodeMeshException::check_assertion( old2news.size() == 1,
                    "[SurfaceMeshBuilder::replace_vertices] "
                    "Invalid mapping" );
                const auto new_vertex_id = old2news[0];
                if( old_vertex_id == new_vertex_id )
                {
                    continue;
                }
                if( surface_mesh_.are_edges_enabled() )
                {
                    update_edge( surface_mesh_, *this, polygon_vertex,
                        old_vertex_id, new_vertex_id );
                }
                update_polygon_vertex( polygon_vertex, new_vertex_id );
            }
        }
    }

    template < index_t dimension >
    void SurfaceMeshBuilder< dimension >::set_polygon_vertex(
        const PolygonVertex& polygon_vertex, index_t new_vertex_id )
    {
        const auto old_vertex_id =
            surface_mesh_.polygon_vertex( polygon_vertex );
        if( old_vertex_id == new_vertex_id )
        {
            return;
        }
        if( old_vertex_id != NO_ID )
        {
            const auto polygon_around =
                surface_mesh_.polygon_around_vertex( old_vertex_id );
            if( polygon_around == polygon_vertex )
            {
                const auto& polygons_around =
                    surface_mesh_.polygons_around_vertex( old_vertex_id );
                if( polygons_around.size() < 2 )
                {
                    disassociate_polygon_vertex_to_vertex( old_vertex_id );
                }
                else
                {
                    associate_polygon_vertex_to_vertex(
                        polygons_around[1], old_vertex_id );
                }
            }
            reset_polygons_around_vertex( old_vertex_id );
        }

        if( surface_mesh_.are_edges_enabled() )
        {
            update_edge( surface_mesh_, *this, polygon_vertex, old_vertex_id,
                new_vertex_id );
        }
        update_polygon_vertex( polygon_vertex, new_vertex_id );
    }

    template < index_t dimension >
    void SurfaceMeshBuilder< dimension >::update_polygon_vertices(
        absl::Span< const index_t > old2new )
    {
        check_no_polygon_to_delete( surface_mesh_, old2new );
        // Vertex -> polygon links have already been permuted/deleted with
        // the vertex storage, only polygon vertices need to be updated
        for( const auto p : Range{ surface_mesh_.nb_polygons() } )
        {
            for( const auto v :
                LRange{ surface_mesh_.nb_polygon_vertices( p ) } )
            {
                const PolygonVertex id{ p, v };
                const auto old_vertex = surface_mesh_.polygon_vertex( id );
                const auto new_vertex = old2new[old_vertex];
                OpenGeodeMeshException::check_assertion( new_vertex != NO_ID,
                    "[SurfaceMeshBuilder::update_polygon_vertices] No "
                    "more polygons with vertices to delete should remain at "
                    "this point" );
                if( old_vertex != new_vertex )
                {
                    update_polygon_vertex( id, new_vertex );
                }
            }
        }
    }

    template < index_t dimension >
    void SurfaceMeshBuilder< dimension >::update_polygon_vertex(
        const PolygonVertex& polygon_vertex, index_t vertex_id )
    {
        check_polygon_id( surface_mesh_, polygon_vertex.polygon_id );
        check_polygon_vertex_id( surface_mesh_, polygon_vertex.polygon_id,
            polygon_vertex.vertex_id );
        OpenGeodeMeshException::check_assertion(
            vertex_id < surface_mesh_.nb_vertices(),
            "[SurfaceMeshBuilder::update_polygon_vertex] Accessing a "
            "vertex that does not exist" );
        associate_polygon_vertex_to_vertex( polygon_vertex, vertex_id );
        reset_polygons_around_vertex( vertex_id );
        do_set_polygon_vertex( polygon_vertex, vertex_id );
    }

    template < index_t dimension >
    void SurfaceMeshBuilder< dimension >::do_delete_vertices(
        const std::vector< bool >& to_delete,
        absl::Span< const index_t > old2new )
    {
        surface_mesh_.delete_vertex_storage(
            to_delete, typename SurfaceMesh< dimension >::SurfaceMeshKey{} );
        update_polygon_vertices( old2new );
        if( surface_mesh_.are_edges_enabled() )
        {
            edges_builder().update_edge_vertices( old2new );
        }
        do_delete_surface_vertices( to_delete, old2new );
    }

    template < index_t dimension >
    void SurfaceMeshBuilder< dimension >::do_permute_vertices(
        absl::Span< const index_t > permutation,
        absl::Span< const index_t > old2new )
    {
        surface_mesh_.permute_vertex_storage(
            permutation, typename SurfaceMesh< dimension >::SurfaceMeshKey{} );
        update_polygon_vertices( old2new );
        if( surface_mesh_.are_edges_enabled() )
        {
            edges_builder().update_edge_vertices( old2new );
        }
        do_permute_surface_vertices( permutation, old2new );
    }

    template < index_t dimension >
    void SurfaceMeshBuilder< dimension >::do_resize_vertex_storage(
        index_t nb_vertices )
    {
        surface_mesh_.resize_vertex_storage(
            nb_vertices, typename SurfaceMesh< dimension >::SurfaceMeshKey{} );
    }

    template < index_t dimension >
    void SurfaceMeshBuilder< dimension >::set_polygon_adjacent(
        const PolygonEdge& polygon_edge, index_t adjacent_id )
    {
        check_polygon_id( surface_mesh_, polygon_edge.polygon_id );
        check_polygon_edge_id(
            surface_mesh_, polygon_edge.polygon_id, polygon_edge.edge_id );
        OpenGeodeMeshException::check_assertion(
            adjacent_id < surface_mesh_.nb_polygons(),
            "[SurfaceMeshBuilder::set_polygon_adjacent] Accessing a "
            "polygon that does not exist" );
        reset_polygons_around_edge_vertices(
            surface_mesh_, *this, polygon_edge );
        do_set_polygon_adjacent( polygon_edge, adjacent_id );
    }

    template < index_t dimension >
    void SurfaceMeshBuilder< dimension >::unset_polygon_adjacent(
        const PolygonEdge& polygon_edge )
    {
        check_polygon_id( surface_mesh_, polygon_edge.polygon_id );
        check_polygon_edge_id(
            surface_mesh_, polygon_edge.polygon_id, polygon_edge.edge_id );
        reset_polygons_around_edge_vertices(
            surface_mesh_, *this, polygon_edge );
        do_unset_polygon_adjacent( polygon_edge );
    }

    template < index_t dimension >
    void SurfaceMeshBuilder< dimension >::compute_polygon_adjacencies()
    {
        std::vector< index_t > polygons_to_connect(
            surface_mesh_.nb_polygons() );
        absl::c_iota( polygons_to_connect, 0 );
        compute_polygon_adjacencies( polygons_to_connect );
    }

    template < index_t dimension >
    void SurfaceMeshBuilder< dimension >::compute_polygon_adjacencies(
        absl::Span< const index_t > polygons_to_connect )
    {
        // Same algorithm with or without edges: only border edges of the
        // given polygons are connected, existing adjacencies are kept unless
        // the edge becomes non-manifold, and non-manifold edges are left
        // unconnected.
        using Edge = detail::VertexCycle< std::array< index_t, 2 > >;
        absl::flat_hash_map< Edge, PolygonEdge > edges;
        std::vector< PolygonEdge > connected_edges;
        for( const auto polygon : polygons_to_connect )
        {
            for( const auto e :
                LRange{ surface_mesh_.nb_polygon_edges( polygon ) } )
            {
                const PolygonEdge edge{ polygon, e };
                if( !surface_mesh_.is_edge_on_border( edge ) )
                {
                    connected_edges.push_back( edge );
                    continue;
                }
                auto output = edges.emplace(
                    surface_mesh_.polygon_edge_vertices( edge ), edge );
                if( !output.second )
                {
                    auto& adj_edge = output.first->second;
                    do_set_polygon_adjacent( edge, adj_edge.polygon_id );
                    if( surface_mesh_.is_edge_on_border( adj_edge ) )
                    {
                        do_set_polygon_adjacent( adj_edge, polygon );
                    }
                    else
                    {
                        const auto adj_adj_edge =
                            find_polygon_adjacent_edge( surface_mesh_, adj_edge,
                                surface_mesh_.polygon_edge_vertices( edge ) );
                        do_unset_polygon_adjacent( adj_adj_edge.value() );
                    }
                    adj_edge = edge;
                }
            }
        }
        for( const auto& polygon_edges : edges )
        {
            const auto& polygon_edge = polygon_edges.second;
            if( const auto polygon_adj =
                    non_manifold_polygon_adjacent_edge( surface_mesh_,
                        polygon_edge, polygon_edges.first.vertices() ) )
            {
                do_unset_polygon_adjacent( polygon_edge );
                do_unset_polygon_adjacent( polygon_adj.value() );
            }
        }
        // An already connected edge shared with a new border edge is
        // non-manifold: unset it as a full computation would do
        for( const auto& connected_edge : connected_edges )
        {
            const auto edge_vertices =
                surface_mesh_.polygon_edge_vertices( connected_edge );
            const auto it = edges.find( Edge{ edge_vertices } );
            if( it == edges.end() )
            {
                continue;
            }
            for( const auto& edge : { connected_edge, it->second } )
            {
                if( const auto adj_edge = find_polygon_adjacent_edge(
                        surface_mesh_, edge, edge_vertices ) )
                {
                    do_unset_polygon_adjacent( adj_edge.value() );
                }
                do_unset_polygon_adjacent( edge );
            }
        }
        // Every modified adjacency is on an edge of polygons_to_connect
        for( const auto polygon : polygons_to_connect )
        {
            for( const auto v :
                LRange{ surface_mesh_.nb_polygon_vertices( polygon ) } )
            {
                reset_polygons_around_vertex(
                    surface_mesh_.polygon_vertex( { polygon, v } ) );
            }
        }
    }

    template < index_t dimension >
    SurfaceEdgesBuilder< dimension >
        SurfaceMeshBuilder< dimension >::edges_builder()
    {
        return SurfaceEdgesBuilder< dimension >{ surface_mesh_.edges(
            typename SurfaceMesh< dimension >::SurfaceMeshKey{} ) };
    }

    template < index_t dimension >
    std::vector< index_t > SurfaceMeshBuilder< dimension >::delete_polygons(
        const std::vector< bool >& to_delete )
    {
        OpenGeodeMeshException::check_exception(
            to_delete.size() == surface_mesh_.nb_polygons(), nullptr,
            OpenGeodeException::TYPE::data,
            "[SurfaceMeshBuilder::delete_polygons] to_delete should have one "
            "value per polygon" );
        const auto old2new = mapping_after_deletion( to_delete );
        if( absl::c_find( to_delete, true ) == to_delete.end() )
        {
            return old2new;
        }
        if( surface_mesh_.are_edges_enabled() )
        {
            auto edges = edges_builder();
            for( const auto p : Range{ surface_mesh_.nb_polygons() } )
            {
                if( to_delete[p] )
                {
                    for( const auto e :
                        LRange{ surface_mesh_.nb_polygon_edges( p ) } )
                    {
                        edges.remove_edge(
                            surface_mesh_.polygon_edge_vertices( { p, e } ) );
                    }
                }
            }
        }
        update_polygon_around( surface_mesh_, *this, old2new );
        update_polygon_adjacencies( old2new );
        surface_mesh_.polygon_attribute_manager().delete_elements( to_delete );
        do_delete_polygons( to_delete, old2new );
        return old2new;
    }

    template < index_t dimension >
    std::vector< index_t > SurfaceMeshBuilder< dimension >::permute_polygons(
        absl::Span< const index_t > permutation )
    {
        OpenGeodeMeshException::check_exception(
            permutation.size() == surface_mesh_.nb_polygons(), nullptr,
            OpenGeodeException::TYPE::data,
            "[SurfaceMeshBuilder::permute_polygons] permutation should have "
            "one value per polygon" );
        const auto old2new = old2new_permutation( permutation );
        update_polygon_around( surface_mesh_, *this, old2new );
        update_polygon_adjacencies( old2new );
        surface_mesh_.polygon_attribute_manager().permute_elements(
            permutation );
        do_permute_polygons( permutation, old2new );
        return old2new;
    }

    template < index_t dimension >
    std::vector< index_t >
        SurfaceMeshBuilder< dimension >::delete_isolated_vertices()
    {
        std::vector< bool > to_delete( surface_mesh_.nb_vertices(), false );
        for( const auto v : Range{ surface_mesh_.nb_vertices() } )
        {
            to_delete[v] = !surface_mesh_.polygon_around_vertex( v );
        }
        return delete_vertices( to_delete );
    }

    template < index_t dimension >
    index_t SurfaceMeshBuilder< dimension >::create_point(
        Point< dimension > point )
    {
        const auto added_vertex = surface_mesh_.nb_vertices();
        create_vertex();
        this->set_point( added_vertex, std::move( point ) );
        return added_vertex;
    }

    template < geode::index_t dimension >
    void SurfaceMeshBuilder< dimension >::update_polygon_adjacencies(
        absl::Span< const geode::index_t > old2new )
    {
        for( const auto p : geode::Range{ surface_mesh_.nb_polygons() } )
        {
            if( old2new[p] == geode::NO_ID )
            {
                // Polygon to be deleted
                continue;
            }
            for( const auto e :
                geode::LRange{ surface_mesh_.nb_polygon_edges( p ) } )
            {
                const geode::PolygonEdge id{ p, e };
                if( const auto adj = surface_mesh_.polygon_adjacent( id ) )
                {
                    const auto new_adjacent = old2new[adj.value()];
                    if( new_adjacent == adj.value() )
                    {
                        continue;
                    }
                    if( new_adjacent == geode::NO_ID )
                    {
                        do_unset_polygon_adjacent( id );
                    }
                    else
                    {
                        do_set_polygon_adjacent( id, new_adjacent );
                    }
                }
            }
        }
    }

    template < index_t dimension >
    void SurfaceMeshBuilder< dimension >::copy(
        const SurfaceMesh< dimension >& surface_mesh )
    {
        OpenGeodeMeshException::check_exception(
            surface_mesh_.nb_vertices() == 0
                && surface_mesh_.nb_polygons() == 0,
            nullptr, OpenGeodeException::TYPE::data,
            "[SurfaceMeshBuilder::copy] Cannot copy a mesh into an already "
            "initialized mesh." );
        if( surface_mesh_.are_edges_enabled() )
        {
            OpenGeodeMeshException::check_exception(
                surface_mesh_.edges().nb_edges() == 0, nullptr,
                OpenGeodeException::TYPE::data,
                "[SurfaceMeshBuilder::copy] Cannot copy a mesh into an already "
                "initialized mesh." );
            surface_mesh_.disable_edges();
        }
        VertexSetBuilder::copy( surface_mesh );
        copy_polygons( surface_mesh, *this );
        if( surface_mesh.are_edges_enabled() )
        {
            surface_mesh_.copy_edges( surface_mesh,
                typename SurfaceMesh< dimension >::SurfaceMeshKey{} );
        }
        surface_mesh_.polygon_attribute_manager().copy(
            surface_mesh.polygon_attribute_manager() );
        this->copy_coordinate_reference_systems(
            surface_mesh, surface_mesh_.vertex_attribute_manager() );
    }

    template class opengeode_mesh_api SurfaceMeshBuilder< 2 >;
    template class opengeode_mesh_api SurfaceMeshBuilder< 3 >;
} // namespace geode
