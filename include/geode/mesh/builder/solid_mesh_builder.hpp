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

#pragma once

#include <vector>

#include <absl/container/inlined_vector.h>

#include <geode/basic/mapping.hpp>

#include <geode/mesh/builder/coordinate_reference_system_managers_builder.hpp>
#include <geode/mesh/builder/vertex_set_builder.hpp>
#include <geode/mesh/common.hpp>
#include <geode/mesh/core/solid_mesh.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    FORWARD_DECLARATION_DIMENSION_CLASS( SolidFacetsBuilder );
    FORWARD_DECLARATION_DIMENSION_CLASS( SolidEdgesBuilder );
} // namespace geode

namespace geode
{
    /*!
     * Interface class to represent the builder of a SolidMesh
     */

    struct ReplaceVertexInfo
    {
        geode::BijectiveMapping< index_t > edge_mapping;
        geode::BijectiveMapping< index_t > facet_mapping;
    };

    /*!
     * Builder to modify a solid mesh
     */
    template < index_t dimension >
    class SolidMeshBuilder
        : public VertexSetBuilder,
          public CoordinateReferenceSystemManagersBuilder< dimension >
    {
    public:
        static constexpr auto dim = dimension;

        SolidMeshBuilder( SolidMeshBuilder&& ) noexcept = default;
        virtual ~SolidMeshBuilder();
        /*!
         * Return the builder to modify the solid mesh
         * @param[in] mesh The SolidMesh to build/modify
         */
        [[nodiscard]] static std::unique_ptr< SolidMeshBuilder< dimension > >
            create( SolidMesh< dimension >& mesh );

        /*!
         * Return the builder of the edges of the solid
         */
        [[nodiscard]] SolidEdgesBuilder< dimension > edges_builder();

        /*!
         * Return the builder of the facets of the solid
         */
        [[nodiscard]] SolidFacetsBuilder< dimension > facets_builder();

        /*!
         * Create a vertex with these coordinates and return its index
         * @param[in] point The point to create
         * @return the index of the created point
         */
        index_t create_point( Point< dimension > point );

        /*!
         * Create a polyhedron from its vertices and its facets, each facet
         * being the list of the local indices, in vertices, of its vertices,
         * and return the index of the polyhedron
         * @param[in] vertices The vertices defining the polyhedron to create
         * @param[in] facets The list of ordered vertices defining all the
         * facets of the polyhedron
         * @return the index of the created polyhedron
         */
        index_t create_polyhedron( absl::Span< const index_t > vertices,
            absl::Span< const std::vector< local_index_t > > facets );

        /*!
         * Set the mesh vertex of a local vertex of a polyhedron
         * @param[in] polyhedron_vertex The index of the polyhedron vertex to
         * modify
         * @param[in] vertex_id Index of the mesh vertex to set as polyhedron
         * vertex
         */
        void set_polyhedron_vertex(
            const PolyhedronVertex& polyhedron_vertex, index_t vertex_id );

        /*!
         * Replace old polyhedron vertices from a given vertex to another.
         * @param[in] old_vertex_id Index of the initial mesh vertex to modify
         * @param[in] new_vertex_id Index of the target mesh vertex to set as
         * polyhedron vertex
         * @warning This function supposes that the mesh is manifold
         * around old vertex
         */
        ReplaceVertexInfo replace_vertex(
            index_t old_vertex_id, index_t new_vertex_id );

        /*!
         * Replace old polyhedron vertices from given vertices to another ones.
         * @warning This function does not suppose that the mesh is manifold
         * around old vertices
         */
        void replace_vertices(
            const GenericMapping< index_t >& vertices_mapping );

        /*!
         * Set the polyhedron adjacent through a polyhedron facet
         * @param[in] polyhedron_facet The index of the polyhedron facet
         * @param[in] adjacent_id Index of the adjacent polyhedron
         */
        void set_polyhedron_adjacent(
            const PolyhedronFacet& polyhedron_facet, index_t adjacent_id );

        /*!
         * Unset a polyhedron adjacency through a facet.

         * @param[in] polyhedron_facet The index of the polyhedron facet
         */
        void unset_polyhedron_adjacent(
            const PolyhedronFacet& polyhedron_facet );

        /*!
         * Compute the adjacencies between all the polyhedra
         */
        void compute_polyhedron_adjacencies();

        /*!
         * Compute the adjacencies between the given solid polyhedra
         * @param[in] polyhedra_to_connect Set of polyhedra for which compute
         * adjacencies
         */
        void compute_polyhedron_adjacencies(
            absl::Span< const index_t > polyhedra_to_connect );

        /*!
         * Delete the polyhedra whose flag is true and return the mapping from
         * the old polyhedron indices to the new ones, NO_ID for a deleted
         * polyhedron; to_delete has one flag per polyhedron
         * @param[in] to_delete Vector of size nb_polyhedra().
         * If to_delete[i] is true the polyhedra of index i is deleted, else it
         * is kept.
         * @return the mapping between old polyhedron indices to new ones.
         * Deleted polyhedra new index is NO_ID
         */
        std::vector< index_t > delete_polyhedra(
            const std::vector< bool >& to_delete );

        /*!
         * Reorder the polyhedra so that the polyhedron at position i is the old
         * polyhedron permutation[i], and return the mapping from the old
         * polyhedron indices to the new ones
         * @param[in] permutation Vector of size nb_polyhedra().
         * permutation[new_index] is the old index of the polyhedron that is
         * moved to new_index. It must be a permutation of the indices.
         * @return the mapping between old polyhedron indices to new ones.
         * @exception OpenGeodeException if permutation is not a permutation
         * of the indices (data error); the mesh is then left unchanged
         */
        std::vector< index_t > permute_polyhedra(
            absl::Span< const index_t > permutation );

        /*!
         * Delete the vertices that are not used by any polyhedron and return
         * the mapping from the old vertex indices to the new ones, NO_ID for a
         * deleted vertex
         * @return the mapping between old vertex indices to new ones.
         * Deleted vertices new index is NO_ID
         */
        std::vector< index_t > delete_isolated_vertices();

        /*!
         * Record that the vertex is used by the polyhedron vertex, without
         * modifying the polyhedron
         * @param[in] polyhedron_vertex PolyhedronVertex corresponding to the
         * vertex.
         * @param[in] vertex_id Index of the vertex.
         */
        void associate_polyhedron_vertex_to_vertex(
            const PolyhedronVertex& polyhedron_vertex, index_t vertex_id );

        /*!
         * Unset polyhedron vertex information to a given vertex.
         * @param[in] vertex_id Index of the vertex.
         */
        void disassociate_polyhedron_vertex_to_vertex( index_t vertex_id );

        void reset_polyhedra_around_vertex( index_t vertex_id );

        void copy( const SolidMesh< dimension >& solid_mesh );

    protected:
        explicit SolidMeshBuilder( SolidMesh< dimension >& mesh );

        void update_polyhedron_info(
            index_t polyhedron_id, absl::Span< const index_t > vertices );

        using VertexSetBuilder::delete_vertices;

    private:
        void do_resize_vertex_storage( index_t nb_vertices ) final;

        void update_polyhedron_adjacencies(
            absl::Span< const index_t > old2new );

        void do_delete_vertices( const std::vector< bool >& to_delete,
            absl::Span< const index_t > old2new ) final;

        void do_permute_vertices( absl::Span< const index_t > permutation,
            absl::Span< const index_t > old2new ) final;

        virtual void do_delete_solid_vertices(
            const std::vector< bool >& to_delete,
            absl::Span< const index_t > old2new ) = 0;

        virtual void do_permute_solid_vertices(
            absl::Span< const index_t > permutation,
            absl::Span< const index_t > old2new ) = 0;

        virtual void do_set_polyhedron_vertex(
            const PolyhedronVertex& polyhedron_vertex, index_t vertex_id ) = 0;

        virtual void do_create_polyhedron( absl::Span< const index_t > vertices,
            absl::Span< const std::vector< local_index_t > > facets ) = 0;

        /*!
         * Check that the given polyhedron definition is supported by the
         * mesh type. Called by create_polyhedron before any modification.
         * Throws an OpenGeodeException if not supported.
         */
        virtual void check_polyhedron_definition(
            absl::Span< const index_t > vertices,
            absl::Span< const std::vector< local_index_t > > facets ) const;

        virtual void do_delete_polyhedra( const std::vector< bool >& to_delete,
            absl::Span< const index_t > old2new ) = 0;

        virtual void do_permute_polyhedra(
            absl::Span< const index_t > permutation,
            absl::Span< const index_t > old2new ) = 0;

        virtual void do_set_polyhedron_adjacent(
            const PolyhedronFacet& polyhedron_facet, index_t adjacent_id ) = 0;

        virtual void do_unset_polyhedron_adjacent(
            const PolyhedronFacet& polyhedron_facet ) = 0;

        void update_polyhedron_vertex(
            const PolyhedronVertex& polyhedron_vertex, index_t vertex_id );

        void update_polyhedron_vertices( absl::Span< const index_t > old2new );

        void remove_polyhedra_facets( const std::vector< bool >& to_delete );

        void remove_polyhedra_edges( const std::vector< bool >& to_delete );

        virtual std::vector< PolyhedronFacetVertices >
            get_polyhedron_facet_vertices( absl::Span< const index_t > vertices,
                absl::Span< const std::vector< index_t > > facets ) const;

        virtual void do_copy_points(
            const SolidMesh< dimension >& solid_mesh ) = 0;

        virtual void do_copy_polyhedra(
            const SolidMesh< dimension >& solid_mesh ) = 0;

    private:
        SolidMesh< dimension >& solid_mesh_;
    };
    ALIAS_3D( SolidMeshBuilder );
} // namespace geode
