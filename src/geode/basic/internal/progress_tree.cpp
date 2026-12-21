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

#include <algorithm>
#include <cstdint>
#include <vector>

#include <absl/algorithm/container.h>
#include <absl/container/flat_hash_map.h>

#include <geode/basic/internal/progress_steps.hpp>
#include <geode/basic/pimpl_impl.hpp>
#include <geode/basic/uuid.hpp>

namespace geode::internal
{
    class ProgressTree::Impl
    {
        struct Node
        {
            /*!
             * State reported in snapshots. Its current and nb_steps are the
             * values of the last update, and its kind is only set in the
             * snapshot copy, since it depends on the operation and parent
             * the logger has when the snapshot is taken.
             */
            ProgressNode logger;
            /*!
             * Active children, in start order.
             */
            std::vector< uuid > children;
            std::optional< uuid > operation;
            std::uint64_t start_order;
            /*!
             * Live counters of the logger, if given.
             */
            std::shared_ptr< const ProgressSteps > steps;
        };

        /*!
         * Current step and number of steps of a logger: its live counters if
         * any, never lower than the last update. The current step is capped
         * at the number of steps: both live counters are read separately,
         * so an increment may be seen before its increment_nb_steps.
         */
        struct Progress
        {
            index_t current;
            index_t nb_steps;
        };

        struct Operation
        {
            uuid id;
            absl::Time start;
            PROGRESS_STATUS status{ PROGRESS_STATUS::running };
            /*!
             * Highest fraction returned by a snapshot, for the monotonic
             * clamp.
             */
            double fraction{ 0. };
            /*!
             * Time of the last snapshot, if any.
             */
            std::optional< absl::Time > last_sent;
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
            std::shared_ptr< const ProgressSteps > steps,
            absl::Time now )
        {
            Node node{ ProgressNode{ id, std::nullopt, PROGRESS_KIND::orphan,
                           level, std::move( message ), 0, nb_steps },
                {}, std::nullopt, next_start_order_++, std::move( steps ) };
            auto* parent_node = parent ? find_node( *parent ) : nullptr;
            if( parent_node != nullptr && ( !root || parent_node->operation ) )
            {
                node.logger.parent = parent;
                node.operation = parent_node->operation;
                parent_node->children.push_back( id );
            }
            else if( root )
            {
                node.operation = id;
                operations_.emplace( id, Operation{ id, now, {}, {}, {}, {} } );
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
            // Updates may arrive out of order from concurrent threads: one
            // with a lower current step is stale, a logger never goes back.
            if( current >= node->logger.current )
            {
                node->logger.current = current;
                node->logger.nb_steps = nb_steps;
            }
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

        void set_refresh_interval( absl::Duration interval )
        {
            refresh_interval_ = interval;
        }

        [[nodiscard]] bool should_send(
            const uuid& operation, absl::Time now ) const
        {
            const auto operation_it = operations_.find( operation );
            if( operation_it != operations_.end() )
            {
                const auto& last_sent = operation_it->second.last_sent;
                return !last_sent
                       || now - last_sent.value() >= refresh_interval_;
            }
            return last_ended_ && last_ended_->id == operation;
        }

        [[nodiscard]] ProgressOperation snapshot(
            const uuid& operation, absl::Time now )
        {
            auto& record = find_operation( operation );
            record.last_sent = now;
            update_fraction( record );
            ProgressOperation result{ record.id, record.status,
                now - record.start, record.fraction, {}, {} };
            result.loggers.reserve( record.members.size() );
            for( const auto& member : record.members )
            {
                const auto& node = nodes_.at( member );
                const auto node_progress = progress( node );
                auto& logger = result.loggers.emplace_back( node.logger );
                logger.kind = kind( node );
                logger.current = node_progress.current;
                logger.nb_steps = node_progress.nb_steps;
            }
            result.chain = active_chain( record );
            return result;
        }

    private:
        [[nodiscard]] static Progress progress( const Node& node )
        {
            if( !node.steps )
            {
                return { node.logger.current, node.logger.nb_steps };
            }
            const auto nb_steps =
                std::max( node.logger.nb_steps, node.steps->nb_steps() );
            const auto current =
                std::max( node.logger.current, node.steps->current() );
            return { nb_steps == 0 ? current : std::min( current, nb_steps ),
                nb_steps };
        }

        Node* find_node( const uuid& id )
        {
            const auto node_it = nodes_.find( id );
            if( node_it == nodes_.end() )
            {
                return nullptr;
            }
            return &node_it->second;
        }

        [[nodiscard]] Operation& find_operation( const uuid& operation )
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

        /*!
         * Raise the operation fraction to f(root): 1 once completed,
         * unchanged once ended otherwise (its loggers are gone).
         */
        void update_fraction( Operation& operation ) const
        {
            if( operation.status == PROGRESS_STATUS::completed )
            {
                operation.fraction = 1.;
            }
            else if( operation.status == PROGRESS_STATUS::running )
            {
                operation.fraction = std::max(
                    operation.fraction, fraction( nodes_.at( operation.id ) ) );
            }
        }

        /*!
         * f(L) = min( 1, ( current + min( nb_steps - current, sum of f over
         * active children ) ) / nb_steps ), 0 when nb_steps is 0.
         * Orphans have no parent, so they never contribute.
         */
        [[nodiscard]] double fraction( const Node& node ) const
        {
            const auto node_progress = progress( node );
            if( node_progress.nb_steps == 0 )
            {
                return 0.;
            }
            const auto nb_steps =
                static_cast< double >( node_progress.nb_steps );
            const auto current = std::min(
                static_cast< double >( node_progress.current ), nb_steps );
            double children{ 0. };
            for( const auto& child : node.children )
            {
                children += fraction( nodes_.at( child ) );
            }
            return std::min(
                1., ( current + std::min( nb_steps - current, children ) )
                        / nb_steps );
        }

        /*!
         * From the root down, the most recently started active child at each
         * level, as indices into the operation members.
         */
        [[nodiscard]] std::vector< index_t > active_chain(
            const Operation& operation ) const
        {
            std::vector< index_t > chain;
            if( operation.members.empty() )
            {
                return chain;
            }
            const auto member_index = [&operation]( const uuid& id ) {
                return static_cast< index_t >(
                    absl::c_find( operation.members, id )
                    - operation.members.begin() );
            };
            const auto* current = &operation.id;
            while( true )
            {
                chain.push_back( member_index( *current ) );
                const auto& children = nodes_.at( *current ).children;
                if( children.empty() )
                {
                    return chain;
                }
                current = &children.back();
            }
        }

        static PROGRESS_KIND kind( const Node& node )
        {
            if( node.operation == node.logger.id )
            {
                return PROGRESS_KIND::root;
            }
            if( !node.logger.parent )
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
            Node* parent_node = node.logger.parent
                                    ? find_node( node.logger.parent.value() )
                                    : nullptr;
            if( parent_node != nullptr )
            {
                auto& siblings = parent_node->children;
                siblings.erase( absl::c_find( siblings, id ) );
            }
            for( const auto& child : node.children )
            {
                nodes_.at( child ).logger.parent = node.logger.parent;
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
        absl::Duration refresh_interval_{ absl::Seconds( 1 ) };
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
        return impl_->start( id, parent, root, level, std::move( message ),
            nb_steps, nullptr, now );
    }

    std::optional< uuid > ProgressTree::start( const uuid& id,
        const std::optional< uuid >& parent,
        bool root,
        Logger::LEVEL level,
        std::string message,
        std::shared_ptr< const ProgressSteps > steps,
        absl::Time now )
    {
        const auto nb_steps = steps ? steps->nb_steps() : 0;
        return impl_->start( id, parent, root, level, std::move( message ),
            nb_steps, std::move( steps ), now );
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

    void ProgressTree::set_refresh_interval( absl::Duration interval )
    {
        impl_->set_refresh_interval( interval );
    }

    bool ProgressTree::should_send(
        const uuid& operation, absl::Time now ) const
    {
        return impl_->should_send( operation, now );
    }

    ProgressOperation ProgressTree::snapshot(
        const uuid& operation, absl::Time now )
    {
        return impl_->snapshot( operation, now );
    }
} // namespace geode::internal
