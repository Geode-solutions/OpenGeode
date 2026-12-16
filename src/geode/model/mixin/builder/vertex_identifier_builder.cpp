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

#include <geode/model/mixin/builder/vertex_identifier_builder.hpp>

#include <geode/basic/detail/input_files.hpp>

namespace geode
{
    VertexIdentifierBuilder::VertexIdentifierBuilder(
        VertexIdentifier& vertex_identifier )
        : vertex_identifier_( vertex_identifier )
    {
    }

    index_t VertexIdentifierBuilder::create_unique_vertex()
    {
        return vertex_identifier_.create_unique_vertex(
            VertexIdentifier::BuilderKey{} );
    }

    index_t VertexIdentifierBuilder::create_unique_vertices( index_t nb )
    {
        return vertex_identifier_.create_unique_vertices(
            nb, VertexIdentifier::BuilderKey{} );
    }

    void VertexIdentifierBuilder::set_unique_vertex(
        ComponentMeshVertex component_vertex_id, index_t unique_vertex_id )
    {
        vertex_identifier_.set_unique_vertex( std::move( component_vertex_id ),
            unique_vertex_id, VertexIdentifier::BuilderKey{} );
    }

    void VertexIdentifierBuilder::unset_unique_vertex(
        const ComponentMeshVertex& component_vertex_id,
        index_t unique_vertex_id )
    {
        vertex_identifier_.unset_unique_vertex( component_vertex_id,
            unique_vertex_id, VertexIdentifier::BuilderKey{} );
    }

    void VertexIdentifierBuilder::update_unique_vertices(
        const ComponentID& component_id, absl::Span< const index_t > old2new )
    {
        vertex_identifier_.update_unique_vertices(
            component_id, old2new, VertexIdentifier::BuilderKey{} );
    }

    void VertexIdentifierBuilder::update_unique_vertices(
        const absl::flat_hash_map< uuid, absl::Span< const index_t > >&
            old2new_per_component )
    {
        vertex_identifier_.update_unique_vertices(
            old2new_per_component, VertexIdentifier::BuilderKey{} );
    }

    void VertexIdentifierBuilder::load_unique_vertices(
        std::string_view directory )
    {
        load_unique_vertices( detail::DirectoryInputFiles{ directory } );
    }

    void VertexIdentifierBuilder::load_unique_vertices(
        const detail::InputFiles& files )
    {
        vertex_identifier_.load_unique_vertices(
            files, VertexIdentifier::BuilderKey{} );
    }

    std::vector< index_t > VertexIdentifierBuilder::delete_isolated_vertices()
    {
        return vertex_identifier_.delete_isolated_vertices(
            VertexIdentifier::BuilderKey{} );
    }

    void VertexIdentifierBuilder::repair_component_vertices()
    {
        vertex_identifier_.repair_component_vertices(
            VertexIdentifier::BuilderKey{} );
    }
} // namespace geode
