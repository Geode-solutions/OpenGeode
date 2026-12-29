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

#include <geode/model/mixin/core/detail/relationships_impl.hpp>

#include <fstream>

#include <absl/container/flat_hash_set.h>

#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/uuid.hpp>

#include <geode/geometry/bitsery_archive.hpp>

#include <geode/mesh/builder/graph_builder.hpp>
#include <geode/mesh/core/bitsery_archive.hpp>
#include <geode/mesh/io/graph_input.hpp>
#include <geode/mesh/io/graph_output.hpp>

#include <geode/model/mixin/core/bitsery_archive.hpp>

namespace geode
{
    namespace detail
    {
        RelationshipsImpl::RelationshipsImpl() : graph_{ Graph::create() }
        {
            initialize_attributes();
        }

        RelationshipsImpl::RelationshipsImpl( BITSERY ) {}

        index_t RelationshipsImpl::nb_components_with_relations() const
        {
            return graph_->nb_vertices();
        }

        index_t RelationshipsImpl::nb_relations(
            const uuid& component_id ) const
        {
            if( const auto index = vertex_id( component_id ) )
            {
                return static_cast< index_t >(
                    graph_->edges_around_vertex( index.value() ).size() );
            }
            return 0;
        }

        absl::Span< const EdgeVertex >
            RelationshipsImpl::edges_around_component(
                const uuid& component_id ) const
        {
            if( const auto index = vertex_id( component_id ) )
            {
                return graph_->edges_around_vertex( index.value() );
            }
            return {};
        }

        const ComponentID& RelationshipsImpl::graph_component_id(
            index_t graph_component ) const
        {
            return ids_->value( graph_component );
        }

        const ComponentID& RelationshipsImpl::graph_component_id(
            const EdgeVertex& graph_edge_vertex ) const
        {
            return graph_component_id(
                graph_->edge_vertex( graph_edge_vertex ) );
        }

        void RelationshipsImpl::remove_component( const uuid& component_id )
        {
            remove_components( { &component_id, 1 } );
        }

        void RelationshipsImpl::remove_components(
            absl::Span< const uuid > component_ids )
        {
            std::vector< index_t > vertices;
            vertices.reserve( component_ids.size() );
            for( const auto& component_id : component_ids )
            {
                if( const auto index = vertex_id( component_id ) )
                {
                    vertices.push_back( index.value() );
                    uuid2index_.erase( component_id );
                }
            }
            if( vertices.empty() )
            {
                return;
            }
            std::vector< bool > edges_to_delete( graph_->nb_edges(), false );
            for( const auto vertex : vertices )
            {
                for( const auto& edge : graph_->edges_around_vertex( vertex ) )
                {
                    edges_to_delete[edge.edge_id] = true;
                }
            }
            auto builder = GraphBuilder::create( *graph_ );
            builder->delete_edges( edges_to_delete );
            const auto old2new = builder->delete_isolated_vertices( vertices );
            uuid2index_.update( old2new );
        }

        index_t RelationshipsImpl::add_relation_edge(
            const ComponentID& from, const ComponentID& to )
        {
            if( const auto component_id =
                    relation_edge_index( from.id, to.id ) )
            {
                Logger::warning( "This relation already exists (",
                    from.string(), " and ", to.string(), ")" );
                return component_id.value();
            }
            return do_add_relation_edge( from, to );
        }

        index_t RelationshipsImpl::do_add_relation_edge(
            const ComponentID& from, const ComponentID& to )
        {
            // "to" may refer to a stored id, which moves when "from" is
            // registered: search it first
            auto to_vertex = vertex_id( to.id );
            const auto from_vertex = find_or_create_vertex_id( from );
            if( !to_vertex )
            {
                to_vertex = find_or_create_vertex_id( to );
            }
            return GraphBuilder::create( *graph_ )->create_edge(
                from_vertex, to_vertex.value() );
        }

        void RelationshipsImpl::remove_relation(
            const uuid& component_id1, const uuid& component_id2 )
        {
            const std::pair components{ component_id1, component_id2 };
            remove_relations( { &components, 1 } );
        }

        void RelationshipsImpl::remove_relations(
            absl::Span< const std::pair< uuid, uuid > > components )
        {
            std::vector< bool > to_delete( graph_->nb_edges(), false );
            bool has_relation{ false };
            for( const auto& [component_id1, component_id2] : components )
            {
                if( const auto relation =
                        relation_edge_index( component_id1, component_id2 ) )
                {
                    to_delete[relation.value()] = true;
                    has_relation = true;
                }
            }
            if( has_relation )
            {
                GraphBuilder::create( *graph_ )->delete_edges( to_delete );
            }
        }

        AttributeManager& RelationshipsImpl::component_attribute_manager() const
        {
            return graph_->vertex_attribute_manager();
        }

        const ComponentID& RelationshipsImpl::component_from_index(
            index_t component_id ) const
        {
            return ids_->value( component_id );
        }

        AttributeManager& RelationshipsImpl::relation_attribute_manager() const
        {
            return graph_->edge_attribute_manager();
        }

        std::optional< index_t > RelationshipsImpl::relation_edge_index(
            const uuid& component_id1, const uuid& component_id2 ) const
        {
            const auto index1 = vertex_id( component_id1 );
            if( !index1 )
            {
                return std::nullopt;
            }
            const auto index2 = vertex_id( component_id2 );
            if( !index2 )
            {
                return std::nullopt;
            }
            // Scan the edges around the vertex with the lowest degree
            if( graph_->edges_around_vertex( index2.value() ).size()
                < graph_->edges_around_vertex( index1.value() ).size() )
            {
                return graph_->edge_from_vertices(
                    index2.value(), index1.value() );
            }
            return graph_->edge_from_vertices( index1.value(), index2.value() );
        }

        std::tuple< ComponentID, ComponentID >
            RelationshipsImpl::relation_components_from_index(
                index_t component_id ) const
        {
            const auto id0 = graph_->edge_vertex( { component_id, 0 } );
            const auto id1 = graph_->edge_vertex( { component_id, 1 } );
            return { component_from_index( id0 ), component_from_index( id1 ) };
        }

        void RelationshipsImpl::copy(
            const RelationshipsImpl& impl, const ModelCopyMapping& mapping )
        {
            graph_ = impl.graph_->clone();
            uuid2index_ = UuidToIndex{};
            initialize_attributes();
            std::vector< index_t > vertices_to_delete;
            for( const auto vertex_id : Range{ graph_->nb_vertices() } )
            {
                const auto& component_id = component_from_index( vertex_id );
                if( mapping.has_mapping_type( component_id.type )
                    && mapping.at( component_id.type )
                        .has_mapping_input( component_id.id ) )
                {
                    const auto& new_uuid = mapping.at( component_id.type )
                                               .in2out( component_id.id );
                    ids_->set_value(
                        vertex_id, { component_id.type, new_uuid } );
                    uuid2index_.set_new_mapping( new_uuid, vertex_id );
                }
                else
                {
                    vertices_to_delete.push_back( vertex_id );
                }
            }
            if( vertices_to_delete.empty() )
            {
                return;
            }
            std::vector< bool > edges_to_delete( graph_->nb_edges(), false );
            for( const auto vertex_id : vertices_to_delete )
            {
                for( const auto& edge :
                    graph_->edges_around_vertex( vertex_id ) )
                {
                    edges_to_delete[edge.edge_id] = true;
                }
            }
            auto builder = GraphBuilder::create( *graph_ );
            builder->delete_edges( edges_to_delete );
            const auto old2new =
                builder->delete_isolated_vertices( vertices_to_delete );
            uuid2index_.update( old2new );
        }

        void RelationshipsImpl::initialize_attributes()
        {
            const auto ids =
                graph_->vertex_attribute_manager().attribute_ids_matching_name(
                    "id" );
            if( ids.has_value() )
            {
                ids_ = graph_->vertex_attribute_manager()
                           .find_attribute< VariableAttribute, ComponentID >(
                               ids.value()[0] );
                return;
            }
            AttributeProperties attribute_properties;
            attribute_properties.assignable = false;
            attribute_properties.interpolable = false;
            attribute_properties.transferable = true;
            AttributeValues< ComponentID > ids_attribute_values;
            ids_attribute_values.default_value = ComponentID{};
            ids_attribute_values.no_value = ComponentID{};
            const auto id =
                graph_->vertex_attribute_manager()
                    .create_attribute< VariableAttribute, ComponentID >(
                        "id", ids_attribute_values, attribute_properties );
            ids_ = graph_->vertex_attribute_manager()
                       .find_attribute< VariableAttribute, ComponentID >( id );
        }

        std::optional< index_t > RelationshipsImpl::vertex_id(
            const uuid& component_id ) const
        {
            return uuid2index_.index( component_id );
        }

        const Graph& RelationshipsImpl::graph() const
        {
            return *graph_;
        }

        index_t RelationshipsImpl::register_component(
            const ComponentID& component_id )
        {
            const auto index = GraphBuilder::create( *graph_ )->create_vertex();
            uuid2index_.set_new_mapping( component_id.id, index );
            ids_->set_value( index, component_id );
            return index;
        }

        index_t RelationshipsImpl::find_or_create_vertex_id(
            const ComponentID& component_id )
        {
            if( const auto index = vertex_id( component_id.id ) )
            {
                return index.value();
            }
            return register_component( component_id );
        }

        void RelationshipsImpl::repair_after_load()
        {
            OpenGeodeModelException::check_exception( graph_ != nullptr,
                nullptr, OpenGeodeException::TYPE::data,
                "[Relationships::load] Missing relationships graph" );
            if( !ids_ )
            {
                initialize_attributes();
            }
            const auto nb_vertices = graph_->nb_vertices();
            const ComponentType undefined_type{ "undefined" };
            std::vector< bool > vertices_to_delete( nb_vertices, false );
            absl::flat_hash_set< uuid > valid_ids;
            valid_ids.reserve( nb_vertices );
            index_t nb_undefined{ 0 };
            index_t nb_duplicated{ 0 };
            index_t nb_wrong_mappings{ 0 };
            for( const auto vertex : Range{ nb_vertices } )
            {
                const auto& component_id = ids_->value( vertex );
                if( component_id.type == undefined_type )
                {
                    vertices_to_delete[vertex] = true;
                    nb_undefined++;
                    continue;
                }
                if( !valid_ids.emplace( component_id.id ).second )
                {
                    vertices_to_delete[vertex] = true;
                    nb_duplicated++;
                    continue;
                }
                if( uuid2index_.index( component_id.id ) != vertex )
                {
                    nb_wrong_mappings++;
                }
            }
            if( nb_wrong_mappings > 0
                || uuid2index_.nb_mappings() != valid_ids.size() )
            {
                Logger::warning( "[Relationships::load] Inconsistent component "
                                 "index, rebuilding it from component ids" );
            }
            if( nb_undefined > 0 || nb_duplicated > 0 )
            {
                Logger::warning( "[Relationships::load] Removing ",
                    nb_undefined, " component(s) with undefined id and ",
                    nb_duplicated,
                    " duplicated component(s) with their relations" );
                std::vector< bool > edges_to_delete(
                    graph_->nb_edges(), false );
                for( const auto vertex : Range{ nb_vertices } )
                {
                    if( !vertices_to_delete[vertex] )
                    {
                        continue;
                    }
                    for( const auto& edge :
                        graph_->edges_around_vertex( vertex ) )
                    {
                        edges_to_delete[edge.edge_id] = true;
                    }
                }
                GraphBuilder::create( *graph_ )->delete_edges(
                    edges_to_delete );
            }
            GraphBuilder::create( *graph_ )->delete_isolated_vertices();
            uuid2index_.clear();
            uuid2index_.reserve( graph_->nb_vertices() );
            for( const auto vertex : Range{ graph_->nb_vertices() } )
            {
                uuid2index_.set_new_mapping( ids_->value( vertex ).id, vertex );
            }
        }
    } // namespace detail
} // namespace geode
