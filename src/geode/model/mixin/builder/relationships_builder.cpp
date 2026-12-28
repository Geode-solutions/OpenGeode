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

#include <geode/model/mixin/builder/relationships_builder.hpp>

#include <geode/basic/detail/input_files.hpp>

namespace geode
{
    RelationshipsBuilder::RelationshipsBuilder( Relationships& relationships )
        : relationships_( relationships )
    {
    }

    void RelationshipsBuilder::unregister_component( const uuid& component_id )
    {
        relationships_.remove_component(
            component_id, Relationships::RelationshipsBuilderKey{} );
    }

    void RelationshipsBuilder::unregister_components(
        absl::Span< const uuid > component_ids )
    {
        relationships_.remove_components(
            component_ids, Relationships::RelationshipsBuilderKey{} );
    }

    index_t RelationshipsBuilder::add_boundary_relation(
        const ComponentID& boundary, const ComponentID& incidence )
    {
        return relationships_.add_boundary_relation(
            boundary, incidence, Relationships::RelationshipsBuilderKey{} );
    }

    index_t RelationshipsBuilder::add_internal_relation(
        const ComponentID& internal, const ComponentID& embedding )
    {
        return relationships_.add_internal_relation(
            internal, embedding, Relationships::RelationshipsBuilderKey{} );
    }

    index_t RelationshipsBuilder::add_item_in_collection(
        const ComponentID& item, const ComponentID& collection )
    {
        return relationships_.add_item_in_collection(
            item, collection, Relationships::RelationshipsBuilderKey{} );
    }

    void RelationshipsBuilder::remove_relation(
        const uuid& component_id1, const uuid& component_id2 )
    {
        return relationships_.remove_relation( component_id1, component_id2,
            Relationships::RelationshipsBuilderKey{} );
    }

    void RelationshipsBuilder::remove_relations(
        absl::Span< const std::pair< uuid, uuid > > components )
    {
        relationships_.remove_relations(
            components, Relationships::RelationshipsBuilderKey{} );
    }

    void RelationshipsBuilder::copy_relationships(
        const ModelCopyMapping& mapping, const Relationships& relationships )
    {
        relationships_.copy_relationships(
            mapping, relationships, Relationships::RelationshipsBuilderKey{} );
    }

    void RelationshipsBuilder::load_relationships( std::string_view directory )
    {
        load_relationships( detail::DirectoryInputFiles{ directory } );
    }

    void RelationshipsBuilder::load_relationships(
        const detail::InputFiles& files )
    {
        relationships_.load_relationships(
            files, Relationships::RelationshipsBuilderKey{} );
    }

} // namespace geode
