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

#include <geode/basic/internal/progress_tree.hpp>

#include <cstdint>
#include <vector>

#include <absl/algorithm/container.h>
#include <absl/container/flat_hash_map.h>

#include <geode/basic/pimpl_impl.hpp>
#include <geode/basic/uuid.hpp>

namespace geode::internal
{
    class ProgressTree::Impl
    {
        struct Node
        {
            std::optional< uuid > parent;
            /*!
             * Active children, in start order.
             */
            std::vector< uuid > children;
            std::optional< uuid > operation;
            std::uint64_t start_order;
            Logger::LEVEL level;
            std::string message;
            index_t current;
            index_t nb_steps;
        };

        struct Operation
        {
            uuid id;
            absl::Time start;
            PROGRESS_STATUS status{ PROGRESS_STATUS::running };
            /*!
             * Active loggers of the operation, in start order.
             */
            std::vector< uuid > members;
        };

    public:
        std::optional< uuid > start( const uuid& id,
            const std::optional< uuid >& parent,
            bool root,
            Logger::LEVEL level,
            std::string message,
            index_t nb_steps,
            absl::Time now )
        {
            Node node{ std::nullopt, {}, std::nullopt, next_start_order_++,
                level, std::move( message ), 0, nb_steps };
            auto* parent_node = parent ? find_node( *parent ) : nullptr;
            if( parent_node != nullptr && ( !root || parent_node->operation ) )
            {
                node.parent = parent;
                node.operation = parent_node->operation;
                parent_node->children.push_back( id );
            }
            else if( root )
            {
                node.operation = id;
                operations_.emplace( id, Operation{ id, now, {}, {} } );
            }
            else if( operations_.size() == 1 )
            {
                node.operation = operations_.begin()->first;
            }
            if( node.operation )
            {
                operations_.at( node.operation.value() )
                    .members.push_back( id );
            }
            auto operation = node.operation;
            nodes_.emplace( id, std::move( node ) );
            return operation;
        }

        std::optional< uuid > update( const uuid& id,
            index_t current,
            index_t nb_steps,
            absl::Time /*now*/ )
        {
            auto* node = find_node( id );
            if( node == nullptr )
            {
                return std::nullopt;
            }
            node->current = current;
            node->nb_steps = nb_steps;
            return node->operation;
        }

        std::optional< uuid > end(
            const uuid& id, PROGRESS_STATUS status, absl::Time /*now*/ )
        {
            const auto node_it = nodes_.find( id );
            if( node_it == nodes_.end() )
            {
                return std::nullopt;
            }
            auto node = std::move( node_it->second );
            nodes_.erase( node_it );
            relink_children( id, node );
            if( !node.operation )
            {
                return std::nullopt;
            }
            const auto& operation_id = node.operation.value();
            if( operation_id == id )
            {
                end_operation( id, status );
            }
            else
            {
                remove_member( operations_.at( operation_id ), id );
            }
            return node.operation;
        }

        [[nodiscard]] bool is_active( const uuid& id ) const
        {
            return nodes_.contains( id );
        }

        [[nodiscard]] ProgressOperation snapshot(
            const uuid& operation, absl::Time now ) const
        {
            const auto& record = find_operation( operation );
            ProgressOperation result{ record.id, record.status,
                now - record.start, 0., {}, {} };
            result.loggers.reserve( record.members.size() );
            for( const auto& member : record.members )
            {
                const auto& node = nodes_.at( member );
                result.loggers.push_back( ProgressNode{ member, node.parent,
                    kind( member, node ), node.level, node.message,
                    node.current, node.nb_steps } );
            }
            return result;
        }

    private:
        Node* find_node( const uuid& id )
        {
            const auto node_it = nodes_.find( id );
            if( node_it == nodes_.end() )
            {
                return nullptr;
            }
            return &node_it->second;
        }

        [[nodiscard]] const Operation& find_operation(
            const uuid& operation ) const
        {
            const auto operation_it = operations_.find( operation );
            if( operation_it != operations_.end() )
            {
                return operation_it->second;
            }
            if( last_ended_ && last_ended_->id == operation )
            {
                return *last_ended_;
            }
            throw OpenGeodeBasicException{ nullptr,
                OpenGeodeException::TYPE::internal,
                "[ProgressTree::snapshot] Unknown operation ",
                operation.string() };
        }

        static PROGRESS_KIND kind( const uuid& id, const Node& node )
        {
            if( node.operation == id )
            {
                return PROGRESS_KIND::root;
            }
            if( !node.parent )
            {
                return PROGRESS_KIND::orphan;
            }
            return PROGRESS_KIND::descendant;
        }

        /*!
         * Re-link the children of an ended node to its parent (the nearest
         * active ancestor, since ended nodes are removed at once).
         */
        void relink_children( const uuid& id, const Node& node )
        {
            Node* parent_node =
                node.parent ? find_node( node.parent.value() ) : nullptr;
            if( parent_node != nullptr )
            {
                auto& siblings = parent_node->children;
                siblings.erase( absl::c_find( siblings, id ) );
            }
            for( const auto& child : node.children )
            {
                nodes_.at( child ).parent = node.parent;
                if( parent_node != nullptr )
                {
                    parent_node->children.push_back( child );
                }
            }
            if( parent_node != nullptr && !node.children.empty() )
            {
                absl::c_sort( parent_node->children,
                    [this]( const uuid& lhs, const uuid& rhs ) {
                        return nodes_.at( lhs ).start_order
                               < nodes_.at( rhs ).start_order;
                    } );
            }
        }

        void end_operation( const uuid& id, PROGRESS_STATUS status )
        {
            const auto operation_it = operations_.find( id );
            auto operation = std::move( operation_it->second );
            operations_.erase( operation_it );
            for( const auto& member : operation.members )
            {
                if( member != id )
                {
                    nodes_.at( member ).operation = std::nullopt;
                }
            }
            operation.members.clear();
            operation.status = status;
            last_ended_ = std::move( operation );
        }

        static void remove_member( Operation& operation, const uuid& id )
        {
            auto& members = operation.members;
            members.erase( absl::c_find( members, id ) );
        }

    private:
        absl::flat_hash_map< uuid, Node > nodes_;
        absl::flat_hash_map< uuid, Operation > operations_;
        /*!
         * Kept to build the final snapshot of an operation after its root
         * ended.
         */
        std::optional< Operation > last_ended_;
        std::uint64_t next_start_order_{ 0 };
    };

    ProgressTree::ProgressTree() = default;

    ProgressTree::~ProgressTree() = default;

    std::optional< uuid > ProgressTree::start( const uuid& id,
        const std::optional< uuid >& parent,
        bool root,
        Logger::LEVEL level,
        std::string message,
        index_t nb_steps,
        absl::Time now )
    {
        return impl_->start(
            id, parent, root, level, std::move( message ), nb_steps, now );
    }

    std::optional< uuid > ProgressTree::update(
        const uuid& id, index_t current, index_t nb_steps, absl::Time now )
    {
        return impl_->update( id, current, nb_steps, now );
    }

    std::optional< uuid > ProgressTree::end(
        const uuid& id, PROGRESS_STATUS status, absl::Time now )
    {
        return impl_->end( id, status, now );
    }

    bool ProgressTree::is_active( const uuid& id ) const
    {
        return impl_->is_active( id );
    }

    ProgressOperation ProgressTree::snapshot(
        const uuid& operation, absl::Time now ) const
    {
        return impl_->snapshot( operation, now );
    }
} // namespace geode::internal
