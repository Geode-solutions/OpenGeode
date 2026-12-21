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

#include <absl/container/flat_hash_map.h>
#include <absl/hash/hash.h>
#include <absl/types/span.h>

#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/passkey.hpp>
#include <geode/basic/pimpl.hpp>

#include <geode/model/common.hpp>
#include <geode/model/mixin/core/component_type.hpp>

namespace geode
{
    struct MeshVertex;
    struct uuid;
    class VertexIdentifierBuilder;

    namespace detail
    {
        class InputFiles;
    } // namespace detail
} // namespace geode

namespace geode
{
    /*!
     * Identify a vertex of the mesh of a model component by the component and
     * the vertex index in its mesh
     */
    struct opengeode_model_api ComponentMeshVertex
    {
        /*!
         * Build the identifier of the vertex vertex_id of the mesh of the
         * component
         */
        ComponentMeshVertex(
            ComponentID component_id_in, index_t vertex_id_in );

        ~ComponentMeshVertex();

        /*!
         * Return the MeshVertex of this vertex: the uuid of the component (also
         * the uuid of its mesh) and the vertex index
         */
        [[nodiscard]] MeshVertex mesh_vertex() const;

        [[nodiscard]] bool operator==( const ComponentMeshVertex& other ) const;

        [[nodiscard]] bool operator<( const ComponentMeshVertex& other ) const;

        template < typename Archive >
        void serialize( Archive& serializer );

        [[nodiscard]] std::string string() const
        {
            return absl::StrCat( component_id.string(), " ", vertex );
        }

        template < typename H >
        friend H AbslHashValue( H h, const ComponentMeshVertex& value )
        {
            return H::combine(
                std::move( h ), value.component_id, value.vertex );
        }

        /*!
         * Component whose mesh holds the vertex
         */
        ComponentID component_id;
        /*!
         * Index of the vertex in the mesh of the component
         */
        index_t vertex{ NO_ID };

    private:
        friend class bitsery::Access;
        ComponentMeshVertex();
    };

    /*!
     * Identification of the vertices of the component meshes as unique
     * vertices: component vertices at the same location of the model (for
     * instance the end of a Line and its Corner, or the vertices shared by two
     * Surfaces) share one unique vertex. This is purely topological
     */
    class opengeode_model_api VertexIdentifier
    {
    public:
        PASSKEY( VertexIdentifierBuilder, BuilderKey /*key*/ );
        /*!
         * Build an empty VertexIdentifier
         */
        VertexIdentifier();
        VertexIdentifier( BITSERY );
        ~VertexIdentifier();

        /*!
         * Return the number of unique vertices
         */
        [[nodiscard]] index_t nb_unique_vertices() const;

        [[nodiscard]] bool is_unique_vertex_isolated(
            index_t unique_vertex_id ) const;

        /*!
         * Return the component vertices identified with an unique vertex.
         * The order is the insertion order; after loading a file, it is the
         * order of the rebuild done by repair_component_vertices (components
         * in their registration order, then vertices in increasing order),
         * which can differ from the order before saving.
         * @param[in] unique_vertex_id Indice of the unique vertex.
         */
        [[nodiscard]] const std::vector< ComponentMeshVertex >&
            component_mesh_vertices( index_t unique_vertex_id ) const;
        /*!
         * Return the unique vertex index of a given component vertex.
         * @param[in] component_vertex Vertex index in a geometric component.
         */
        [[nodiscard]] index_t unique_vertex(
            const ComponentMeshVertex& component_vertex ) const;

        /*!
         * Return true if given unique vertex has at least one mesh component
         * vertex of given component type
         */
        [[nodiscard]] bool has_component_mesh_vertices(
            index_t unique_vertex_id, const ComponentType& type ) const;

        /*!
         * Return true if given unique vertex has at least one mesh component
         * vertex of given component
         */
        [[nodiscard]] bool has_component_mesh_vertices(
            index_t unique_vertex_id, const uuid& component_id ) const;

        /*!
         * Save the VertexIdentifier into a file.
         * The file stores the number of unique vertices and the identifier of
         * the "unique vertices" attribute of the component meshes, not the
         * component vertices: these are rebuilt from the component mesh
         * attributes when loading (see repair_component_vertices).
         * @param[in] directory Folder in which create the file.
         */
        void save_unique_vertices( std::string_view directory ) const;

        [[nodiscard]] const uuid& unique_vertex_attribute_id() const;

    public:
        /*!
         * Add a component in the VertexIdentifier
         */
        template < typename MeshComponent >
        void register_mesh_component(
            const MeshComponent& component, BuilderKey /*key*/ );

        /*!
         * Add a component in the VertexIdentifier
         */
        template < typename MeshComponent >
        void load_mesh_component(
            const MeshComponent& component, BuilderKey /*key*/ );

        /*!
         * Remove a component from the VertexIdentifier and delete corresponding
         * information (i.e. the attribute on component mesh).
         */
        template < typename MeshComponent >
        void unregister_mesh_component(
            const MeshComponent& component, BuilderKey /*key*/ );

        /*!
         * Create an empty unique vertex.
         * @return Index of the created unique vertex.
         */
        index_t create_unique_vertex( BuilderKey /*key*/ );

        /*!
         * Create several empty unique vertices
         * @return Index of the first created unique vertex
         */
        index_t create_unique_vertices( index_t nb, BuilderKey /*key*/ );

        /*!
         * Identify a component vertex to an existing unique vertex index.
         * @param[in] component_vertex_id Index of the vertex in the component.
         * @param[in] unique_vertex_id Unique vertex index.
         */
        void set_unique_vertex( ComponentMeshVertex component_vertex_id,
            index_t unique_vertex_id,
            BuilderKey /*key*/ );

        /*!
         * Remove a component vertex to its unique vertex index.
         * @param[in] component_vertex_id Index of the vertex in the component.
         * @param[in] unique_vertex_id Unique vertex index.
         */
        void unset_unique_vertex(
            const ComponentMeshVertex& component_vertex_id,
            index_t unique_vertex_id,
            BuilderKey /*key*/ );

        /*!
         * Remove a component vertex to its unique vertex index.
         * @param[in] component_id Component unique index used to filter
         * returned vertices.
         * @param[in] old2new Mapping between mesh component old vertex indices
         * to new ones. Deleted vertices new index is NO_ID.
         */
        void update_unique_vertices( const ComponentID& component_id,
            absl::Span< const index_t > old2new,
            BuilderKey /*key*/ );

        /*!
         * Same as the single component version, applied to several
         * components in one pass over the unique vertices.
         * @param[in] old2new_per_component For each component uuid, mapping
         * between mesh component old vertex indices to new ones. Deleted
         * vertices new index is NO_ID. Components absent from the map are
         * left untouched.
         */
        void update_unique_vertices(
            const absl::flat_hash_map< uuid, absl::Span< const index_t > >&
                old2new_per_component,
            BuilderKey /*key*/ );

        /*!
         * Load the VertexIdentifier from a file.
         * Files saved by the current version do not store the component
         * vertices: unique vertices are isolated until the mesh components
         * are loaded (load_mesh_component) and repair_component_vertices
         * rebuilds the component vertices. Older files store them.
         * @param[in] directory Folder containing the file that stores
         * VertexIdentifier information.
         */
        void load_unique_vertices(
            const detail::InputFiles& files, BuilderKey /*key*/ );

        /*!
         * Delete all unique vertices not associated with any component
         */
        std::vector< index_t > delete_isolated_vertices( BuilderKey /*key*/ );

        /*!
         * Used after loading a model, once its mesh components are loaded.
         * If the loaded file does not store the component vertices, rebuild
         * them from the component mesh attributes: components in their
         * registration order, then their vertices in increasing order.
         * Attribute values out of the unique vertex range are removed.
         * Otherwise, remove component vertices referencing an unregistered
         * component or an invalid vertex, and restore missing links from
         * component vertices to their unique vertex.
         */
        void repair_component_vertices( BuilderKey /*key*/ );

    protected:
        VertexIdentifier( VertexIdentifier&& other ) noexcept;
        VertexIdentifier& operator=( VertexIdentifier&& other ) noexcept;

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
} // namespace geode

namespace std
{
    template <>
    struct opengeode_model_api hash< geode::ComponentMeshVertex >
    {
        size_t operator()( const geode::ComponentMeshVertex& cmv ) const;
    };
} // namespace std
