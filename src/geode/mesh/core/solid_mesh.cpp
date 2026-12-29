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
#include <atomic>
#include <memory>
#include <stack>

#include <geode/mesh/core/solid_mesh.hpp>

#include <stack>

#include <absl/container/flat_hash_map.h>
#include <absl/container/flat_hash_set.h>
#include <absl/hash/hash.h>
#include <absl/synchronization/mutex.h>

#include <bitsery/brief_syntax/array.h>

#include <geode/basic/algorithm.hpp>
#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/cached_value.hpp>
#include <geode/basic/permutation.hpp>
#include <geode/basic/pimpl_impl.hpp>
#include <geode/basic/uuid.hpp>

#include <geode/geometry/basic_objects/plane.hpp>
#include <geode/geometry/basic_objects/tetrahedron.hpp>
#include <geode/geometry/basic_objects/triangle.hpp>
#include <geode/geometry/bounding_box.hpp>
#include <geode/geometry/distance.hpp>
#include <geode/geometry/mensuration.hpp>
#include <geode/geometry/vector.hpp>

#include <geode/mesh/builder/solid_edges_builder.hpp>
#include <geode/mesh/builder/solid_facets_builder.hpp>
#include <geode/mesh/builder/solid_mesh_builder.hpp>
#include <geode/mesh/builder/triangulated_surface_builder.hpp>
#include <geode/mesh/core/bitsery_archive.hpp>
#include <geode/mesh/core/detail/legacy_attributes.hpp>
#include <geode/mesh/core/detail/vertex_cycle.hpp>
#include <geode/mesh/core/internal/solid_mesh_impl.hpp>
#include <geode/mesh/core/mesh_factory.hpp>
#include <geode/mesh/core/polyhedral_solid.hpp>
#include <geode/mesh/core/regular_grid_solid.hpp>
#include <geode/mesh/core/solid_edges.hpp>
#include <geode/mesh/core/solid_facets.hpp>
#include <geode/mesh/core/texture3d.hpp>
#include <geode/mesh/core/texture_storage.hpp>
#include <geode/mesh/core/triangulated_surface.hpp>
#include <geode/mesh/io/triangulated_surface_output.hpp>

namespace
{
    template < geode::index_t dimension >
    void check_vertex_id( const geode::SolidMesh< dimension >& solid,
        const geode::index_t vertex_id )
    {
        geode_unused( solid );
        geode_unused( vertex_id );
        geode::OpenGeodeMeshException::check_assertion(
            vertex_id < solid.nb_vertices(),
            "[check_vertex_id] Trying to access an invalid vertex" );
    }

    template < geode::index_t dimension >
    void check_facet_id( const geode::SolidMesh< dimension >& solid,
        const geode::index_t facet_id )
    {
        geode_unused( solid );
        geode_unused( facet_id );
        geode::OpenGeodeMeshException::check_assertion(
            facet_id < solid.nb_facets(),
            "[check_facet_id] Trying to access an invalid facet" );
    }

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
        const geode::local_index_t facet_id,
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
    geode::local_index_t get_vertex_id_in_polyhedron_facet(
        const geode::SolidMesh< dimension >& solid,
        const geode::PolyhedronFacet& facet,
        geode::index_t vertex_id )
    {
        for( const auto v :
            geode::LRange{ solid.nb_polyhedron_facet_vertices( facet ) } )
        {
            if( solid.polyhedron_facet_vertex( { facet, v } ) == vertex_id )
            {
                return v;
            }
        }
        return geode::NO_LID;
    }

    template < geode::index_t dimension >
    std::tuple< geode::PolyhedraAroundEdge, bool > propagate_around_edge(
        const geode::SolidMesh< dimension >& solid,
        geode::PolyhedronFacet facet,
        const std::array< geode::index_t, 2 >& edge_vertices )
    {
        std::tuple< geode::PolyhedraAroundEdge, bool > result;
        auto& [polyhedra_around_edge, found] = result;
        const auto first_polyhedron = facet.polyhedron_id;
        geode::index_t safety_count{ 0 };
        constexpr geode::index_t MAX_SAFETY_COUNT{ 1000 };
        do
        {
            safety_count++;
            const auto adj = solid.polyhedron_adjacent_facet( facet );
            if( !adj )
            {
                found = false;
                return result;
            }
            const auto adj_facet = adj.value();
            polyhedra_around_edge.push_back( adj_facet.polyhedron_id );
            bool next_facet_found{ false };
            for( const auto f : geode::LRange{
                     solid.nb_polyhedron_facets( adj_facet.polyhedron_id ) } )
            {
                if( adj_facet.facet_id == f )
                {
                    continue;
                }
                if( solid.is_edge_in_polyhedron_facet(
                        { adj_facet.polyhedron_id, f }, edge_vertices ) )
                {
                    facet = { adj_facet.polyhedron_id, f };
                    next_facet_found = true;
                    break;
                }
            }
            if( !next_facet_found )
            {
                // The adjacent polyhedron does not contain the edge (e.g.
                // adjacency through a facet subset): the walk cannot go on.
                found = false;
                return result;
            }
        } while( facet.polyhedron_id != first_polyhedron
                 && safety_count < MAX_SAFETY_COUNT );
        geode::OpenGeodeMeshException::check_exception(
            safety_count < MAX_SAFETY_COUNT,
            solid.edge_barycenter( edge_vertices ),
            geode::OpenGeodeException::TYPE::data,
            "[SolidMesh::propagate_around_edge] Solid ",
            solid.name().value_or( solid.id().string() ),
            ": too many polyhedra around edge ", edge_vertices[0], " ",
            edge_vertices[1], " (", solid.point( edge_vertices[0] ).string(),
            " ", solid.point( edge_vertices[1] ).string(),
            "). This is probably related to a bug in the polyhedron "
            "adjacencies." );
        found = true;
        return result;
    }

    template < geode::index_t dimension >
    std::optional< geode::index_t > first_polyhedron_around_edge(
        const geode::SolidMesh< dimension >& solid,
        const std::array< geode::index_t, 2 >& vertices )
    {
        for( const auto v : geode::LRange{ 2 } )
        {
            const auto other_vertex = vertices[1 - v];
            for( const auto& polyhedron :
                solid.polyhedra_around_vertex( vertices[v] ) )
            {
                if( !solid.vertex_in_polyhedron(
                        polyhedron.polyhedron_id, other_vertex ) )
                {
                    continue;
                }
                for( const auto& edge_vertices :
                    solid.polyhedron_edges_vertices(
                        polyhedron.polyhedron_id ) )
                {
                    if( vertices == edge_vertices
                        || ( vertices[0] == edge_vertices[1]
                             && vertices[1] == edge_vertices[0] ) )
                    {
                        return polyhedron.polyhedron_id;
                    }
                }
            }
        }
        return std::nullopt;
    }

    template < geode::index_t dimension >
    bool is_edge_on_facet_border( const geode::SolidMesh< dimension >& solid,
        const std::array< geode::index_t, 2 >& vertices,
        geode::index_t polyhedron )
    {
        for( const auto facet :
            solid.polyhedron_facets_on_border( polyhedron ) )
        {
            if( solid.is_edge_in_polyhedron_facet( facet, vertices ) )
            {
                return true;
            }
        }
        return false;
    }

    template < geode::index_t dimension >
    geode::internal::PolyhedraAroundVertexImpl compute_polyhedra_around_vertex(
        const geode::SolidMesh< dimension >& solid,
        const geode::index_t& vertex_id,
        const std::optional< geode::PolyhedronVertex >& first_polyhedron )
    {
        if( !first_polyhedron )
        {
            return { {}, false };
        }
        geode::OpenGeodeMeshException::check_assertion(
            solid.polyhedron_vertex( first_polyhedron.value() ) == vertex_id,
            "[SolidMesh::compute_polyhedra_around_vertex] Wrong polyhedron "
            "around vertex" );
        geode::index_t safety_count{ 0 };
        constexpr geode::index_t MAX_SAFETY_COUNT{ 40000 };
        geode::internal::PolyhedraAroundVertexImpl result;
        result.vertex_is_on_border = false;
        absl::flat_hash_set< geode::index_t > polyhedra_visited;
        polyhedra_visited.reserve( 20 );
        std::stack< geode::PolyhedronVertex > S;
        S.push( first_polyhedron.value() );
        polyhedra_visited.insert( first_polyhedron->polyhedron_id );
        while( !S.empty() && safety_count < MAX_SAFETY_COUNT )
        {
            safety_count++;
            result.polyhedra.push_back( S.top() );
            const auto& polyhedron_vertex_id = result.polyhedra.back();
            S.pop();

            for( const auto& polyhedron_facet :
                solid.polyhedron_vertex_facets( polyhedron_vertex_id ) )
            {
                const auto adj_polyhedron =
                    solid.polyhedron_adjacent( polyhedron_facet );
                if( !adj_polyhedron )
                {
                    result.vertex_is_on_border = true;
                    continue;
                }
                const auto p_adj = adj_polyhedron.value();
                if( !polyhedra_visited.insert( p_adj ).second )
                {
                    continue;
                }
                if( const auto v_adj =
                        solid.vertex_in_polyhedron( p_adj, vertex_id ) )
                {
                    S.emplace( p_adj, v_adj.value() );
                }
            }
        }
        geode::OpenGeodeMeshException::check_exception(
            safety_count < MAX_SAFETY_COUNT, solid.point( vertex_id ),
            geode::OpenGeodeException::TYPE::data,
            "[SolidMesh::compute_polyhedra_around_vertex] Solid ",
            solid.name().value_or( solid.id().string() ),
            ": Too many polyhedra around vertex ", vertex_id, " (",
            solid.point( vertex_id ).string(),
            "). This is probably related to a bug in the polyhedra "
            "adjacencies." );
        return result;
    }

    template < geode::index_t dimension >
    std::optional< geode::PolyhedronFacet > polyhedron_facet_from_vertices(
        const geode::SolidMesh< dimension >& mesh,
        const geode::detail::VertexCycle< geode::PolyhedronFacetVertices >&
            vertices,
        geode::index_t polyhedron_id )
    {
        for( const auto f :
            geode::LRange{ mesh.nb_polyhedron_facets( polyhedron_id ) } )
        {
            std::optional< geode::PolyhedronFacet > facet{ std::in_place,
                polyhedron_id, f };
            geode::detail::VertexCycle< geode::PolyhedronFacetVertices >
                cur_vertices{ mesh.polyhedron_facet_vertices( facet.value() ) };
            if( vertices == cur_vertices )
            {
                return facet;
            }
        }
        return std::nullopt;
    }

    template < geode::index_t dimension >
    std::optional< geode::Vector3D > facet_normal_from_vertices(
        const geode::SolidMesh< dimension >& solid,
        const geode::PolyhedronFacetVertices& facet_vertices )
    {
        if( facet_vertices.size() < 3 )
        {
            return std::nullopt;
        }
        geode::Vector3D normal{ { 0, 0, 0 } };
        const auto& p0 = solid.point( facet_vertices[0] );
        for( const auto v : geode::LRange{ 2, facet_vertices.size() } )
        {
            const auto& p1 = solid.point( facet_vertices[v - 1] );
            const auto& p2 = solid.point( facet_vertices[v] );
            if( const auto triangle_normal =
                    geode::Triangle3D{ p0, p1, p2 }.normal() )
            {
                normal += triangle_normal.value();
            }
        }
        // Sum of unit normals: its length is scale independent
        const auto length = normal.length();
        if( length <= geode::GLOBAL_EPSILON )
        {
            return std::nullopt;
        }
        return normal / length;
    }

    template < geode::index_t dimension >
    double facet_area_from_vertices( const geode::SolidMesh< dimension >& solid,
        const geode::PolyhedronFacetVertices& facet_vertices,
        const geode::Vector3D& direction )
    {
        if( facet_vertices.size() < 3 )
        {
            return 0.;
        }
        double area{ 0. };
        const auto& p1 = solid.point( facet_vertices[0] );
        for( const auto i : geode::LRange{ 1, facet_vertices.size() - 1 } )
        {
            const auto& p2 = solid.point( facet_vertices[i] );
            const auto& p3 = solid.point( facet_vertices[i + 1] );
            area += geode::triangle_signed_area( { p1, p2, p3 }, direction );
        }
        return area;
    }

} // namespace

namespace geode
{
    namespace internal
    {
        /*!
         * Per-vertex storage of the polyhedra around vertex cache. The cached
         * values (~190 bytes each) are only allocated the first time a vertex
         * is queried: an unqueried vertex costs one pointer. Allocation is
         * lock-free (atomic compare-exchange), and each allocated value keeps
         * the CachedValue semantics for concurrent const reads.
         */
        class LazyPolyhedraAroundVertexCache
        {
            using Cached = geode::CachedValue< PolyhedraAroundVertexImpl >;

            class Slot
            {
            public:
                Slot() = default;
                Slot( const Slot& ) = delete;
                Slot& operator=( const Slot& ) = delete;
                // Moves only happen while the mesh is modified (no concurrent
                // reads): relaxed accesses are enough.
                Slot( Slot&& other ) noexcept
                    : value_{ other.value_.load( std::memory_order_relaxed ) }
                {
                    other.value_.store( nullptr, std::memory_order_relaxed );
                }
                Slot& operator=( Slot&& other ) noexcept
                {
                    if( this != &other )
                    {
                        delete value_.load( std::memory_order_relaxed );
                        value_.store(
                            other.value_.load( std::memory_order_relaxed ),
                            std::memory_order_relaxed );
                        other.value_.store(
                            nullptr, std::memory_order_relaxed );
                    }
                    return *this;
                }
                ~Slot()
                {
                    delete value_.load( std::memory_order_relaxed );
                }

                const Cached& get() const
                {
                    auto* value = value_.load( std::memory_order_acquire );
                    if( value != nullptr )
                    {
                        return *value;
                    }
                    auto created = std::make_unique< Cached >();
                    if( value_.compare_exchange_strong( value, created.get(),
                            std::memory_order_acq_rel,
                            std::memory_order_acquire ) )
                    {
                        return *created.release();
                    }
                    return *value;
                }

                const Cached* find_computed() const
                {
                    const auto* value =
                        value_.load( std::memory_order_acquire );
                    return value != nullptr && value->computed() ? value
                                                                 : nullptr;
                }

                void reset()
                {
                    // Vertices are often reset several times in a row: testing
                    // the flag is cheaper than writing it
                    if( const auto* value = find_computed() )
                    {
                        value->reset();
                    }
                }

            private:
                mutable std::atomic< Cached* > value_{ nullptr };
            };

        public:
            void resize( geode::index_t nb_vertices )
            {
                slots_.resize( nb_vertices );
            }

            const Cached& operator[]( geode::index_t vertex_id ) const
            {
                return slots_[vertex_id].get();
            }

            /*!
             * Return nullptr if the value is not computed. Never allocates.
             */
            const Cached* find_computed( geode::index_t vertex_id ) const
            {
                return slots_[vertex_id].find_computed();
            }

            void reset( geode::index_t vertex_id )
            {
                slots_[vertex_id].reset();
            }

            void delete_elements( const std::vector< bool >& to_delete )
            {
                geode::delete_vector_elements( to_delete, slots_ );
            }

            void permute_elements(
                absl::Span< const geode::index_t > permutation )
            {
                geode::permute( slots_, permutation );
            }

        private:
            std::vector< Slot > slots_;
        };
    } // namespace internal
} // namespace geode

namespace geode
{
    PolyhedronVertex::PolyhedronVertex( const PolyhedronFacet& facet )
        : polyhedron_id( facet.polyhedron_id ), vertex_id( facet.facet_id )
    {
    }

    PolyhedronFacet::PolyhedronFacet( const PolyhedronVertex& vertex )
        : polyhedron_id( vertex.polyhedron_id ), facet_id( vertex.vertex_id )
    {
    }

    template < typename Archive >
    void PolyhedronVertex::serialize( Archive& serializer )
    {
        static const Growable< Archive, PolyhedronVertex > growable{
            { []( Archive& archive, PolyhedronVertex& polyhedron_vertex ) {
                 archive.value4b( polyhedron_vertex.polyhedron_id );
                 index_t value{ NO_ID };
                 archive.value4b( value );
                 polyhedron_vertex.vertex_id = value;
             },
                []( Archive& archive, PolyhedronVertex& polyhedron_vertex ) {
                    archive.value4b( polyhedron_vertex.polyhedron_id );
                    archive.value1b( polyhedron_vertex.vertex_id );
                } }
        };
        serializer.ext( *this, growable );
    }

    template < typename Archive >
    void PolyhedronFacet::serialize( Archive& serializer )
    {
        static const Growable< Archive, PolyhedronFacet > growable{
            { []( Archive& archive, PolyhedronFacet& polyhedron_facet ) {
                 archive.value4b( polyhedron_facet.polyhedron_id );
                 index_t value{ NO_ID };
                 archive.value4b( value );
                 polyhedron_facet.facet_id = value;
             },
                []( Archive& archive, PolyhedronFacet& polyhedron_facet ) {
                    archive.value4b( polyhedron_facet.polyhedron_id );
                    archive.value1b( polyhedron_facet.facet_id );
                } }
        };
        serializer.ext( *this, growable );
    }

    template < typename Archive >
    void PolyhedronFacetVertex::serialize( Archive& serializer )
    {
        static const Growable< Archive, PolyhedronFacetVertex > growable{
            { []( Archive& archive,
                  PolyhedronFacetVertex& polyhedron_facet_vertex ) {
                 archive.object( polyhedron_facet_vertex.polyhedron_facet );
                 index_t value{ NO_ID };
                 archive.value4b( value );
                 polyhedron_facet_vertex.vertex_id = value;
             },
                []( Archive& archive,
                    PolyhedronFacetVertex& polyhedron_facet_vertex ) {
                    archive.object( polyhedron_facet_vertex.polyhedron_facet );
                    archive.value1b( polyhedron_facet_vertex.vertex_id );
                } }
        };
        serializer.ext( *this, growable );
    }

    template < typename Archive >
    void PolyhedronFacetEdge::serialize( Archive& serializer )
    {
        static const Growable< Archive, PolyhedronFacetEdge > growable{
            { []( Archive& archive,
                  PolyhedronFacetEdge& polyhedron_facet_edge ) {
                 archive.object( polyhedron_facet_edge.polyhedron_facet );
                 index_t value{ NO_ID };
                 archive.value4b( value );
                 polyhedron_facet_edge.edge_id = value;
             },
                []( Archive& archive,
                    PolyhedronFacetEdge& polyhedron_facet_edge ) {
                    archive.object( polyhedron_facet_edge.polyhedron_facet );
                    archive.value1b( polyhedron_facet_edge.edge_id );
                } }
        };
        serializer.ext( *this, growable );
    }

    template < index_t dimension >
    class SolidMesh< dimension >::Impl
    {
        friend class bitsery::Access;
        using CachedPolyhedra =
            CachedValue< internal::PolyhedraAroundVertexImpl >;

    public:
        VerticesAroundVertex vertices_around_vertex(
            const SolidMesh< dimension >& mesh, index_t vertex_id ) const
        {
            VerticesAroundVertex result;
            for( const auto& poly_vertex :
                mesh.polyhedra_around_vertex( vertex_id ) )
            {
                for( const auto& poly_edge : mesh.polyhedron_edges_vertices(
                         poly_vertex.polyhedron_id ) )
                {
                    if( poly_edge[0] == vertex_id )
                    {
                        if( absl::c_find( result, poly_edge[1] )
                            == result.end() )
                        {
                            result.push_back( poly_edge[1] );
                        }
                    }
                    else if( poly_edge[1] == vertex_id )
                    {
                        if( absl::c_find( result, poly_edge[0] )
                            == result.end() )
                        {
                            result.push_back( poly_edge[0] );
                        }
                    }
                }
            }
            return result;
        }

        std::optional< PolyhedronVertex > polyhedron_around_vertex(
            index_t vertex_id ) const
        {
            const auto& value = polyhedron_around_vertex_[vertex_id];
            if( value.polyhedron_id != NO_ID )
            {
                return value;
            }
            return std::nullopt;
        }

        double polyhedron_minimum_height(
            const geode::SolidMesh< dimension >& mesh,
            const index_t polyhedron_id ) const
        {
            double max_area{ 0. };
            std::optional< Vector3D > normal;
            PolyhedronFacetVertices facet_vertices;
            for( const auto f :
                LRange{ mesh.nb_polyhedron_facets( polyhedron_id ) } )
            {
                auto cur_vertices =
                    mesh.polyhedron_facet_vertices( { polyhedron_id, f } );
                const auto cur_normal =
                    facet_normal_from_vertices( mesh, cur_vertices );
                const auto cur_area =
                    facet_area_from_vertices( mesh, cur_vertices,
                        cur_normal.value_or( Vector3D{ { 0, 0, 1 } } ) );
                if( f == 0 || cur_area > max_area )
                {
                    max_area = std::max( max_area, cur_area );
                    normal = cur_normal;
                    facet_vertices = std::move( cur_vertices );
                }
            }
            if( !normal )
            {
                return 0.;
            }
            const auto vertices = mesh.polyhedron_vertices( polyhedron_id );
            Plane plane{ normal.value(), mesh.point( facet_vertices[0] ) };
            std::optional< double > min_height;
            for( const auto vertex_id : vertices )
            {
                if( absl::c_contains( facet_vertices, vertex_id ) )
                {
                    continue;
                }
                const auto height = std::get< 0 >(
                    point_plane_distance( mesh.point( vertex_id ), plane ) );
                if( !min_height || height < min_height.value() )
                {
                    min_height = height;
                }
            }
            // All the polyhedron vertices are on its largest facet
            return min_height.value_or( 0. );
        }

        void reset_polyhedra_around_vertex( index_t vertex_id )
        {
            polyhedra_around_vertex_.reset( vertex_id );
            if( !other_polyhedra_around_vertex_.empty() )
            {
                other_polyhedra_around_vertex_.erase( vertex_id );
            }
        }

        void reset_polyhedra_around_vertices(
            absl::Span< const index_t > vertices )
        {
            if( !has_computed_fans_ )
            {
                return;
            }
            for( const auto vertex : vertices )
            {
                reset_polyhedra_around_vertex( vertex );
            }
        }

        const PolyhedraAroundVertex& polyhedra_around_vertex(
            const SolidMesh< dimension >& mesh,
            index_t vertex_id,
            const std::optional< PolyhedronVertex >& first_polyhedron ) const
        {
            const auto& polyhedra =
                updated_polyhedra_around_vertex( mesh, vertex_id ).polyhedra;
            if( !first_polyhedron
                || absl::c_contains( polyhedra, first_polyhedron.value() ) )
            {
                return polyhedra;
            }
            return other_polyhedra_around_vertex(
                mesh, vertex_id, first_polyhedron.value() );
        }

        bool is_vertex_on_border(
            const SolidMesh< dimension >& mesh, index_t vertex_id ) const
        {
            return updated_polyhedra_around_vertex( mesh, vertex_id )
                .vertex_is_on_border;
        }

        void associate_polyhedron_vertex_to_vertex(
            const PolyhedronVertex& polyhedron_vertex, const index_t vertex_id )
        {
            auto& canonical = polyhedron_around_vertex_[vertex_id];
            // A computed fan always contains its canonical polyhedron: nothing
            // to check if it does not change
            const auto is_fan_to_check =
                has_computed_fans_ && canonical != polyhedron_vertex
                && polyhedra_around_vertex_.find_computed( vertex_id )
                       != nullptr;
            canonical = polyhedron_vertex;
            if( is_fan_to_check )
            {
                reset_outdated_polyhedra_around_vertex( vertex_id );
            }
        }

        AttributeManager& polyhedron_attribute_manager() const
        {
            return polyhedron_attribute_manager_;
        }

        TextureManager3D texture_manager() const
        {
            return { polyhedron_attribute_manager_, texture_storage_ };
        }

        bool are_edges_enabled() const
        {
            return edges_enabled_;
        }

        void enable_edges( const SolidMesh< dimension >& solid ) const
        {
            if( are_edges_enabled() )
            {
                return;
            }
            absl::MutexLock lock{ enable_edges_mutex_ };
            if( are_edges_enabled() )
            {
                return;
            }
            edges_.reset( new SolidEdges< dimension >{ solid } );
            edges_enabled_ = true;
        }

        void copy_edges( const SolidMesh< dimension >& solid )
        {
            OpenGeodeMeshException::check_exception( !are_edges_enabled(),
                nullptr, OpenGeodeException::TYPE::data,
                "[SolidMesh] Cannot copy edges into mesh "
                "where edges are already enabled." );
            edges_.reset( new SolidEdges< dimension >{} );
            SolidEdgesBuilder< dimension > edges_builder{ *edges_ };
            edges_builder.copy( solid.edges() );
            edges_enabled_ = true;
        }

        void disable_edges() const
        {
            edges_enabled_ = false;
            edges_.reset();
        }

        const SolidEdges< dimension >& edges() const
        {
            OpenGeodeMeshException::check_exception( are_edges_enabled(),
                nullptr, OpenGeodeException::TYPE::data,
                "[SolidMesh::edges] Edges should be "
                "enabled before accessing them" );
            return *edges_;
        }

        SolidEdges< dimension >& edges()
        {
            OpenGeodeMeshException::check_exception( are_edges_enabled(),
                nullptr, OpenGeodeException::TYPE::data,
                "[SolidMesh::edges] Edges should be "
                "enabled before accessing them" );
            return *edges_;
        }

        bool are_facets_enabled() const
        {
            return facets_enabled_;
        }

        void enable_facets( const SolidMesh< dimension >& solid ) const
        {
            if( are_facets_enabled() )
            {
                return;
            }
            absl::MutexLock lock{ enable_facets_mutex_ };
            if( are_facets_enabled() )
            {
                return;
            }
            facets_.reset( new SolidFacets< dimension >{ solid } );
            facets_enabled_ = true;
        }

        void copy_facets( const SolidMesh< dimension >& solid )
        {
            OpenGeodeMeshException::check_exception( !are_facets_enabled(),
                nullptr, OpenGeodeException::TYPE::data,
                "[SolidMesh] Cannot copy facets into mesh where facets are "
                "already enabled." );
            facets_.reset( new SolidFacets< dimension >{} );
            SolidFacetsBuilder< dimension > facets_builder{ *facets_ };
            facets_builder.copy( solid.facets() );
            facets_enabled_ = true;
        }

        void disable_facets() const
        {
            facets_enabled_ = false;
            facets_.reset();
        }

        const SolidFacets< dimension >& facets() const
        {
            OpenGeodeMeshException::check_exception( are_facets_enabled(),
                nullptr, OpenGeodeException::TYPE::data,
                "[SolidMesh::facets] Facets should be "
                "enabled before accessing them" );
            return *facets_;
        }

        SolidFacets< dimension >& facets()
        {
            OpenGeodeMeshException::check_exception( are_facets_enabled(),
                nullptr, OpenGeodeException::TYPE::data,
                "[SolidMesh::facets] Facets should be "
                "enabled before accessing them" );
            return *facets_;
        }

        void resize_vertex_storage( index_t nb_vertices )
        {
            polyhedron_around_vertex_.resize( nb_vertices );
            polyhedra_around_vertex_.resize( nb_vertices );
        }

        void delete_vertex_storage( const std::vector< bool >& to_delete )
        {
            delete_vector_elements( to_delete, polyhedron_around_vertex_ );
            polyhedra_around_vertex_.delete_elements( to_delete );
            other_polyhedra_around_vertex_.clear();
        }

        void permute_vertex_storage( absl::Span< const index_t > permutation )
        {
            permute( polyhedron_around_vertex_, permutation );
            polyhedra_around_vertex_.permute_elements( permutation );
            other_polyhedra_around_vertex_.clear();
        }

        void remove_legacy_attributes( AttributeManager& manager )
        {
            legacy_attributes_.remove_from( manager );
        }

        void check_vertex_storage( index_t nb_vertices ) const
        {
            OpenGeodeMeshException::check_exception(
                polyhedron_around_vertex_.size() == nb_vertices, nullptr,
                OpenGeodeException::TYPE::data,
                "[SolidMesh] Wrong vertex storage size "
                "after deserialization: file may be corrupted" );
        }

        /*!
         * Polyhedra around the vertex computed from its canonical polyhedron
         * (polyhedron_around_vertex). Only this fan is stored in the
         * per-vertex cache, so that queries from another fan of a
         * non-manifold vertex do not overwrite it.
         * It is never reset here: a concurrent query may already have returned
         * it.
         */
        const internal::PolyhedraAroundVertexImpl&
            updated_polyhedra_around_vertex( const SolidMesh< dimension >& mesh,
                const index_t vertex_id ) const
        {
            const auto& cached = polyhedra_around_vertex_[vertex_id];
            if( cached.computed() )
            {
                return cached.value();
            }
            if( !has_computed_fans_ )
            {
                has_computed_fans_ = true;
            }
            const auto first_polyhedron = polyhedron_around_vertex( vertex_id );
            return cached( compute_polyhedra_around_vertex, mesh, vertex_id,
                first_polyhedron );
        }

        /*!
         * Polyhedra around a non-manifold vertex, computed from a polyhedron
         * which is not in the canonical fan. Results are kept (with stable
         * addresses) until the vertex is modified. This is a cold path,
         * guarded by its own mutex.
         */
        const PolyhedraAroundVertex& other_polyhedra_around_vertex(
            const SolidMesh< dimension >& mesh,
            const index_t vertex_id,
            const PolyhedronVertex& first_polyhedron ) const
        {
            absl::MutexLock lock{ &other_polyhedra_around_vertex_mutex_ };
            auto& fans = other_polyhedra_around_vertex_[vertex_id];
            for( const auto& fan : fans )
            {
                if( absl::c_contains( *fan, first_polyhedron ) )
                {
                    return *fan;
                }
            }
            fans.emplace_back( std::make_unique< PolyhedraAroundVertex >(
                compute_polyhedra_around_vertex(
                    mesh, vertex_id, first_polyhedron )
                    .polyhedra ) );
            return *fans.back();
        }

        Impl() = default;

    private:
        /*!
         * Reset the fans of the vertex if its canonical polyhedron is no longer
         * in the computed fan. Done when the vertex is modified and not by the
         * queries, which may be concurrent.
         * Merging it into associate_polyhedron_vertex_to_vertex slows down the
         * creation of polyhedra.
         */
        void reset_outdated_polyhedra_around_vertex( index_t vertex_id )
        {
            const auto* cached =
                polyhedra_around_vertex_.find_computed( vertex_id );
            if( cached != nullptr
                && !absl::c_contains( cached->value().polyhedra,
                    polyhedron_around_vertex_[vertex_id] ) )
            {
                reset_polyhedra_around_vertex( vertex_id );
            }
        }

        template < typename Archive >
        void deserialize_legacy_polyhedron_around_vertex( Archive& archive )
        {
            legacy_attributes_.deserialize(
                archive, polyhedron_around_vertex_ );
            polyhedra_around_vertex_.resize( polyhedron_around_vertex_.size() );
        }

        template < typename Archive >
        void deserialize_legacy_polyhedra_around_vertex( Archive& archive )
        {
            legacy_attributes_.skip< CachedPolyhedra >( archive );
        }

        template < typename Archive >
        void serialize( Archive& serializer )
        {
            serializer.ext( *this,
                Growable< Archive, Impl >{
                    { []( Archive& archive, Impl& impl ) {
                         archive.object( impl.polyhedron_attribute_manager_ );
                         impl.deserialize_legacy_polyhedron_around_vertex(
                             archive );
                         archive.ext(
                             impl.edges_, bitsery::ext::StdSmartPtr{} );
                         archive.ext(
                             impl.facets_, bitsery::ext::StdSmartPtr{} );
                     },
                        []( Archive& archive, Impl& impl ) {
                            archive.object(
                                impl.polyhedron_attribute_manager_ );
                            impl.deserialize_legacy_polyhedron_around_vertex(
                                archive );
                            impl.deserialize_legacy_polyhedra_around_vertex(
                                archive );
                            archive.ext(
                                impl.edges_, bitsery::ext::StdSmartPtr{} );
                            archive.ext(
                                impl.facets_, bitsery::ext::StdSmartPtr{} );
                        },
                        []( Archive& archive, Impl& impl ) {
                            archive.object(
                                impl.polyhedron_attribute_manager_ );
                            impl.deserialize_legacy_polyhedron_around_vertex(
                                archive );
                            impl.deserialize_legacy_polyhedra_around_vertex(
                                archive );
                            archive.ext(
                                impl.edges_, bitsery::ext::StdSmartPtr{} );
                            archive.ext(
                                impl.facets_, bitsery::ext::StdSmartPtr{} );
                            archive.object( impl.texture_storage_ );
                        },
                        []( Archive& archive, Impl& impl ) {
                            archive.object(
                                impl.polyhedron_attribute_manager_ );
                            impl.deserialize_legacy_polyhedron_around_vertex(
                                archive );
                            impl.deserialize_legacy_polyhedra_around_vertex(
                                archive );
                            archive.ext(
                                impl.edges_, bitsery::ext::StdSmartPtr{} );
                            archive.ext(
                                impl.facets_, bitsery::ext::StdSmartPtr{} );
                            archive.object( impl.texture_storage_ );
                        },
                        []( Archive& archive, Impl& impl ) {
                            archive.object(
                                impl.polyhedron_attribute_manager_ );
                            archive.container( impl.polyhedron_around_vertex_,
                                impl.polyhedron_around_vertex_.max_size() );
                            impl.polyhedra_around_vertex_.resize(
                                impl.polyhedron_around_vertex_.size() );
                            archive.ext(
                                impl.edges_, bitsery::ext::StdSmartPtr{} );
                            archive.ext(
                                impl.facets_, bitsery::ext::StdSmartPtr{} );
                            archive.object( impl.texture_storage_ );
                        } } } );
            edges_enabled_ = edges_ != nullptr;
            facets_enabled_ = facets_ != nullptr;
        }

    private:
        mutable AttributeManager polyhedron_attribute_manager_;
        std::vector< PolyhedronVertex > polyhedron_around_vertex_;
        internal::LazyPolyhedraAroundVertexCache polyhedra_around_vertex_;
        // True once a fan has been computed: building a mesh nobody queried
        // does not have to look for fans to invalidate
        mutable std::atomic< bool > has_computed_fans_{ false };
        mutable absl::flat_hash_map< index_t,
            std::vector< std::unique_ptr< PolyhedraAroundVertex > > >
            other_polyhedra_around_vertex_;
        mutable absl::Mutex other_polyhedra_around_vertex_mutex_;
        mutable absl::Mutex enable_edges_mutex_;
        mutable std::unique_ptr< SolidEdges< dimension > > edges_;
        mutable std::atomic< bool > edges_enabled_{ false };
        mutable absl::Mutex enable_facets_mutex_;
        mutable std::unique_ptr< SolidFacets< dimension > > facets_;
        mutable std::atomic< bool > facets_enabled_{ false };
        mutable TextureStorage3D texture_storage_;
        detail::LegacyAttributes legacy_attributes_;
    };

    template < index_t dimension >
    SolidMesh< dimension >::SolidMesh() = default;

    template < index_t dimension >
    SolidMesh< dimension >::SolidMesh( BITSERY bitsery ) : VertexSet{ bitsery }
    {
    }

    template < index_t dimension >
    SolidMesh< dimension >::SolidMesh( SolidMesh&& ) noexcept = default;

    template < index_t dimension >
    SolidMesh< dimension >& SolidMesh< dimension >::operator=(
        SolidMesh&& ) noexcept = default;

    template < index_t dimension >
    SolidMesh< dimension >::~SolidMesh() = default;

    template < index_t dimension >
    std::unique_ptr< SolidMesh< dimension > > SolidMesh< dimension >::create()
    {
        return MeshFactory::create_default_mesh< SolidMesh< dimension > >(
            PolyhedralSolid< dimension >::type_name_static() );
    }

    template < index_t dimension >
    std::unique_ptr< SolidMesh< dimension > > SolidMesh< dimension >::create(
        const MeshImpl& impl )
    {
        return MeshFactory::create_mesh< SolidMesh< dimension > >( impl );
    }

    template < index_t dimension >
    double SolidMesh< dimension >::edge_length(
        const std::array< index_t, 2 >& edge_vertices ) const
    {
        return Vector< dimension >{ this->point( edge_vertices[0] ),
            this->point( edge_vertices[1] ) }
            .length();
    }

    template < index_t dimension >
    index_t SolidMesh< dimension >::polyhedron_vertex(
        const PolyhedronVertex& polyhedron_vertex ) const
    {
        check_polyhedron_id( *this, polyhedron_vertex.polyhedron_id );
        check_polyhedron_vertex_id( *this, polyhedron_vertex.polyhedron_id,
            polyhedron_vertex.vertex_id );
        return get_polyhedron_vertex( polyhedron_vertex );
    }

    template < index_t dimension >
    PolyhedronVertices SolidMesh< dimension >::polyhedron_vertices(
        index_t polyhedron_id ) const
    {
        const auto nb_vertices = nb_polyhedron_vertices( polyhedron_id );
        PolyhedronVertices vertices( nb_vertices );
        for( const auto v : LRange{ nb_vertices } )
        {
            vertices[v] = polyhedron_vertex( { polyhedron_id, v } );
        }
        return vertices;
    }

    template < index_t dimension >
    std::optional< local_index_t > SolidMesh< dimension >::vertex_in_polyhedron(
        index_t polyhedron_id, index_t vertex_id ) const
    {
        for( const auto v : LRange{ nb_polyhedron_vertices( polyhedron_id ) } )

        {
            if( polyhedron_vertex( { polyhedron_id, v } ) == vertex_id )
            {
                return v;
            }
        }
        return std::nullopt;
    }

    template < index_t dimension >
    Point< dimension > SolidMesh< dimension >::polyhedron_barycenter(
        index_t polyhedron_id ) const
    {
        Point< dimension > barycenter;
        for( const auto v : LRange{ nb_polyhedron_vertices( polyhedron_id ) } )
        {
            barycenter =
                barycenter
                + this->point( polyhedron_vertex( { polyhedron_id, v } ) );
        }
        return barycenter / nb_polyhedron_vertices( polyhedron_id );
    }

    template < index_t dimension >
    Point< dimension > SolidMesh< dimension >::facet_barycenter(
        const PolyhedronFacetVertices& facet_vertices ) const
    {
        Point< dimension > barycenter;
        for( const auto v : facet_vertices )
        {
            barycenter = barycenter + this->point( v );
        }
        return barycenter / static_cast< double >( facet_vertices.size() );
    }

    template < index_t dimension >
    Point< dimension > SolidMesh< dimension >::edge_barycenter(
        const std::array< index_t, 2 >& edge_vertices ) const
    {
        return ( this->point( edge_vertices[0] )
                   + this->point( edge_vertices[1] ) )
               / 2.;
    }

    template < index_t dimension >
    PolyhedronVertex SolidMesh< dimension >::polyhedron_facet_vertex_id(
        const PolyhedronFacetVertex& polyhedron_facet_vertex ) const
    {
        return get_polyhedron_facet_vertex_id( polyhedron_facet_vertex );
    }

    template < index_t dimension >
    PolyhedronFacetVertices SolidMesh< dimension >::polyhedron_facet_vertices(
        const PolyhedronFacet& polyhedron_facet ) const
    {
        PolyhedronFacetVertices vertices;
        for( const auto v :
            LRange{ nb_polyhedron_facet_vertices( polyhedron_facet ) } )
        {
            vertices.push_back(
                polyhedron_facet_vertex( { polyhedron_facet, v } ) );
        }
        return vertices;
    }

    template < index_t dimension >
    double SolidMesh< dimension >::polyhedron_volume(
        index_t polyhedron_id ) const
    {
        if( nb_polyhedron_vertices( polyhedron_id ) < 4 )
        {
            return 0;
        }
        double volume{ 0 };
        const auto first_pt_index = polyhedron_vertex( { polyhedron_id, 0 } );
        const auto& p0 = this->point( first_pt_index );
        const auto facets_vertices =
            polyhedron_facets_vertices( polyhedron_id );
        for( const auto facet_id : LIndices{ facets_vertices } )
        {
            const auto& facet_vertices = facets_vertices[facet_id];
            if( absl::c_any_of(
                    facet_vertices, [first_pt_index]( index_t vertex_id ) {
                        return vertex_id == first_pt_index;
                    } ) )
            {
                continue;
            }
            for( const auto i : LRange{ 2, facet_vertices.size() } )
            {
                const auto& p1 = this->point( facet_vertices[i - 2] );
                const auto& p2 = this->point( facet_vertices[i - 1] );
                const auto& p3 = this->point( facet_vertices[i] );
                volume += tetrahedron_signed_volume( { p1, p2, p3, p0 } );
            }
        }
        return volume;
    }

    template < index_t dimension >
    double SolidMesh< dimension >::polyhedron_facet_area(
        const PolyhedronFacet& polyhedron_facet ) const
    {
        check_polyhedron_facet_id(
            *this, polyhedron_facet.polyhedron_id, polyhedron_facet.facet_id );
        const auto vertices = polyhedron_facet_vertices( polyhedron_facet );
        if( vertices.size() < 3 )
        {
            return 0.;
        }
        const auto direction = facet_normal_from_vertices( *this, vertices )
                                   .value_or( Vector3D{ { 0, 0, 1 } } );
        return facet_area_from_vertices( *this, vertices, direction );
    }

    template < index_t dimension >
    std::optional< Vector3D > SolidMesh< dimension >::polyhedron_facet_normal(
        const PolyhedronFacet& polyhedron_facet ) const
    {
        check_polyhedron_facet_id(
            *this, polyhedron_facet.polyhedron_id, polyhedron_facet.facet_id );
        return facet_normal_from_vertices(
            *this, polyhedron_facet_vertices( polyhedron_facet ) );
    }

    template < index_t dimension >
    bool SolidMesh< dimension >::is_polyhedron_degenerated(
        index_t polyhedron_id ) const
    {
        return polyhedron_minimum_height( polyhedron_id ) < GLOBAL_EPSILON;
    }

    template < index_t dimension >
    index_t SolidMesh< dimension >::nb_polyhedra() const
    {
        return polyhedron_attribute_manager().nb_elements();
    }

    template < index_t dimension >
    bool SolidMesh< dimension >::is_vertex_isolated( index_t vertex_id ) const
    {
        check_vertex_id( *this, vertex_id );
        return !get_polyhedron_around_vertex( vertex_id );
    }

    template < index_t dimension >
    std::optional< PolyhedronFacet >
        SolidMesh< dimension >::polyhedron_facet_from_vertices(
            PolyhedronFacetVertices facet_vertices ) const
    {
        detail::VertexCycle< PolyhedronFacetVertices > vertices{ std::move(
            facet_vertices ) };
        for( const auto& polyhedron_vertex :
            polyhedra_around_vertex( vertices.vertices()[0] ) )
        {
            if( auto result = ::polyhedron_facet_from_vertices(
                    *this, vertices, polyhedron_vertex.polyhedron_id ) )
            {
                return result;
            }
        }
        return std::nullopt;
    }

    template < index_t dimension >
    std::optional< PolyhedronFacet >
        SolidMesh< dimension >::polyhedron_facet_from_vertices(
            PolyhedronFacetVertices facet_vertices,
            index_t polyhedron_id ) const
    {
        detail::VertexCycle< PolyhedronFacetVertices > vertices{ std::move(
            facet_vertices ) };
        return ::polyhedron_facet_from_vertices(
            *this, vertices, polyhedron_id );
    }

    template < index_t dimension >
    std::optional< PolyhedronFacetEdge >
        SolidMesh< dimension >::polyhedron_facet_edge_from_vertices(
            const std::array< index_t, 2 >& edge_vertices,
            index_t polyhedron_id ) const
    {
        const auto facet_vertices = polyhedron_facets_vertices( polyhedron_id );
        for( const auto f : LIndices{ facet_vertices } )
        {
            const auto& vertices = facet_vertices[f];
            for( const auto v : LIndices{ vertices } )
            {
                if( vertices[v] == edge_vertices[0] )
                {
                    const auto next = v == vertices.size() - 1 ? 0 : v + 1;
                    if( vertices[next] == edge_vertices[1] )
                    {
                        return std::optional< PolyhedronFacetEdge >{
                            std::in_place, PolyhedronFacet{ polyhedron_id, f },
                            v
                        };
                    }
                }
                else if( vertices[v] == edge_vertices[1] )
                {
                    const auto next = v == vertices.size() - 1 ? 0 : v + 1;
                    if( vertices[next] == edge_vertices[0] )
                    {
                        return std::optional< PolyhedronFacetEdge >{
                            std::in_place, PolyhedronFacet{ polyhedron_id, f },
                            v
                        };
                    }
                }
            }
        }
        return std::nullopt;
    }

    template < index_t dimension >
    std::optional< PolyhedronFacetEdge >
        SolidMesh< dimension >::polyhedron_facet_edge_from_vertices(
            const std::array< index_t, 2 >& edge_vertices ) const
    {
        for( const auto& polyhedron_vertex :
            polyhedra_around_vertex( edge_vertices[0] ) )
        {
            if( const auto polyhedron_facet_edge =
                    polyhedron_facet_edge_from_vertices(
                        edge_vertices, polyhedron_vertex.polyhedron_id ) )
            {
                return polyhedron_facet_edge;
            }
        }
        return std::nullopt;
    }

    template < index_t dimension >
    PolyhedraAroundFacet SolidMesh< dimension >::polyhedra_from_facet_vertices(
        PolyhedronFacetVertices facet_vertices ) const
    {
        if( const auto facet =
                polyhedron_facet_from_vertices( std::move( facet_vertices ) ) )
        {
            if( const auto adjacent_facet =
                    polyhedron_adjacent_facet( facet.value() ) )
            {
                return { facet.value(), adjacent_facet.value() };
            }
            else
            {
                return { facet.value() };
            }
        }
        return {};
    }

    template < index_t dimension >
    auto SolidMesh< dimension >::vertices_around_vertex(
        index_t vertex_id ) const -> VerticesAroundVertex
    {
        return impl_->vertices_around_vertex( *this, vertex_id );
    }

    template < index_t dimension >
    const PolyhedraAroundVertex&
        SolidMesh< dimension >::polyhedra_around_vertex(
            const PolyhedronVertex& first_polyhedron ) const
    {
        return impl_->polyhedra_around_vertex(
            *this, polyhedron_vertex( first_polyhedron ), first_polyhedron );
    }

    template < index_t dimension >
    const PolyhedraAroundVertex&
        SolidMesh< dimension >::polyhedra_around_vertex(
            index_t vertex_id ) const
    {
        check_vertex_id( *this, vertex_id );
        return impl_->polyhedra_around_vertex( *this, vertex_id, std::nullopt );
    }

    template < geode::index_t dimension >
    bool SolidMesh< dimension >::is_edge_in_polyhedron_facet(
        const PolyhedronFacet& facet,
        const std::array< index_t, 2 >& edge_vertices ) const
    {
        const auto facet_vertices = polyhedron_facet_vertices( facet );
        const auto it = absl::c_find( facet_vertices, edge_vertices[0] );
        if( it == facet_vertices.end() )
        {
            return false;
        }
        const auto it_next = std::next( it );
        if( it_next != facet_vertices.end() )
        {
            if( *it_next == edge_vertices[1] )
            {
                return true;
            }
        }
        else
        {
            if( facet_vertices[0] == edge_vertices[1] )
            {
                return true;
            }
        }

        if( it != facet_vertices.begin() )
        {
            const auto it_prev = std::prev( it );
            if( *it_prev == edge_vertices[1] )
            {
                return true;
            }
        }
        else
        {
            if( facet_vertices[facet_vertices.size() - 1] == edge_vertices[1] )
            {
                return true;
            }
        }
        return false;
    }

    template < index_t dimension >
    bool SolidMesh< dimension >::is_vertex_on_border( index_t vertex_id ) const
    {
        check_vertex_id( *this, vertex_id );
        return impl_->is_vertex_on_border( *this, vertex_id );
    }

    template < index_t dimension >
    bool SolidMesh< dimension >::is_edge_on_border(
        const std::array< index_t, 2 >& vertices ) const
    {
        const auto first_polyhedron =
            first_polyhedron_around_edge( *this, vertices );
        OpenGeodeMeshException::check_exception( first_polyhedron.has_value(),
            edge_barycenter( vertices ), OpenGeodeException::TYPE::data,
            "[SolidMesh::is_edge_on_border] Given pair of vertices does not "
            "define a Solid edge" );
        return is_edge_on_border( vertices, first_polyhedron.value() );
    }

    template < index_t dimension >
    bool SolidMesh< dimension >::is_edge_on_border(
        const std::array< index_t, 2 >& vertices,
        index_t first_polyhedron ) const
    {
        for( const auto f : LRange{ nb_polyhedron_facets( first_polyhedron ) } )
        {
            if( !is_edge_in_polyhedron_facet(
                    { first_polyhedron, f }, vertices ) )
            {
                continue;
            }
            return !std::get< 1 >( propagate_around_edge(
                *this, { first_polyhedron, f }, vertices ) );
        }
        throw OpenGeodeMeshException{ polyhedron_barycenter( first_polyhedron ),
            OpenGeodeException::TYPE::data,
            "[SolidMesh::is_edge_on_border] Incoherence between given vertices "
            "and given first_polyhedron" };
    }

    template < index_t dimension >
    PolyhedraAroundEdge SolidMesh< dimension >::polyhedra_around_edge(
        const std::array< index_t, 2 >& vertices ) const
    {
        if( const auto first_polyhedron =
                first_polyhedron_around_edge( *this, vertices ) )
        {
            return polyhedra_around_edge( vertices, first_polyhedron.value() );
        }
        return {};
    }

    template < index_t dimension >
    PolyhedraAroundEdge SolidMesh< dimension >::polyhedra_around_edge(
        const PolyhedronFacetEdge& edge ) const
    {
        return polyhedra_around_edge( polyhedron_facet_edge_vertices( edge ),
            edge.polyhedron_facet.polyhedron_id );
    }

    template < index_t dimension >
    PolyhedraAroundEdge SolidMesh< dimension >::polyhedra_around_edge(
        const std::array< index_t, 2 >& vertices,
        index_t first_polyhedron ) const
    {
        PolyhedraAroundEdge result{ first_polyhedron };
        for( const auto f : LRange{ nb_polyhedron_facets( first_polyhedron ) } )
        {
            if( !is_edge_in_polyhedron_facet(
                    { first_polyhedron, f }, vertices ) )
            {
                continue;
            }
            auto [polyhedra, found] = propagate_around_edge(
                *this, { first_polyhedron, f }, vertices );
            if( found )
            {
                return std::move( polyhedra );
            }
            result.insert( result.end(), polyhedra.begin(), polyhedra.end() );
        }
        return result;
    }

    template < index_t dimension >
    std::optional< index_t > SolidMesh< dimension >::polyhedron_around_edge(
        const std::array< index_t, 2 >& vertices ) const
    {
        return first_polyhedron_around_edge( *this, vertices );
    }

    template < index_t dimension >
    PolyhedronEdgesVertices SolidMesh< dimension >::polyhedron_edges_vertices(
        index_t polyhedron ) const
    {
        PolyhedronEdgesVertices edge_vertices;
        for( const auto f : LRange{ nb_polyhedron_facets( polyhedron ) } )
        {
            const PolyhedronFacet facet{ polyhedron, f };
            for( const auto v :
                LRange{ nb_polyhedron_facet_vertices( facet ) } )
            {
                auto vertices = polyhedron_facet_edge_vertices( { facet, v } );
                if( vertices[0] < vertices[1] )
                {
                    edge_vertices.emplace_back( std::move( vertices ) );
                }
            }
        }
        return edge_vertices;
    }

    template < index_t dimension >
    PolyhedronFacetsVertices SolidMesh< dimension >::polyhedron_facets_vertices(
        index_t polyhedron ) const
    {
        PolyhedronFacetsVertices facets_vertices;
        facets_vertices.reserve( nb_polyhedron_facets( polyhedron ) );
        const auto vertices = polyhedron_vertices( polyhedron );
        for( const auto f : LRange{ nb_polyhedron_facets( polyhedron ) } )
        {
            const PolyhedronFacet facet{ polyhedron, f };
            auto& facet_vertices = facets_vertices.emplace_back();
            for( const auto v :
                LRange{ nb_polyhedron_facet_vertices( facet ) } )
            {
                facet_vertices.push_back(
                    vertices[polyhedron_facet_vertex_id( { facet, v } )
                            .vertex_id] );
            }
        }
        return facets_vertices;
    }

    template < index_t dimension >
    PolyhedronFacetsLocalVertices
        SolidMesh< dimension >::polyhedron_facets_local_vertices(
            index_t polyhedron ) const
    {
        PolyhedronFacetsLocalVertices facets_vertices;
        facets_vertices.reserve( nb_polyhedron_facets( polyhedron ) );
        for( const auto f : LRange{ nb_polyhedron_facets( polyhedron ) } )
        {
            const PolyhedronFacet facet{ polyhedron, f };
            auto& facet_vertices = facets_vertices.emplace_back();
            for( const auto v :
                LRange{ nb_polyhedron_facet_vertices( facet ) } )
            {
                facet_vertices.push_back(
                    polyhedron_facet_vertex_id( { facet, v } ).vertex_id );
            }
        }
        return facets_vertices;
    }

    template < index_t dimension >
    PolyhedronFacets SolidMesh< dimension >::polyhedron_vertex_facets(
        const PolyhedronVertex& polyhedron_vertex ) const
    {
        const auto vertex_id = this->polyhedron_vertex( polyhedron_vertex );
        PolyhedronFacets facets;
        for( const auto f :
            LRange{ nb_polyhedron_facets( polyhedron_vertex.polyhedron_id ) } )
        {
            PolyhedronFacet polyhedron_facet{ polyhedron_vertex.polyhedron_id,
                f };
            for( const auto v :
                LRange{ nb_polyhedron_facet_vertices( polyhedron_facet ) } )
            {
                if( polyhedron_facet_vertex( { polyhedron_facet, v } )
                    == vertex_id )
                {
                    facets.emplace_back( std::move( polyhedron_facet ) );
                    break;
                }
            }
        }
        return facets;
    }

    template < index_t dimension >
    std::optional< PolyhedronVertex >
        SolidMesh< dimension >::polyhedron_around_vertex(
            index_t vertex_id ) const
    {
        check_vertex_id( *this, vertex_id );
        return get_polyhedron_around_vertex( vertex_id );
    }

    template < index_t dimension >
    double SolidMesh< dimension >::polyhedron_minimum_height(
        const index_t polyhedron_id ) const
    {
        return impl_->polyhedron_minimum_height( *this, polyhedron_id );
    }

    template < index_t dimension >
    std::optional< PolyhedronVertex >
        SolidMesh< dimension >::get_polyhedron_around_vertex(
            index_t vertex_id ) const
    {
        return impl_->polyhedron_around_vertex( vertex_id );
    }

    template < index_t dimension >
    void SolidMesh< dimension >::associate_polyhedron_vertex_to_vertex(
        const PolyhedronVertex& polyhedron_vertex,
        index_t vertex_id,
        SolidMeshKey /*key*/ )
    {
        impl_->associate_polyhedron_vertex_to_vertex(
            polyhedron_vertex, vertex_id );
    }

    template < index_t dimension >
    void SolidMesh< dimension >::resize_vertex_storage(
        index_t nb_vertices, SolidMeshKey /*key*/ )
    {
        impl_->resize_vertex_storage( nb_vertices );
    }

    template < index_t dimension >
    void SolidMesh< dimension >::delete_vertex_storage(
        const std::vector< bool >& to_delete, SolidMeshKey /*key*/ )
    {
        impl_->delete_vertex_storage( to_delete );
    }

    template < index_t dimension >
    void SolidMesh< dimension >::permute_vertex_storage(
        absl::Span< const index_t > permutation, SolidMeshKey /*key*/ )
    {
        impl_->permute_vertex_storage( permutation );
    }

    template < index_t dimension >
    void SolidMesh< dimension >::reset_polyhedra_around_vertex(
        index_t vertex_id, SolidMeshKey /*key*/ )
    {
        impl_->reset_polyhedra_around_vertex( vertex_id );
    }

    template < index_t dimension >
    void SolidMesh< dimension >::reset_polyhedra_around_vertices(
        absl::Span< const index_t > vertices, SolidMeshKey /*key*/ )
    {
        impl_->reset_polyhedra_around_vertices( vertices );
    }

    template < index_t dimension >
    local_index_t SolidMesh< dimension >::nb_polyhedron_vertices(
        index_t polyhedron_id ) const
    {
        check_polyhedron_id( *this, polyhedron_id );
        return get_nb_polyhedron_vertices( polyhedron_id );
    }

    template < index_t dimension >
    local_index_t SolidMesh< dimension >::nb_polyhedron_facets(
        index_t polyhedron_id ) const
    {
        check_polyhedron_id( *this, polyhedron_id );
        return get_nb_polyhedron_facets( polyhedron_id );
    }

    template < index_t dimension >
    index_t SolidMesh< dimension >::polyhedron_facet_vertex(
        const PolyhedronFacetVertex& polyhedron_facet_vertex ) const
    {
        check_polyhedron_id(
            *this, polyhedron_facet_vertex.polyhedron_facet.polyhedron_id );
        check_polyhedron_facet_id( *this,
            polyhedron_facet_vertex.polyhedron_facet.polyhedron_id,
            polyhedron_facet_vertex.polyhedron_facet.facet_id );
        check_polyhedron_facet_vertex_id( *this,
            polyhedron_facet_vertex.polyhedron_facet.polyhedron_id,
            polyhedron_facet_vertex.polyhedron_facet.facet_id,
            polyhedron_facet_vertex.vertex_id );
        return polyhedron_vertex(
            get_polyhedron_facet_vertex_id( polyhedron_facet_vertex ) );
    }

    template < index_t dimension >
    std::array< index_t, 2 >
        SolidMesh< dimension >::polyhedron_facet_edge_vertices(
            const PolyhedronFacetEdge& polyhedron_facet_edge ) const
    {
        check_polyhedron_id(
            *this, polyhedron_facet_edge.polyhedron_facet.polyhedron_id );
        check_polyhedron_facet_id( *this,
            polyhedron_facet_edge.polyhedron_facet.polyhedron_id,
            polyhedron_facet_edge.polyhedron_facet.facet_id );
        check_polyhedron_facet_vertex_id( *this,
            polyhedron_facet_edge.polyhedron_facet.polyhedron_id,
            polyhedron_facet_edge.polyhedron_facet.facet_id,
            polyhedron_facet_edge.edge_id );
        const auto v0 =
            polyhedron_facet_vertex( { polyhedron_facet_edge.polyhedron_facet,
                polyhedron_facet_edge.edge_id } );
        const local_index_t next =
            polyhedron_facet_edge.edge_id + 1
                    == nb_polyhedron_facet_vertices(
                        polyhedron_facet_edge.polyhedron_facet )
                ? 0
                : polyhedron_facet_edge.edge_id + 1;
        const auto v1 = polyhedron_facet_vertex(
            { polyhedron_facet_edge.polyhedron_facet, next } );
        return { v0, v1 };
    }

    template < index_t dimension >
    local_index_t SolidMesh< dimension >::nb_polyhedron_facet_vertices(
        const PolyhedronFacet& polyhedron_facet ) const
    {
        check_polyhedron_id( *this, polyhedron_facet.polyhedron_id );
        check_polyhedron_facet_id(
            *this, polyhedron_facet.polyhedron_id, polyhedron_facet.facet_id );
        return get_nb_polyhedron_facet_vertices( polyhedron_facet );
    }

    template < index_t dimension >
    std::optional< index_t > SolidMesh< dimension >::polyhedron_adjacent(
        const PolyhedronFacet& polyhedron_facet ) const
    {
        check_polyhedron_id( *this, polyhedron_facet.polyhedron_id );
        check_polyhedron_facet_id(
            *this, polyhedron_facet.polyhedron_id, polyhedron_facet.facet_id );
        return get_polyhedron_adjacent( polyhedron_facet );
    }

    template < index_t dimension >
    std::optional< PolyhedronFacet >
        SolidMesh< dimension >::polyhedron_adjacent_facet(
            const PolyhedronFacet& polyhedron_facet ) const
    {
        const auto opt_polyhedron_adj = polyhedron_adjacent( polyhedron_facet );
        if( !opt_polyhedron_adj )
        {
            return std::nullopt;
        }
        PolyhedronFacetVertices vertices;
        vertices.resize( nb_polyhedron_facet_vertices( polyhedron_facet ) );
        for( const auto v : LIndices{ vertices } )
        {
            vertices[v] = polyhedron_facet_vertex( { polyhedron_facet, v } );
        }
        const auto polyhedron_adj = opt_polyhedron_adj.value();
        for( const auto f : LRange{ nb_polyhedron_facets( polyhedron_adj ) } )
        {
            if( polyhedron_adjacent( { polyhedron_adj, f } )
                != polyhedron_facet.polyhedron_id )
            {
                continue;
            }
            bool all_contained{ true };
            for( const auto v : LRange{
                     nb_polyhedron_facet_vertices( { polyhedron_adj, f } ) } )
            {
                if( absl::c_find( vertices, polyhedron_facet_vertex(
                                                { { polyhedron_adj, f }, v } ) )
                    == vertices.end() )
                {
                    all_contained = false;
                    break;
                }
            }
            if( all_contained )
            {
                return std::optional< PolyhedronFacet >{ std::in_place,
                    polyhedron_adj, f };
            }
        }
        throw OpenGeodeMeshException{ facet_barycenter( vertices ),
            OpenGeodeException::TYPE::data,
            "[SolidMesh::polyhedron_adjacent_facet] Wrong adjacency with "
            "polyhedra: ",
            polyhedron_facet.polyhedron_id, " and ", polyhedron_adj };
    }

    template < index_t dimension >
    bool SolidMesh< dimension >::is_polyhedron_facet_on_border(
        const PolyhedronFacet& polyhedron_facet ) const
    {
        return !polyhedron_adjacent( polyhedron_facet );
    }

    template < index_t dimension >
    bool SolidMesh< dimension >::is_polyhedron_on_border(
        index_t polyhedron_id ) const
    {
        return !polyhedron_facets_on_border( polyhedron_id ).empty();
    }

    template < index_t dimension >
    PolyhedronFacetsOnBorder
        SolidMesh< dimension >::polyhedron_facets_on_border(
            index_t polyhedron_id ) const
    {
        check_polyhedron_id( *this, polyhedron_id );
        PolyhedronFacetsOnBorder borders;
        for( const auto f : LRange{ nb_polyhedron_facets( polyhedron_id ) } )
        {
            const PolyhedronFacet facet{ polyhedron_id, f };
            if( is_polyhedron_facet_on_border( facet ) )
            {
                borders.emplace_back( facet );
            }
        }
        return borders;
    }

    template < index_t dimension >
    std::array< local_index_t, 2 >
        SolidMesh< dimension >::edge_vertices_in_polyhedron(
            index_t polyhedron_id,
            const std::array< index_t, 2 >& edge_vertices ) const
    {
        std::array< local_index_t, 2 > result{ { NO_LID, NO_LID } };

        const auto vertices = polyhedron_vertices( polyhedron_id );
        for( const auto v : LRange{ nb_polyhedron_vertices( polyhedron_id ) } )
        {
            if( vertices[v] == edge_vertices[0] && result[0] == NO_LID )
            {
                result[0] = v;
            }
            else if( vertices[v] == edge_vertices[1] && result[1] == NO_LID )
            {
                result[1] = v;
            }
        }
        return result;
    }

    template < index_t dimension >
    AttributeManager&
        SolidMesh< dimension >::polyhedron_attribute_manager() const
    {
        return impl_->polyhedron_attribute_manager();
    }

    template < index_t dimension >
    bool SolidMesh< dimension >::are_edges_enabled() const
    {
        return impl_->are_edges_enabled();
    }

    template < index_t dimension >
    void SolidMesh< dimension >::enable_edges() const
    {
        impl_->enable_edges( *this );
    }

    template < index_t dimension >
    void SolidMesh< dimension >::copy_edges(
        const SolidMesh< dimension >& solid, SolidMeshKey /*key*/ )
    {
        impl_->copy_edges( solid );
    }

    template < index_t dimension >
    void SolidMesh< dimension >::disable_edges() const
    {
        impl_->disable_edges();
    }

    template < index_t dimension >
    const SolidEdges< dimension >& SolidMesh< dimension >::edges() const
    {
        return impl_->edges();
    }

    template < index_t dimension >
    SolidEdges< dimension >& SolidMesh< dimension >::edges(
        SolidMeshKey /*key*/ )
    {
        return impl_->edges();
    }

    template < index_t dimension >
    bool SolidMesh< dimension >::are_facets_enabled() const
    {
        return impl_->are_facets_enabled();
    }

    template < index_t dimension >
    void SolidMesh< dimension >::enable_facets() const
    {
        impl_->enable_facets( *this );
    }

    template < index_t dimension >
    void SolidMesh< dimension >::copy_facets(
        const SolidMesh< dimension >& solid, SolidMeshKey /*key*/ )
    {
        impl_->copy_facets( solid );
    }

    template < index_t dimension >
    void SolidMesh< dimension >::disable_facets() const
    {
        impl_->disable_facets();
    }

    template < index_t dimension >
    const SolidFacets< dimension >& SolidMesh< dimension >::facets() const
    {
        return impl_->facets();
    }

    template < index_t dimension >
    SolidFacets< dimension >& SolidMesh< dimension >::facets(
        SolidMeshKey /*key*/ )
    {
        return impl_->facets();
    }

    template < index_t dimension >
    template < typename Archive >
    void SolidMesh< dimension >::serialize( Archive& serializer )
    {
        serializer.ext( *this,
            Growable< Archive, SolidMesh >{
                { []( Archive& archive, SolidMesh& solid ) {
                     archive.ext(
                         solid, bitsery::ext::BaseClass< VertexSet >{} );
                     archive.object( solid.impl_ );
                     solid.impl_->check_vertex_storage( solid.nb_vertices() );
                     solid.impl_->remove_legacy_attributes(
                         solid.vertex_attribute_manager() );
                 },
                    []( Archive& archive, SolidMesh& solid ) {
                        archive.ext(
                            solid, bitsery::ext::BaseClass< VertexSet >{} );
                        archive.object( solid.impl_ );
                        solid.impl_->check_vertex_storage(
                            solid.nb_vertices() );
                        solid.impl_->remove_legacy_attributes(
                            solid.vertex_attribute_manager() );
                    },
                    []( Archive& archive, SolidMesh& solid ) {
                        archive.ext(
                            solid, bitsery::ext::BaseClass< VertexSet >{} );
                        archive.ext(
                            solid, bitsery::ext::BaseClass<
                                       CoordinateReferenceSystemManagers<
                                           dimension > >{} );
                        archive.object( solid.impl_ );
                        solid.impl_->check_vertex_storage(
                            solid.nb_vertices() );
                        solid.impl_->remove_legacy_attributes(
                            solid.vertex_attribute_manager() );
                    } } } );
    }

    template < index_t dimension >
    std::unique_ptr< SolidMesh< dimension > >
        SolidMesh< dimension >::clone() const
    {
        if constexpr( dimension == 3 )
        {
            if( type_name() == RegularGrid3D::type_name_static() )
            {
                return dynamic_cast< const RegularGrid3D& >( *this ).clone();
            }
        }
        auto clone = create( impl_name() );
        auto builder = SolidMeshBuilder< dimension >::create( *clone );
        builder->copy_identifier( *this );
        builder->copy( *this );
        return clone;
    }

    template < index_t dimension >
    BoundingBox< dimension > SolidMesh< dimension >::bounding_box() const
    {
        OpenGeodeMeshException::check_exception( nb_vertices() != 0, nullptr,
            OpenGeodeException::TYPE::data,
            "[SolidMesh::bounding_box] Cannot return the bounding_box of an "
            "empty solid mesh." );
        BoundingBox< dimension > box;
        for( const auto p : Range{ nb_vertices() } )
        {
            box.add_point( this->point( p ) );
        }
        return box;
    }

    template < index_t dimension >
    TextureManager3D SolidMesh< dimension >::texture_manager() const
    {
        return impl_->texture_manager();
    }

    template class opengeode_mesh_api SolidMesh< 3 >;

    SERIALIZE_BITSERY_ARCHIVE( opengeode_mesh_api, PolyhedronVertex );
    SERIALIZE_BITSERY_ARCHIVE( opengeode_mesh_api, PolyhedronFacet );
    SERIALIZE_BITSERY_ARCHIVE( opengeode_mesh_api, PolyhedronFacetVertex );
    SERIALIZE_BITSERY_ARCHIVE( opengeode_mesh_api, PolyhedronFacetEdge );

    SERIALIZE_BITSERY_ARCHIVE( opengeode_mesh_api, SolidMesh< 3 > );
} // namespace geode

namespace std
{
    size_t hash< geode::PolyhedronVertex >::operator()(
        const geode::PolyhedronVertex& polyhedron_vertex ) const
    {
        return absl::HashOf(
            polyhedron_vertex.polyhedron_id, polyhedron_vertex.vertex_id );
    }

    size_t hash< geode::PolyhedronFacet >::operator()(
        const geode::PolyhedronFacet& polyhedron_facet ) const
    {
        return absl::HashOf(
            polyhedron_facet.polyhedron_id, polyhedron_facet.facet_id );
    }

    size_t hash< geode::PolyhedronFacetVertex >::operator()(
        const geode::PolyhedronFacetVertex& polyhedron_facet_vertex ) const
    {
        return absl::HashOf( polyhedron_facet_vertex.polyhedron_facet,
            polyhedron_facet_vertex.vertex_id );
    }

    size_t hash< geode::PolyhedronFacetEdge >::operator()(
        const geode::PolyhedronFacetEdge& polyhedron_facet_edge ) const
    {
        return absl::HashOf( polyhedron_facet_edge.polyhedron_facet,
            polyhedron_facet_edge.edge_id );
    }
} // namespace std
