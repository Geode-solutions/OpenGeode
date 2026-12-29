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

#include <geode/mesh/builder/solid_mesh_builder.hpp>

#include <geode/basic/algorithm.hpp>
#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/mapping.hpp>
#include <geode/basic/permutation.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/mesh_builder_factory.hpp>
#include <geode/mesh/builder/solid_edges_builder.hpp>
#include <geode/mesh/builder/solid_facets_builder.hpp>
#include <geode/mesh/core/detail/vertex_cycle.hpp>
#include <geode/mesh/core/geode/geode_regular_grid_solid.hpp>
#include <geode/mesh/core/regular_grid_solid.hpp>
#include <geode/mesh/core/solid_edges.hpp>
#include <geode/mesh/core/solid_facets.hpp>
#include <geode/mesh/core/solid_mesh.hpp>

namespace
{
    template < geode::index_t dimension >
    void check_polyhedron_id( const geode::SolidMesh< dimension >& solid,
        const geode::index_t polyhedron_id )
    {
        geode_unused( solid );
        geode_unused( polyhedron_id );
        geode::OpenGeodeMeshException::check_assertion(
            polyhedron_id < solid.nb_polyhedra(),
            "[check_polyhedron_id] Trying to access an invalid polyhedron" );
    }

    template < geode::index_t dimension >
    void check_polyhedron_vertex_id( const geode::SolidMesh< dimension >& solid,
        const geode::index_t polyhedron_id,
        const geode::index_t vertex_id )
    {
        geode_unused( solid );
        geode_unused( polyhedron_id );
        geode_unused( vertex_id );
        geode::OpenGeodeMeshException::check_assertion(
            vertex_id < solid.nb_polyhedron_vertices( polyhedron_id ),
            "[check_polyhedron_vertex_id] Trying to access an invalid "
            "polyhedron vertex" );
    }

    template < geode::index_t dimension >
    void check_polyhedron_facet_id( const geode::SolidMesh< dimension >& solid,
        const geode::index_t polyhedron_id,
        const geode::index_t facet_id )
    {
        geode_unused( solid );
        geode_unused( polyhedron_id );
        geode_unused( facet_id );
        geode::OpenGeodeMeshException::check_assertion(
            facet_id < solid.nb_polyhedron_facets( polyhedron_id ),
            "[check_polyhedron_facet_id] Trying to access an invalid "
            "polyhedron facet" );
    }

    template < geode::index_t dimension >
    void check_polyhedron_facet_vertex_id(
        const geode::SolidMesh< dimension >& solid,
        const geode::index_t polyhedron_id,
        const geode::index_t facet_id,
        const geode::index_t vertex_id )
    {
        geode_unused( solid );
        geode_unused( polyhedron_id );
        geode_unused( facet_id );
        geode_unused( vertex_id );
        geode::OpenGeodeMeshException::check_assertion(
            vertex_id < solid.nb_polyhedron_facet_vertices(
                { polyhedron_id, facet_id } ),
            "[check_polyhedron_facet_vertex_id] Trying to access an invalid "
            "polyhedron facet vertex" );
    }

    template < geode::index_t dimension >
    void update_polyhedron_around_vertices_from_polyhedron(
        const geode::SolidMesh< dimension >& solid,
        geode::SolidMeshBuilder< dimension >& builder,
        absl::Span< const geode::index_t > old2new )
    {
        std::vector< bool > to_relink( solid.nb_vertices(), false );
        bool relink_needed{ false };
        for( const auto v : geode::Range{ solid.nb_vertices() } )
        {
            const auto polyhedron_vertex = solid.polyhedron_around_vertex( v );
            if( !polyhedron_vertex )
            {
                continue;
            }
            auto new_polyhedron_vertex = polyhedron_vertex.value();
            new_polyhedron_vertex.polyhedron_id =
                old2new[polyhedron_vertex->polyhedron_id];
            if( new_polyhedron_vertex.polyhedron_id == geode::NO_ID )
            {
                for( const auto& polyhedron :
                    solid.polyhedra_around_vertex( v ) )
                {
                    const auto new_id = old2new[polyhedron.polyhedron_id];
                    if( new_id != geode::NO_ID )
                    {
                        new_polyhedron_vertex = { new_id,
                            polyhedron.vertex_id };
                        break;
                    }
                }
            }
            if( new_polyhedron_vertex.polyhedron_id == geode::NO_ID )
            {
                // The vertex may still be used by another polyhedron fan
                // (non-manifold vertex): it is relinked below.
                builder.disassociate_polyhedron_vertex_to_vertex( v );
                to_relink[v] = true;
                relink_needed = true;
            }
            else
            {
                builder.associate_polyhedron_vertex_to_vertex(
                    new_polyhedron_vertex, v );
            }
        }
        if( relink_needed )
        {
            for( const auto p : geode::Indices{ old2new } )
            {
                const auto new_p = old2new[p];
                if( new_p == geode::NO_ID )
                {
                    continue;
                }
                for( const auto v :
                    geode::LRange{ solid.nb_polyhedron_vertices( p ) } )
                {
                    const auto vertex = solid.polyhedron_vertex( { p, v } );
                    if( to_relink[vertex] )
                    {
                        builder.associate_polyhedron_vertex_to_vertex(
                            { new_p, v }, vertex );
                        to_relink[vertex] = false;
                    }
                }
            }
        }
        for( const auto p : geode::Indices{ old2new } )
        {
            if( p == old2new[p] )
            {
                continue;
            }
            for( const auto v : solid.polyhedron_vertices( p ) )
            {
                builder.reset_polyhedra_around_vertex( v );
            }
        }
    }

    template < geode::index_t dimension >
    void reset_polyhedra_around_facet_vertices(
        const geode::SolidMesh< dimension >& solid,
        geode::SolidMeshBuilder< dimension >& builder,
        const geode::PolyhedronFacet& facet )
    {
        for( const auto vertex : solid.polyhedron_facet_vertices( facet ) )
        {
            builder.reset_polyhedra_around_vertex( vertex );
        }
    }

    template < geode::index_t dimension >
    void check_no_polyhedron_to_delete(
        const geode::SolidMesh< dimension >& solid,
        absl::Span< const geode::index_t > vertices_old2new )
    {
        for( const auto p : geode::Range{ solid.nb_polyhedra() } )
        {
            for( const auto v :
                geode::LRange{ solid.nb_polyhedron_vertices( p ) } )
            {
                const auto new_vertex =
                    vertices_old2new[solid.polyhedron_vertex( { p, v } )];
                geode::OpenGeodeMeshException::check_exception(
                    new_vertex != geode::NO_ID,
                    solid.point( solid.polyhedron_vertex( { p, v } ) ),
                    geode::OpenGeodeException::TYPE::data,
                    "[SolidMesh::update_polyhedron_vertices] No polyhedron "
                    "should be removed (",
                    p, ", ", v, " -> ", solid.polyhedron_vertex( { p, v } ),
                    " located at ",
                    solid.point( solid.polyhedron_vertex( { p, v } ) ).string(),
                    ")" );
            }
        }
    }

    template < geode::index_t dimension >
    void copy_polyhedra( const geode::SolidMesh< dimension >& solid,
        geode::SolidMeshBuilder< dimension >& builder )
    {
        if( solid.impl_name()
            == geode::OpenGeodeRegularGrid< dimension >::impl_name_static() )
        {
            return;
        }
        for( const auto p : geode::Range{ solid.nb_polyhedra() } )
        {
            absl::FixedArray< geode::index_t > vertices(
                solid.nb_polyhedron_vertices( p ) );
            for( const auto v :
                geode::LRange{ solid.nb_polyhedron_vertices( p ) } )
            {
                vertices[v] = solid.polyhedron_vertex( { p, v } );
            }
            absl::FixedArray< std::vector< geode::local_index_t > > facets(
                solid.nb_polyhedron_facets( p ) );
            for( const auto f :
                geode::LRange{ solid.nb_polyhedron_facets( p ) } )
            {
                auto& facet = facets[f];
                facet.resize( solid.nb_polyhedron_facet_vertices( { p, f } ) );
                for( const auto v : geode::LRange{
                         solid.nb_polyhedron_facet_vertices( { p, f } ) } )
                {
                    const auto it = absl::c_find( vertices,
                        solid.polyhedron_facet_vertex( { { p, f }, v } ) );
                    geode::OpenGeodeMeshException::check_assertion(
                        it != vertices.end(),
                        "[SolidMeshBuilder::copy] Wrong indexing between "
                        "polyhedron_vertex and polyhedron_facet_vertex" );
                    facet[v] = static_cast< geode::local_index_t >(
                        std::distance( vertices.begin(), it ) );
                }
            }
            builder.create_polyhedron( vertices, facets );
        }
        for( const auto v : geode::Range{ solid.nb_vertices() } )
        {
            const auto polyhedron = solid.polyhedron_around_vertex( v );
            if( !polyhedron )
            {
                builder.disassociate_polyhedron_vertex_to_vertex( v );
            }
            else
            {
                builder.associate_polyhedron_vertex_to_vertex(
                    polyhedron.value(), v );
            }
        }
        for( const auto p : geode::Range{ solid.nb_polyhedra() } )
        {
            for( const auto f :
                geode::LRange{ solid.nb_polyhedron_facets( p ) } )
            {
                const auto polyhedron_adjacent =
                    solid.polyhedron_adjacent( geode::PolyhedronFacet{ p, f } );
                if( polyhedron_adjacent )
                {
                    builder.set_polyhedron_adjacent(
                        geode::PolyhedronFacet{ p, f },
                        polyhedron_adjacent.value() );
                }
            }
        }
    }

    template < geode::index_t dimension >
    std::optional< geode::index_t > polyhedron_vertex_in_facet(
        const geode::SolidMesh< dimension >& solid,
        const geode::PolyhedronFacet& facet,
        geode::local_index_t vertex_id )
    {
        for( const auto v :
            geode::LRange{ solid.nb_polyhedron_facet_vertices( facet ) } )
        {
            if( solid.polyhedron_facet_vertex_id( { facet, v } ).vertex_id
                == vertex_id )
            {
                return v;
            }
        }
        return std::nullopt;
    }

    template < geode::index_t dimension >
    std::tuple< geode::BijectiveMapping< geode::index_t >,
        geode::BijectiveMapping< geode::index_t > >
        update_edge_and_facet( const geode::SolidMesh< dimension >& solid,
            geode::SolidMeshBuilder< dimension >& builder,
            const geode::PolyhedronVertex& polyhedron_vertex,
            geode::index_t new_vertex_id )
    {
        std::tuple< geode::BijectiveMapping< geode::index_t >,
            geode::BijectiveMapping< geode::index_t > >
            mappings;
        auto& [edge_mapping, facet_mapping] = mappings;
        for( const auto f : geode::LRange{ solid.nb_polyhedron_facets(
                 polyhedron_vertex.polyhedron_id ) } )
        {
            const geode::PolyhedronFacet facet{ polyhedron_vertex.polyhedron_id,
                f };
            const auto nb_facet_vertices =
                solid.nb_polyhedron_facet_vertices( facet );
            absl::FixedArray< geode::PolyhedronVertex > facet_vertices(
                nb_facet_vertices );
            for( const auto v : geode::LRange{ nb_facet_vertices } )
            {
                facet_vertices[v] =
                    solid.polyhedron_facet_vertex_id( { facet, v } );
            }
            const auto position_it =
                absl::c_find( facet_vertices, polyhedron_vertex );
            if( position_it == facet_vertices.end() )
            {
                continue;
            }
            geode::PolyhedronFacetVertices facet_vertices_id;
            facet_vertices_id.reserve( nb_facet_vertices );
            for( const auto& v : facet_vertices )
            {
                facet_vertices_id.emplace_back( solid.polyhedron_vertex( v ) );
            }
            const auto position = static_cast< geode::index_t >(
                std::distance( facet_vertices.begin(), position_it ) );
            if( solid.are_facets_enabled() )
            {
                auto facets = builder.facets_builder();
                const auto maping = facets.update_facet_vertex(
                    facet_vertices_id, position, new_vertex_id );
                for( const auto& [old_facet_id, new_facet_id] :
                    maping.in2out_map() )
                {
                    facet_mapping.map( old_facet_id, new_facet_id );
                }
            }
            if( solid.are_edges_enabled() )
            {
                auto edges = builder.edges_builder();
                const auto next =
                    position + 1 == nb_facet_vertices ? 0 : position + 1;
                std::array< geode::index_t, 2 > next_edge_vertices{
                    facet_vertices_id[position], facet_vertices_id[next]
                };
                if( next_edge_vertices[0] < next_edge_vertices[1] )
                {
                    const auto mapping = edges.update_edge_vertex(
                        next_edge_vertices, 0, new_vertex_id );
                    for( const auto& [old_edge_id, new_edge_id] :
                        mapping.in2out_map() )
                    {
                        edge_mapping.map( old_edge_id, new_edge_id );
                    }
                }
                const auto prev =
                    position == 0 ? nb_facet_vertices - 1 : position - 1;
                std::array< geode::index_t, 2 > previous_edge_vertices{
                    facet_vertices_id[prev], facet_vertices_id[position]
                };
                if( previous_edge_vertices[0] < previous_edge_vertices[1] )
                {
                    const auto mapping = edges.update_edge_vertex(
                        previous_edge_vertices, 1, new_vertex_id );
                    for( const auto& [old_edge_id, new_edge_id] :
                        mapping.in2out_map() )
                    {
                        edge_mapping.map( old_edge_id, new_edge_id );
                    }
                }
            }
        }
        return mappings;
    }
} // namespace

namespace geode
{
    template < index_t dimension >
    SolidMeshBuilder< dimension >::SolidMeshBuilder(
        SolidMesh< dimension >& mesh )
        : VertexSetBuilder( mesh ),
          CoordinateReferenceSystemManagersBuilder< dimension >( mesh ),
          solid_mesh_( mesh )
    {
    }

    template < index_t dimension >
    SolidMeshBuilder< dimension >::~SolidMeshBuilder() = default;

    template < index_t dimension >
    std::unique_ptr< SolidMeshBuilder< dimension > >
        SolidMeshBuilder< dimension >::create( SolidMesh< dimension >& mesh )
    {
        return MeshBuilderFactory::create_mesh_builder<
            SolidMeshBuilder< dimension > >( mesh );
    }

    template < index_t dimension >
    ReplaceVertexInfo SolidMeshBuilder< dimension >::replace_vertex(
        index_t old_vertex_id, index_t new_vertex_id )
    {
        ReplaceVertexInfo mappings;
        if( old_vertex_id == new_vertex_id )
        {
            return mappings;
        }
        const auto& polyhedra_around =
            solid_mesh_.polyhedra_around_vertex( old_vertex_id );
        disassociate_polyhedron_vertex_to_vertex( old_vertex_id );
        for( const auto& polyhedron_around : polyhedra_around )
        {
            if( solid_mesh_.are_edges_enabled()
                || solid_mesh_.are_facets_enabled() )
            {
                const auto [local_edge_mapping, local_facet_mapping] =
                    update_edge_and_facet(
                        solid_mesh_, *this, polyhedron_around, new_vertex_id );
                for( const auto& [old_edge_id, new_edge_id] :
                    local_edge_mapping.in2out_map() )
                {
                    mappings.edge_mapping.map( old_edge_id, new_edge_id );
                }
                for( const auto& [old_facet_id, new_facet_id] :
                    local_facet_mapping.in2out_map() )
                {
                    mappings.facet_mapping.map( old_facet_id, new_facet_id );
                }
            }
            update_polyhedron_vertex( polyhedron_around, new_vertex_id );
        }
        reset_polyhedra_around_vertex( old_vertex_id );
        return mappings;
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::replace_vertices(
        const GenericMapping< index_t >& vertices_mapping )
    {
        // Unlink all the source vertices first: with chained mappings
        // (e.g. 0 -> 1 and 1 -> 2), unlinking a source vertex while
        // processing polyhedra would also unlink it as a target.
        for( const auto& [old_vertex_id, new_vertices] :
            vertices_mapping.in2out_map() )
        {
            if( new_vertices.size() == 1 && new_vertices[0] == old_vertex_id )
            {
                continue;
            }
            disassociate_polyhedron_vertex_to_vertex( old_vertex_id );
            reset_polyhedra_around_vertex( old_vertex_id );
        }
        for( const auto p : Range{ solid_mesh_.nb_polyhedra() } )
        {
            for( const auto v :
                LRange{ solid_mesh_.nb_polyhedron_vertices( p ) } )
            {
                const PolyhedronVertex polyhedron_vertex{ p, v };
                const auto old_vertex_id =
                    solid_mesh_.polyhedron_vertex( polyhedron_vertex );
                if( !vertices_mapping.has_mapping_input( old_vertex_id ) )
                {
                    continue;
                }
                const auto old2news = vertices_mapping.in2out( old_vertex_id );
                OpenGeodeMeshException::check_assertion( old2news.size() == 1,
                    "[SolidMeshBuilder::replace_vertices] "
                    "Invalid mapping" );
                const auto new_vertex_id = old2news[0];
                if( old_vertex_id == new_vertex_id )
                {
                    continue;
                }
                if( solid_mesh_.are_edges_enabled()
                    || solid_mesh_.are_facets_enabled() )
                {
                    update_edge_and_facet(
                        solid_mesh_, *this, polyhedron_vertex, new_vertex_id );
                }
                update_polyhedron_vertex( polyhedron_vertex, new_vertex_id );
            }
        }
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::set_polyhedron_vertex(
        const PolyhedronVertex& polyhedron_vertex, index_t new_vertex_id )
    {
        const auto old_vertex_id =
            solid_mesh_.polyhedron_vertex( polyhedron_vertex );
        if( old_vertex_id == new_vertex_id )
        {
            return;
        }
        if( old_vertex_id != NO_ID )
        {
            const auto polyhedron_around =
                solid_mesh_.polyhedron_around_vertex( old_vertex_id );
            if( polyhedron_around == polyhedron_vertex )
            {
                const auto& polyhedra_around =
                    solid_mesh_.polyhedra_around_vertex( old_vertex_id );
                if( polyhedra_around.size() < 2 )
                {
                    disassociate_polyhedron_vertex_to_vertex( old_vertex_id );
                }
                else
                {
                    associate_polyhedron_vertex_to_vertex(
                        polyhedra_around[1], old_vertex_id );
                }
            }
            reset_polyhedra_around_vertex( old_vertex_id );
        }

        if( solid_mesh_.are_edges_enabled()
            || solid_mesh_.are_facets_enabled() )
        {
            update_edge_and_facet(
                solid_mesh_, *this, polyhedron_vertex, new_vertex_id );
        }
        update_polyhedron_vertex( polyhedron_vertex, new_vertex_id );
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::update_polyhedron_vertices(
        absl::Span< const index_t > old2new )
    {
        // Vertex storage (polyhedron around vertex and polyhedra around
        // vertex caches) has already been deleted/permuted: links are
        // PolyhedronVertex and remain valid, isolated vertices stay isolated.
        check_no_polyhedron_to_delete( solid_mesh_, old2new );
        // Each vertex is linked to its last polyhedron, once: every link has a
        // cost when the polyhedra around the vertex are in cache.
        std::vector< bool > is_linked( old2new.size(), false );
        for( const auto p : ReverseRange{ solid_mesh_.nb_polyhedra() } )
        {
            for( const auto v :
                LReverseRange{ solid_mesh_.nb_polyhedron_vertices( p ) } )
            {
                const PolyhedronVertex id{ p, v };
                const auto old_vertex = solid_mesh_.polyhedron_vertex( id );
                const auto new_vertex = old2new[old_vertex];
                OpenGeodeMeshException::check_assertion( new_vertex != NO_ID,
                    "[SolidMeshBuilder::update_polyhedron_vertices] No "
                    "more polyhedra with vertices to delete should remain at "
                    "this point" );
                if( new_vertex == old_vertex )
                {
                    continue;
                }
                if( is_linked[new_vertex] )
                {
                    do_set_polyhedron_vertex( id, new_vertex );
                }
                else
                {
                    update_polyhedron_vertex( id, new_vertex );
                    is_linked[new_vertex] = true;
                }
            }
        }
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::update_polyhedron_vertex(
        const PolyhedronVertex& polyhedron_vertex, index_t vertex_id )
    {
        check_polyhedron_id( solid_mesh_, polyhedron_vertex.polyhedron_id );
        check_polyhedron_vertex_id( solid_mesh_,
            polyhedron_vertex.polyhedron_id, polyhedron_vertex.vertex_id );
        OpenGeodeMeshException::check_assertion(
            vertex_id < solid_mesh_.nb_vertices(),
            "[SolidMeshBuilder::update_polyhedron_vertex] Accessing a "
            "vertex that does not exist" );
        associate_polyhedron_vertex_to_vertex( polyhedron_vertex, vertex_id );
        do_set_polyhedron_vertex( polyhedron_vertex, vertex_id );
    }

    template < index_t dimension >
    index_t SolidMeshBuilder< dimension >::create_polyhedron(
        absl::Span< const index_t > vertices,
        absl::Span< const std::vector< local_index_t > > facets )
    {
        OpenGeodeMeshException::check_exception( vertices.size() < NO_LID,
            nullptr, OpenGeodeException::TYPE::data,
            "[SolidMeshBuilder::create_polyhedron] Too many vertices: ",
            vertices.size() );
        for( const auto vertex : vertices )
        {
            OpenGeodeMeshException::check_exception(
                vertex < solid_mesh_.nb_vertices(), nullptr,
                OpenGeodeException::TYPE::data,
                "[SolidMeshBuilder::create_polyhedron] Invalid vertex index ",
                vertex, " (nb vertices: ", solid_mesh_.nb_vertices(), ")" );
        }
        for( const auto& facet : facets )
        {
            for( const auto vertex : facet )
            {
                OpenGeodeMeshException::check_exception(
                    vertex < vertices.size(), nullptr,
                    OpenGeodeException::TYPE::data,
                    "[SolidMeshBuilder::create_polyhedron] Invalid facet "
                    "vertex index ",
                    vertex, " (nb polyhedron vertices: ", vertices.size(),
                    ")" );
            }
        }
        check_polyhedron_definition( vertices, facets );
        const auto added_polyhedron = solid_mesh_.nb_polyhedra();
        solid_mesh_.polyhedron_attribute_manager().resize(
            added_polyhedron + 1 );
        for( const auto v : LIndices{ vertices } )
        {
            associate_polyhedron_vertex_to_vertex(
                { added_polyhedron, v }, vertices[v] );
        }
        do_create_polyhedron( vertices, facets );
        if( solid_mesh_.are_edges_enabled() )
        {
            auto edges = edges_builder();
            for( auto&& edge_vertices :
                solid_mesh_.polyhedron_edges_vertices( added_polyhedron ) )
            {
                edges.find_or_create_edge( std::move( edge_vertices ) );
            }
        }
        if( solid_mesh_.are_facets_enabled() )
        {
            auto builder = facets_builder();
            for( auto&& facet_vertices :
                solid_mesh_.polyhedron_facets_vertices( added_polyhedron ) )
            {
                builder.find_or_create_facet( std::move( facet_vertices ) );
            }
        }
        return added_polyhedron;
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::check_polyhedron_definition(
        absl::Span< const index_t > /*vertices*/,
        absl::Span< const std::vector< local_index_t > > /*facets*/ ) const
    {
    }

    template < index_t dimension >
    std::vector< PolyhedronFacetVertices >
        SolidMeshBuilder< dimension >::get_polyhedron_facet_vertices(
            absl::Span< const index_t > vertices,
            absl::Span< const std::vector< index_t > > facets ) const
    {
        std::vector< PolyhedronFacetVertices > polyhedron_facet_vertices(
            facets.size() );
        for( const auto f : Indices{ facets } )
        {
            polyhedron_facet_vertices[f].resize( facets[f].size() );
            for( const auto v : Indices{ facets[f] } )
            {
                OpenGeodeMeshException::check_assertion(
                    facets[f][v] < vertices.size(),
                    "[SolidMeshBuilder::get_polyhedron_facet_vertices] "
                    "Wrong facet definition" );
                polyhedron_facet_vertices[f][v] = vertices[facets[f][v]];
            }
        }
        return polyhedron_facet_vertices;
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::reset_polyhedra_around_vertex(
        index_t vertex_id )
    {
        solid_mesh_.reset_polyhedra_around_vertex(
            vertex_id, typename SolidMesh< dimension >::SolidMeshKey{} );
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::associate_polyhedron_vertex_to_vertex(
        const PolyhedronVertex& polyhedron_vertex, index_t vertex_id )
    {
        OpenGeodeMeshException::check_assertion(
            polyhedron_vertex.polyhedron_id != NO_ID,
            "[SolidMeshBuilder::associate_polyhedron_vertex_to_vertex] "
            "PolyhedronVertex invalid" );
        OpenGeodeMeshException::check_assertion(
            polyhedron_vertex.vertex_id != NO_ID,
            "[SolidMeshBuilder::associate_polyhedron_vertex_to_vertex] "
            "PolyhedronVertex invalid" );
        solid_mesh_.associate_polyhedron_vertex_to_vertex( polyhedron_vertex,
            vertex_id, typename SolidMesh< dimension >::SolidMeshKey{} );
    }

    template < index_t dimension >
    void
        SolidMeshBuilder< dimension >::disassociate_polyhedron_vertex_to_vertex(
            index_t vertex_id )
    {
        solid_mesh_.associate_polyhedron_vertex_to_vertex( PolyhedronVertex{},
            vertex_id, typename SolidMesh< dimension >::SolidMeshKey{} );
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::do_delete_vertices(
        const std::vector< bool >& to_delete,
        absl::Span< const index_t > old2new )
    {
        solid_mesh_.delete_vertex_storage(
            to_delete, typename SolidMesh< dimension >::SolidMeshKey{} );
        update_polyhedron_vertices( old2new );
        if( solid_mesh_.are_facets_enabled() )
        {
            facets_builder().update_facet_vertices( old2new );
        }
        if( solid_mesh_.are_edges_enabled() )
        {
            edges_builder().update_edge_vertices( old2new );
        }
        do_delete_solid_vertices( to_delete, old2new );
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::do_resize_vertex_storage(
        index_t nb_vertices )
    {
        solid_mesh_.resize_vertex_storage(
            nb_vertices, typename SolidMesh< dimension >::SolidMeshKey{} );
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::do_permute_vertices(
        absl::Span< const index_t > permutation,
        absl::Span< const index_t > old2new )
    {
        solid_mesh_.permute_vertex_storage(
            permutation, typename SolidMesh< dimension >::SolidMeshKey{} );
        update_polyhedron_vertices( old2new );
        if( solid_mesh_.are_facets_enabled() )
        {
            facets_builder().update_facet_vertices( old2new );
        }
        if( solid_mesh_.are_edges_enabled() )
        {
            edges_builder().update_edge_vertices( old2new );
        }
        do_permute_solid_vertices( permutation, old2new );
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::set_polyhedron_adjacent(
        const PolyhedronFacet& polyhedron_facet, index_t adjacent_id )
    {
        check_polyhedron_id( solid_mesh_, polyhedron_facet.polyhedron_id );
        check_polyhedron_facet_id( solid_mesh_, polyhedron_facet.polyhedron_id,
            polyhedron_facet.facet_id );
        OpenGeodeMeshException::check_assertion(
            adjacent_id < solid_mesh_.nb_polyhedra(),
            "[SolidMeshBuilder::set_polyhedron_adjacent] Accessing a "
            "polyhedron that does not exist" );
        reset_polyhedra_around_facet_vertices(
            solid_mesh_, *this, polyhedron_facet );
        do_set_polyhedron_adjacent( polyhedron_facet, adjacent_id );
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::unset_polyhedron_adjacent(
        const PolyhedronFacet& polyhedron_facet )
    {
        check_polyhedron_id( solid_mesh_, polyhedron_facet.polyhedron_id );
        check_polyhedron_facet_id( solid_mesh_, polyhedron_facet.polyhedron_id,
            polyhedron_facet.facet_id );
        reset_polyhedra_around_facet_vertices(
            solid_mesh_, *this, polyhedron_facet );
        do_unset_polyhedron_adjacent( polyhedron_facet );
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::compute_polyhedron_adjacencies()
    {
        absl::FixedArray< index_t > polyhedra_to_connect(
            solid_mesh_.nb_polyhedra() );
        absl::c_iota( polyhedra_to_connect, 0 );
        compute_polyhedron_adjacencies( polyhedra_to_connect );
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::compute_polyhedron_adjacencies(
        absl::Span< const index_t > polyhedra_to_connect )
    {
        using Facet = detail::VertexCycle< PolyhedronFacetVertices >;
        absl::flat_hash_map< Facet, absl::InlinedVector< PolyhedronFacet, 2 > >
            facets;
        for( const auto polyhedron : polyhedra_to_connect )
        {
            for( const auto f :
                LRange{ solid_mesh_.nb_polyhedron_facets( polyhedron ) } )
            {
                const PolyhedronFacet facet{ polyhedron, f };
                if( !solid_mesh_.is_polyhedron_facet_on_border( facet ) )
                {
                    continue;
                }
                facets[Facet{ solid_mesh_.polyhedron_facet_vertices( facet ) }]
                    .push_back( facet );
            }
        }
        for( const auto& [vertices, polyhedron_facets] : facets )
        {
            // Non-manifold facets (shared by more than 2 polyhedra) are
            // left on border: there is no consistent way to pair them.
            if( polyhedron_facets.size() != 2 )
            {
                continue;
            }
            // Both facets have the same vertices
            solid_mesh_.reset_polyhedra_around_vertices( vertices.vertices(),
                typename SolidMesh< dimension >::SolidMeshKey{} );
            do_set_polyhedron_adjacent(
                polyhedron_facets[0], polyhedron_facets[1].polyhedron_id );
            do_set_polyhedron_adjacent(
                polyhedron_facets[1], polyhedron_facets[0].polyhedron_id );
        }
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::remove_polyhedra_edges(
        const std::vector< bool >& to_delete )
    {
        auto edges = edges_builder();
        for( const auto p : Range{ solid_mesh_.nb_polyhedra() } )
        {
            if( !to_delete[p] )
            {
                continue;
            }
            for( auto&& edge : solid_mesh_.polyhedron_edges_vertices( p ) )
            {
                edges.remove_edge( std::move( edge ) );
            }
        }
    }

    template < index_t dimension >
    SolidEdgesBuilder< dimension >
        SolidMeshBuilder< dimension >::edges_builder()
    {
        return SolidEdgesBuilder< dimension >{ solid_mesh_.edges(
            typename SolidMesh< dimension >::SolidMeshKey{} ) };
    }

    template < index_t dimension >
    std::vector< index_t > SolidMeshBuilder< dimension >::delete_polyhedra(
        const std::vector< bool >& to_delete )
    {
        OpenGeodeMeshException::check_exception(
            to_delete.size() == solid_mesh_.nb_polyhedra(), nullptr,
            OpenGeodeException::TYPE::data,
            "[SolidMeshBuilder::delete_polyhedra] to_delete should have one "
            "value per polyhedron" );
        const auto old2new = mapping_after_deletion( to_delete );
        if( absl::c_find( to_delete, true ) == to_delete.end() )
        {
            return old2new;
        }
        if( solid_mesh_.are_facets_enabled() )
        {
            remove_polyhedra_facets( to_delete );
        }
        if( solid_mesh_.are_edges_enabled() )
        {
            remove_polyhedra_edges( to_delete );
        }
        update_polyhedron_around_vertices_from_polyhedron(
            solid_mesh_, *this, old2new );
        update_polyhedron_adjacencies( old2new );
        solid_mesh_.polyhedron_attribute_manager().delete_elements( to_delete );
        do_delete_polyhedra( to_delete, old2new );
        return old2new;
    }

    template < index_t dimension >
    std::vector< index_t > SolidMeshBuilder< dimension >::permute_polyhedra(
        absl::Span< const index_t > permutation )
    {
        OpenGeodeMeshException::check_exception(
            permutation.size() == solid_mesh_.nb_polyhedra(), nullptr,
            OpenGeodeException::TYPE::data,
            "[SolidMeshBuilder::permute_polyhedra] permutation should have one "
            "value per polyhedron" );
        const auto old2new = old2new_permutation( permutation );
        update_polyhedron_around_vertices_from_polyhedron(
            solid_mesh_, *this, old2new );
        update_polyhedron_adjacencies( old2new );
        solid_mesh_.polyhedron_attribute_manager().permute_elements(
            permutation );
        do_permute_polyhedra( permutation, old2new );
        return old2new;
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::remove_polyhedra_facets(
        const std::vector< bool >& to_delete )
    {
        auto facets = facets_builder();
        for( const auto p : Range{ solid_mesh_.nb_polyhedra() } )
        {
            if( to_delete[p] )
            {
                for( auto&& facet :
                    solid_mesh_.polyhedron_facets_vertices( p ) )
                {
                    facets.remove_facet( std::move( facet ) );
                }
            }
        }
    }

    template < index_t dimension >
    SolidFacetsBuilder< dimension >
        SolidMeshBuilder< dimension >::facets_builder()
    {
        return SolidFacetsBuilder< dimension >{ solid_mesh_.facets(
            typename SolidMesh< dimension >::SolidMeshKey{} ) };
    }

    template < index_t dimension >
    std::vector< index_t >
        SolidMeshBuilder< dimension >::delete_isolated_vertices()
    {
        std::vector< bool > to_delete( solid_mesh_.nb_vertices(), false );
        for( const auto v : Range{ solid_mesh_.nb_vertices() } )
        {
            to_delete[v] = !solid_mesh_.polyhedron_around_vertex( v );
        }
        return delete_vertices( to_delete );
    }

    template < index_t dimension >
    index_t SolidMeshBuilder< dimension >::create_point(
        Point< dimension > point )
    {
        const auto added_vertex = solid_mesh_.nb_vertices();
        create_vertex();
        this->set_point( added_vertex, std::move( point ) );
        return added_vertex;
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::update_polyhedron_info(
        index_t polyhedron_id, absl::Span< const index_t > vertices )
    {
        local_index_t vertex_id{ 0 };
        for( const auto& vertex : vertices )
        {
            this->associate_polyhedron_vertex_to_vertex(
                { polyhedron_id, vertex_id++ }, vertex );
        }
        if( solid_mesh_.are_facets_enabled() )

        {
            auto facets = this->facets_builder();
            for( auto&& facet_vertices :
                solid_mesh_.polyhedron_facets_vertices( polyhedron_id ) )
            {
                facets.find_or_create_facet( facet_vertices );
            }
        }
        if( solid_mesh_.are_edges_enabled() )
        {
            auto edges = this->edges_builder();
            for( auto&& edge_vertices :
                solid_mesh_.polyhedron_edges_vertices( polyhedron_id ) )
            {
                edges.find_or_create_edge( edge_vertices );
            }
        }
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::update_polyhedron_adjacencies(
        absl::Span< const index_t > old2new )
    {
        for( const auto p : Range{ solid_mesh_.nb_polyhedra() } )
        {
            if( old2new[p] == NO_ID )
            {
                continue;
            }
            for( const auto f :
                LRange{ solid_mesh_.nb_polyhedron_facets( p ) } )
            {
                const PolyhedronFacet id{ p, f };
                if( const auto adj = solid_mesh_.polyhedron_adjacent( id ) )
                {
                    const auto new_adjacent = old2new[adj.value()];
                    if( new_adjacent == adj.value() )
                    {
                        continue;
                    }
                    if( new_adjacent == NO_ID )
                    {
                        do_unset_polyhedron_adjacent( id );
                    }
                    else
                    {
                        do_set_polyhedron_adjacent( id, new_adjacent );
                    }
                }
            }
        }
    }

    template < index_t dimension >
    void SolidMeshBuilder< dimension >::copy(
        const SolidMesh< dimension >& solid_mesh )
    {
        OpenGeodeMeshException::check_exception(
            solid_mesh_.nb_vertices() == 0 && solid_mesh_.nb_polyhedra() == 0,
            nullptr, OpenGeodeException::TYPE::data,
            "[SolidMeshBuilder::copy] Cannot copy a mesh into an already "
            "initialized mesh." );
        if( solid_mesh_.are_edges_enabled() )
        {
            OpenGeodeMeshException::check_exception(
                solid_mesh_.edges().nb_edges() == 0, nullptr,
                OpenGeodeException::TYPE::data,
                "[SolidMeshBuilder::copy] Cannot copy a mesh into an already "
                "initialized mesh." );
            solid_mesh_.disable_edges();
        }
        if( solid_mesh_.are_facets_enabled() )
        {
            OpenGeodeMeshException::check_exception(
                solid_mesh_.facets().nb_facets() == 0, nullptr,
                OpenGeodeException::TYPE::data,
                "[SolidMeshBuilder::copy] Cannot copy a mesh into an already "
                "initialized mesh." );
            solid_mesh_.disable_facets();
        }
        VertexSetBuilder::copy( solid_mesh );
        this->copy_coordinate_reference_systems(
            solid_mesh, solid_mesh_.vertex_attribute_manager() );
        copy_polyhedra( solid_mesh, *this );
        solid_mesh_.polyhedron_attribute_manager().copy(
            solid_mesh.polyhedron_attribute_manager() );
        if( solid_mesh.are_edges_enabled() )
        {
            solid_mesh_.copy_edges(
                solid_mesh, typename SolidMesh< dimension >::SolidMeshKey{} );
        }
        if( solid_mesh.are_facets_enabled() )
        {
            solid_mesh_.copy_facets(
                solid_mesh, typename SolidMesh< dimension >::SolidMeshKey{} );
        }
    }

    template class opengeode_mesh_api SolidMeshBuilder< 3 >;
} // namespace geode
