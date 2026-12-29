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

/*
 * Modified from RINGMesh https://github.com/ringmesh/RINGMesh
 * Copyright (c) 2012-2018, Association Scientifique pour la Geologie et ses
 * Applications (ASGA)
 */

#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <future>
#include <iterator>
#include <memory>
#include <utility>
#include <vector>

#include <absl/algorithm/container.h>
#include <absl/cleanup/cleanup.h>
#include <absl/container/fixed_array.h>
#include <absl/types/span.h>

#include <async++.h>

#include <geode/basic/pimpl_impl.hpp>

#include <geode/basic/logger.hpp>

#include <geode/geometry/aabb.hpp>

namespace geode
{
    /*!
     * AABB tree structure implementation
     * The tree is stored in a single vector, laid out in depth-first
     * pre-order: a node is always immediately followed by its whole left
     * subtree, so its left child is implicitly at (node_index + 1); only
     * the right child needs an explicit stored offset. This guarantees an
     * exact storage of 2 * nb_bboxes() - 1 nodes (no gaps, unlike a
     * power-of-two implicit heap layout) and keeps a node's left child
     * adjacent in memory, which is friendlier to the cache while
     * descending the tree.
     *                          ROOT
     *                        /      \
     *                      A1        A2
     *                    /    \     /   \
     *                  B1     B2   B3    B4
     *  where B* are the input bboxes
     *  Storage: |ROOT|A1|B1|B2|A2|B3|B4|
     *
     * Each internal node splits its element range along the axis where
     * its element centroids are the most spread, at the centroid median (rather
     * than a fixed pre-computed order such as a Morton curve). This keeps
     * sibling boxes tight and minimally overlapping, which is what lets
     * queries prune branches instead of having to visit both children.
     */
    template < index_t dimension >
    class AABBTree< dimension >::Impl
    {
    public:
        static constexpr index_t ROOT_INDEX{ 0 };
        static constexpr index_t LEAF_QUERY_CHUNK_SIZE{ 128 };
        static constexpr index_t MIN_PARALLEL_CHUNKS{ 16 };
        // 2^SUBTREE_DEPTH subtrees of the other tree at most
        static constexpr index_t SUBTREE_DEPTH{ 6 };
        // Smaller subtrees are built by a single thread: waking up another
        // one takes longer than building half of them
        static constexpr index_t MIN_PARALLEL_BUILD_SIZE{ 8192 };

        struct Iterator
        {
            index_t element_middle;
            index_t child_left;
            index_t child_right;
        };

    private:
        struct Node
        {
            BoundingBox< dimension > box;
            // Index of the right child in tree_. Meaningless for leaves,
            // whose left child slot (node_index + 1) does not exist.
            index_t right_child{ NO_ID };
        };

        // Function run once, by the first thread that asks for it
        class SharedTask
        {
            OPENGEODE_DISABLE_COPY_AND_MOVE( SharedTask );

        public:
            template < typename Function >
            explicit SharedTask( const Function& function )
                : function_{ function }
            {
            }

            [[nodiscard]] std::future< void > result()
            {
                return function_.get_future();
            }

            void run_once()
            {
                if( !started_.exchange( true ) )
                {
                    function_();
                }
            }

        private:
            std::packaged_task< void() > function_;
            std::atomic< bool > started_{ false };
        };

    public:
        Impl() = default;

        Impl( absl::Span< const BoundingBox< dimension > > bboxes )
            : element_order_( bboxes.size() )
        {
            if( !bboxes.empty() )
            {
                absl::c_iota( element_order_, index_t{ 0 } );
                tree_.resize( 2 * bboxes.size() - 1 );
                std::vector< Point< dimension > > centers;
                centers.reserve( bboxes.size() );
                for( const auto& bbox : bboxes )
                {
                    centers.emplace_back( bbox.center() );
                }
                initialize_tree_recursive(
                    bboxes, centers, ROOT_INDEX, 0, bboxes.size() );
            }
        }

        [[nodiscard]] index_t nb_bboxes() const
        {
            return element_order_.size();
        }

        [[nodiscard]] static bool is_leaf(
            index_t element_begin, index_t element_end )
        {
            return element_begin + 1 == element_end;
        }

        [[nodiscard]] Iterator get_recursive_iterators( index_t node_index,
            index_t element_begin,
            index_t element_end ) const
        {
            Iterator it;
            it.element_middle =
                element_begin + ( element_end - element_begin ) / 2;
            it.child_left = node_index + 1;
            it.child_right = tree_[node_index].right_child;
            return it;
        }

        [[nodiscard]] const BoundingBox< dimension >& node(
            index_t index ) const
        {
            OpenGeodeGeometryException::check_assertion(
                index < tree_.size(), "query out of tree" );
            return tree_[index].box;
        }

        [[nodiscard]] index_t element_order( index_t index ) const
        {
            return element_order_[index];
        }

        // A tree can be built while holding a mutex that the other tasks need
        // (see CachedValue). async::parallel_invoke would deadlock: it waits
        // for a task that no thread is free to start, or runs one of the other
        // tasks while waiting. Here, the calling thread runs function2 itself
        // if no thread has started it, and otherwise only waits for its end.
        template < typename Function1, typename Function2 >
        static void invoke_in_parallel(
            const Function1& function1, const Function2& function2 )
        {
            const auto task2 = std::make_shared< SharedTask >( function2 );
            auto result2 = task2->result();
            async::spawn( [task2] {
                task2->run_once();
            } );
            {
                // Even if function1 throws: function2 uses the caller data
                const absl::Cleanup finish_task2 = [&task2, &result2] {
                    task2->run_once();
                    result2.wait();
                };
                function1();
            }
            result2.get();
        }

        // async::parallel_for makes the waiting thread run any other task: a
        // query done inside a task would end after unrelated and maybe much
        // longer ones. Here, the calling thread only runs its own indices.
        template < typename Function >
        static void for_each_in_parallel( index_t nb, const Function& function )
        {
            std::atomic< index_t > next{ 0 };
            const auto run = [nb, &next, &function] {
                for( auto index = next++; index < nb; index = next++ )
                {
                    function( index );
                }
            };
            const auto nb_tasks = std::min(
                nb, static_cast< index_t >( async::hardware_concurrency() ) );
            std::vector< std::shared_ptr< SharedTask > > tasks;
            std::vector< std::future< void > > results;
            const absl::Cleanup finish_tasks = [&tasks, &results] {
                for( const auto task : Indices{ tasks } )
                {
                    tasks[task]->run_once();
                    if( results[task].valid() )
                    {
                        results[task].wait();
                    }
                }
            };
            for( index_t task = 1; task < nb_tasks; task++ )
            {
                tasks.push_back( std::make_shared< SharedTask >( run ) );
                results.push_back( tasks.back()->result() );
                async::spawn( [helper = tasks.back()] {
                    helper->run_once();
                } );
            }
            run();
            for( const auto task : Indices{ tasks } )
            {
                tasks[task]->run_once();
                results[task].get();
            }
        }

        void initialize_tree_recursive(
            absl::Span< const BoundingBox< dimension > > bboxes,
            absl::Span< const Point< dimension > > centers,
            index_t node_index,
            index_t element_begin,
            index_t element_end )
        {
            OpenGeodeGeometryException::check_assertion(
                element_begin != element_end,
                "Begin and End indices should be different" );
            OpenGeodeGeometryException::check_assertion(
                node_index < tree_.size(), "Node index out of tree" );
            if( is_leaf( element_begin, element_end ) )
            {
                tree_[node_index].box = bboxes[element_order_[element_begin]];
                return;
            }
            // Split along the axis where the element centers are the most
            // spread: the element extents may all overlap along an axis
            // (e.g. long thin strips) where centers do not
            BoundingBox< dimension > centers_box;
            for( const auto i : Range{ element_begin, element_end } )
            {
                centers_box.add_point( centers[element_order_[i]] );
            }
            const auto axis = std::get< 0 >( centers_box.largest_length() );
            const auto element_middle =
                element_begin + ( element_end - element_begin ) / 2;
            std::nth_element( element_order_.begin() + element_begin,
                element_order_.begin() + element_middle,
                element_order_.begin() + element_end,
                [&centers, axis]( index_t index1, index_t index2 ) {
                    return centers[index1].value( axis )
                           < centers[index2].value( axis );
                } );
            const auto left_index = node_index + 1;
            // The left subtree has 2 * nb_left_elements - 1 nodes
            const auto right_index =
                node_index + 2 * ( element_middle - element_begin );
            if( element_end - element_begin < MIN_PARALLEL_BUILD_SIZE )
            {
                initialize_tree_recursive( bboxes, centers, left_index,
                    element_begin, element_middle );
                initialize_tree_recursive(
                    bboxes, centers, right_index, element_middle, element_end );
            }
            else
            {
                invoke_in_parallel(
                    [this, &bboxes, &centers, left_index, element_begin,
                        element_middle] {
                        initialize_tree_recursive( bboxes, centers, left_index,
                            element_begin, element_middle );
                    },
                    [this, &bboxes, &centers, right_index, element_middle,
                        element_end] {
                        initialize_tree_recursive( bboxes, centers, right_index,
                            element_middle, element_end );
                    } );
            }
            tree_[node_index].right_child = right_index;
            // before box_union
            tree_[node_index].box.add_box( node( left_index ) );
            tree_[node_index].box.add_box( node( right_index ) );
        }

        template < typename ACTION >
        void closest_element_box_recursive( const Point< dimension >& query,
            index_t& nearest_box,
            double& squared_distance,
            index_t node_index,
            index_t element_begin,
            index_t element_end,
            const ACTION& action,
            index_t evaluated_element ) const
        {
            OpenGeodeGeometryException::check_assertion(
                node_index < tree_.size(), "node out of tree" );
            OpenGeodeGeometryException::check_assertion(
                element_begin != element_end,
                "Begin and End indices should be different" );

            // If node is a leaf: compute point-element distance
            // and replace current if nearer
            if( is_leaf( element_begin, element_end ) )
            {
                const auto cur_box = element_order( element_begin );
                if( cur_box == evaluated_element )
                {
                    return;
                }
                const auto cur_distance = action( query, cur_box );
                const auto cur_squared_distance = cur_distance * cur_distance;
                if( cur_squared_distance < squared_distance )
                {
                    nearest_box = cur_box;
                    squared_distance = cur_squared_distance;
                }
                return;
            }
            const auto it = get_recursive_iterators(
                node_index, element_begin, element_end );
            const auto squared_distance_left =
                node( it.child_left ).squared_signed_distance( query );
            const auto squared_distance_right =
                node( it.child_right ).squared_signed_distance( query );

            // Traverse the "nearest" child first, so that it has more chances
            // to prune the traversal of the other child.
            if( squared_distance_left < squared_distance_right )
            {
                if( squared_distance_left < squared_distance )
                {
                    closest_element_box_recursive( query, nearest_box,
                        squared_distance, it.child_left, element_begin,
                        it.element_middle, action, evaluated_element );
                }
                if( squared_distance_right < squared_distance )
                {
                    closest_element_box_recursive( query, nearest_box,
                        squared_distance, it.child_right, it.element_middle,
                        element_end, action, evaluated_element );
                }
            }
            else
            {
                if( squared_distance_right < squared_distance )
                {
                    closest_element_box_recursive( query, nearest_box,
                        squared_distance, it.child_right, it.element_middle,
                        element_end, action, evaluated_element );
                }
                if( squared_distance_left < squared_distance )
                {
                    closest_element_box_recursive( query, nearest_box,
                        squared_distance, it.child_left, element_begin,
                        it.element_middle, action, evaluated_element );
                }
            }
        }

        // Part of a tree: the elements [element_begin, element_end)
        struct Subtree
        {
            [[nodiscard]] index_t nb_elements() const
            {
                return element_end - element_begin;
            }

            index_t node_index;
            index_t element_begin;
            index_t element_end;
        };

        [[nodiscard]] Subtree root() const
        {
            return { ROOT_INDEX, 0, nb_bboxes() };
        }

        [[nodiscard]] std::array< Subtree, 2 > children(
            const Subtree& subtree ) const
        {
            const auto it = get_recursive_iterators( subtree.node_index,
                subtree.element_begin, subtree.element_end );
            return { Subtree{ it.child_left, subtree.element_begin,
                         it.element_middle },
                Subtree{
                    it.child_right, it.element_middle, subtree.element_end } };
        }

        template < typename ACTION >
        [[nodiscard]] std::vector< std::pair< index_t, index_t > >
            self_intersect( const ACTION& action ) const
        {
            return parallel_leaf_queries( *this, true, action );
        }

        template < typename ACTION >
        [[nodiscard]] std::vector< std::pair< index_t, index_t > >
            other_intersect( const AABBTree< dimension >& other_tree,
                const ACTION& action ) const
        {
            const auto& other = *other_tree.impl_;
            const auto nb_chunks = ( nb_bboxes() + LEAF_QUERY_CHUNK_SIZE - 1 )
                                   / LEAF_QUERY_CHUNK_SIZE;
            if( nb_chunks < MIN_PARALLEL_CHUNKS
                && other.nb_bboxes() > nb_bboxes() )
            {
                // Too few leaves in this tree to keep the threads busy:
                // also split the queries along the other tree subtrees
                return subtree_other_intersect( other, action );
            }
            return parallel_leaf_queries( other, false, action );
        }

        void collect_subtrees( const Subtree& subtree,
            index_t depth,
            std::vector< Subtree >& subtrees ) const
        {
            if( depth == 0
                || is_leaf( subtree.element_begin, subtree.element_end ) )
            {
                subtrees.push_back( subtree );
                return;
            }
            for( const auto& child : children( subtree ) )
            {
                collect_subtrees( child, depth - 1, subtrees );
            }
        }

        // Same result, in the same order, as parallel_leaf_queries: for each
        // leaf of this tree, the other tree subtrees are visited from left to
        // right, which is the depth-first order of a query starting at the
        // other tree root.
        template < typename ACTION >
        [[nodiscard]] std::vector< std::pair< index_t, index_t > >
            subtree_other_intersect(
                const Impl& other, const ACTION& action ) const
        {
            std::vector< Subtree > subtrees;
            other.collect_subtrees( other.root(), SUBTREE_DEPTH, subtrees );
            absl::FixedArray< std::vector< std::pair< index_t, index_t > > >
                subtree_pairs( subtrees.size() );
            // subtree_offsets[s][p] = first pair of leaf position p
            absl::FixedArray< std::vector< index_t > > subtree_offsets(
                subtrees.size() );
            for_each_in_parallel(
                static_cast< index_t >( subtrees.size() ), [&]( index_t s ) {
                    auto& pairs = subtree_pairs[s];
                    auto& offsets = subtree_offsets[s];
                    offsets.resize( nb_bboxes() + 1, NO_ID );
                    leaf_queries( root(), other, subtrees[s], false,
                        [this, &other, &action, &pairs, &offsets](
                            index_t position,
                            absl::Span< const Subtree > other_leaves ) {
                            offsets[position] = pairs.size();
                            add_leaf_pairs(
                                position, other, other_leaves, action, pairs );
                        } );
                    offsets[nb_bboxes()] = pairs.size();
                    // Leaves without any query
                    for( const auto position : ReverseRange{ nb_bboxes() } )
                    {
                        if( offsets[position] == NO_ID )
                        {
                            offsets[position] = offsets[position + 1];
                        }
                    }
                } );
            std::size_t nb_pairs{ 0 };
            for( const auto& pairs : subtree_pairs )
            {
                nb_pairs += pairs.size();
            }
            std::vector< std::pair< index_t, index_t > > result;
            result.reserve( nb_pairs );
            for( const auto position : Range{ nb_bboxes() } )
            {
                for( const auto s : Indices{ subtrees } )
                {
                    const auto& pairs = subtree_pairs[s];
                    const auto& offsets = subtree_offsets[s];
                    result.insert( result.end(),
                        pairs.begin() + offsets[position],
                        pairs.begin() + offsets[position + 1] );
                }
            }
            return result;
        }

        template < typename ACTION >
        [[nodiscard]] std::vector< std::pair< index_t, index_t > >
            parallel_leaf_queries( const Impl& other,
                bool only_next_elements,
                const ACTION& action ) const
        {
            // The leaves are grouped by subtrees: neighbors share their
            // queries
            std::vector< Subtree > chunks;
            index_t depth{ 0 };
            while( ( nb_bboxes() >> depth ) > LEAF_QUERY_CHUNK_SIZE )
            {
                depth++;
            }
            collect_subtrees( root(), depth, chunks );
            absl::FixedArray< std::vector< std::pair< index_t, index_t > > >
                chunk_pairs( chunks.size() );
            for_each_in_parallel(
                static_cast< index_t >( chunks.size() ), [&]( index_t chunk ) {
                    auto& pairs = chunk_pairs[chunk];
                    leaf_queries( chunks[chunk], other, other.root(),
                        only_next_elements,
                        [this, &other, &action, &pairs]( index_t position,
                            absl::Span< const Subtree > other_leaves ) {
                            add_leaf_pairs(
                                position, other, other_leaves, action, pairs );
                        } );
                } );
            std::size_t nb_pairs{ 0 };
            for( const auto& pairs : chunk_pairs )
            {
                nb_pairs += pairs.size();
            }
            std::vector< std::pair< index_t, index_t > > result;
            result.reserve( nb_pairs );
            for( auto& pairs : chunk_pairs )
            {
                absl::c_move( pairs, std::back_inserter( result ) );
            }
            return result;
        }

        template < typename ACTION >
        void add_leaf_pairs( index_t position,
            const Impl& other,
            absl::Span< const Subtree > other_leaves,
            const ACTION& action,
            std::vector< std::pair< index_t, index_t > >& pairs ) const
        {
            const auto element = element_order( position );
            for( const auto& other_leaf : other_leaves )
            {
                const auto other_element =
                    other.element_order( other_leaf.element_begin );
                if( action( element, other_element ) )
                {
                    pairs.emplace_back( element, other_element );
                }
            }
        }

        // Find the leaves of the other tree whose box intersects the box of
        // each leaf of this tree: leaf_query( position, other_leaves ) is
        // called on the leaves of queries from left to right, except the ones
        // without any other leaf. The other leaves are also given from left to
        // right.
        // Both trees are traversed together: the subtrees kept for a node are
        // the only ones tested for its children, instead of starting again
        // from the other tree root for each leaf.
        // If only_next_elements, the other leaves are the ones after the
        // queried leaf (queries of a tree on itself).
        template < typename LeafQuery >
        void leaf_queries( const Subtree& queries,
            const Impl& other,
            const Subtree& other_subtree,
            bool only_next_elements,
            const LeafQuery& leaf_query ) const
        {
            std::vector< Subtree > candidates;
            other.add_candidates( node( queries.node_index ),
                only_next_elements ? queries.element_begin + 1 : 0,
                queries.nb_elements(), other_subtree, candidates );
            leaf_queries_recursive(
                queries, other, only_next_elements, leaf_query, 0, candidates );
        }

        // The candidates of a node are its other tree subtrees with an
        // intersecting box and no more elements than itself. They are stored
        // in the vector after the ones of its parents.
        template < typename LeafQuery >
        void leaf_queries_recursive( const Subtree& queries,
            const Impl& other,
            bool only_next_elements,
            const LeafQuery& leaf_query,
            index_t candidates_begin,
            std::vector< Subtree >& candidates ) const
        {
            const auto candidates_end =
                static_cast< index_t >( candidates.size() );
            if( candidates_begin == candidates_end )
            {
                return;
            }
            if( is_leaf( queries.element_begin, queries.element_end ) )
            {
                leaf_query(
                    queries.element_begin, absl::MakeConstSpan( candidates )
                                               .subspan( candidates_begin ) );
                return;
            }
            for( const auto& child : children( queries ) )
            {
                for( const auto candidate :
                    Range{ candidates_begin, candidates_end } )
                {
                    // Copy: the vector can be reallocated
                    const auto subtree = candidates[candidate];
                    other.add_candidates( node( child.node_index ),
                        only_next_elements ? child.element_begin + 1 : 0,
                        child.nb_elements(), subtree, candidates );
                }
                leaf_queries_recursive( child, other, only_next_elements,
                    leaf_query, candidates_end, candidates );
                candidates.erase(
                    candidates.begin() + candidates_end, candidates.end() );
            }
        }

        // Parts of the subtree, from left to right, which intersect the box
        // and have at most max_nb_elements elements. The parts without any
        // element from first_element are skipped.
        void add_candidates( const BoundingBox< dimension >& box,
            index_t first_element,
            index_t max_nb_elements,
            const Subtree& subtree,
            std::vector< Subtree >& candidates ) const
        {
            if( subtree.element_end <= first_element
                || !box.epsilon_intersects( node( subtree.node_index ) ) )
            {
                return;
            }
            if( subtree.nb_elements() <= max_nb_elements )
            {
                candidates.push_back( subtree );
                return;
            }
            for( const auto& child : children( subtree ) )
            {
                add_candidates(
                    box, first_element, max_nb_elements, child, candidates );
            }
        }

        template < typename BOX_FILTER, typename ACTION >
        bool generic_intersect_recursive( const BOX_FILTER& box_filter,
            index_t node_index,
            index_t element_begin,
            index_t element_end,
            ACTION& action ) const
        {
            OpenGeodeGeometryException::check_assertion(
                node_index < tree_.size(), "Node out of tree range" );
            OpenGeodeGeometryException::check_assertion(
                element_begin != element_end,
                "No iteration allowed start == end" );

            // Prune sub-tree that does not have intersection
            if( !box_filter( node( node_index ) ) )
            {
                return false;
            }

            if( is_leaf( element_begin, element_end ) )
            {
                return action( element_order( element_begin ) );
            }

            const auto it = get_recursive_iterators(
                node_index, element_begin, element_end );
            if( generic_intersect_recursive( box_filter, it.child_left,
                    element_begin, it.element_middle, action ) )
            {
                return true;
            }
            return generic_intersect_recursive( box_filter, it.child_right,
                it.element_middle, element_end, action );
        }

        [[nodiscard]] index_t closest_element_box_hint(
            const Point< dimension >& query ) const
        {
            index_t element_begin{ 0 };
            index_t element_end{ nb_bboxes() };
            index_t node_index{ Impl::ROOT_INDEX };
            while( !is_leaf( element_begin, element_end ) )
            {
                const auto it = get_recursive_iterators(
                    node_index, element_begin, element_end );
                if( node( it.child_left ).squared_signed_distance( query )
                    < node( it.child_right ).squared_signed_distance( query ) )
                {
                    element_end = it.element_middle;
                    node_index = it.child_left;
                }
                else
                {
                    element_begin = it.element_middle;
                    node_index = it.child_right;
                }
            }

            return element_order( element_begin );
        }

        void containing_boxes_recursive( index_t node_index,
            index_t element_begin,
            index_t element_end,
            const Point< dimension >& query,
            std::vector< index_t >& result ) const
        {
            OpenGeodeGeometryException::check_assertion(
                node_index < tree_.size(), "Node index out of tree" );
            OpenGeodeGeometryException::check_assertion(
                element_begin != element_end,
                "Begin and End indices should be different" );
            if( !node( node_index ).epsilon_contains( query ) )
            {
                return;
            }
            if( is_leaf( element_begin, element_end ) )
            {
                result.push_back( element_order( element_begin ) );
                return;
            }
            const auto it = get_recursive_iterators(
                node_index, element_begin, element_end );
            containing_boxes_recursive( it.child_left, element_begin,
                it.element_middle, query, result );
            containing_boxes_recursive(
                it.child_right, it.element_middle, element_end, query, result );
        }

    private:
        std::vector< Node > tree_;
        std::vector< index_t > element_order_;
    };

    template < index_t dimension >
    template < typename EvalDistance >
    std::tuple< index_t, double > AABBTree< dimension >::closest_element_box(
        const Point< dimension >& query, const EvalDistance& action ) const
    {
        if( nb_bboxes() == 0 )
        {
            return { NO_ID, 0 };
        }
        const auto hint = impl_->closest_element_box_hint( query );
        auto nearest_box = hint;
        auto distance = action( query, nearest_box );
        distance *= distance;
        if( !std::isfinite( distance ) )
        {
            nearest_box = NO_ID;
            distance = std::numeric_limits< double >::max();
        }
        // The hint element has already been evaluated
        impl_->closest_element_box_recursive( query, nearest_box, distance,
            Impl::ROOT_INDEX, 0, nb_bboxes(), action, hint );
        OpenGeodeGeometryException::check_assertion(
            nearest_box != NO_ID, "No box found" );
        return { nearest_box, std::sqrt( distance ) };
    }

    template < index_t dimension >
    template < typename EvalDistance >
    void AABBTree< dimension >::compute_point_element_box_distances(
        const Point< dimension >& query, const EvalDistance& action ) const
    {
        if( nb_bboxes() == 0 )
        {
            return;
        }
        auto nearest_box = NO_ID;
        auto distance = std::numeric_limits< double >::max();
        impl_->closest_element_box_recursive( query, nearest_box, distance,
            Impl::ROOT_INDEX, 0, nb_bboxes(), action, NO_ID );
    }

    template < index_t dimension >
    template < class EvalIntersection >
    void AABBTree< dimension >::compute_bbox_element_bbox_intersections(
        const BoundingBox< dimension >& box, EvalIntersection& action ) const
    {
        const auto box_filter = [&box]( const auto& inner_box ) {
            return inner_box.epsilon_intersects( box );
        };
        compute_generic_element_bbox_intersections( box_filter, action );
    }

    template < index_t dimension >
    template < class EvalIntersection >
    std::vector< std::pair< index_t, index_t > >
        AABBTree< dimension >::compute_self_element_bbox_intersections(
            const EvalIntersection& action ) const
    {
        if( nb_bboxes() == 0 )
        {
            return {};
        }
        return impl_->self_intersect( action );
    }

    template < index_t dimension >
    template < class EvalIntersection >
    std::vector< std::pair< index_t, index_t > >
        AABBTree< dimension >::compute_other_element_bbox_intersections(
            const AABBTree< dimension >& other_tree,
            const EvalIntersection& action ) const
    {
        if( nb_bboxes() == 0 || other_tree.nb_bboxes() == 0 )
        {
            return {};
        }
        return impl_->other_intersect( other_tree, action );
    }

    template < index_t dimension >
    template < class EvalIntersection >
    void AABBTree< dimension >::compute_ray_element_bbox_intersections(
        const Ray< dimension >& ray, EvalIntersection& action ) const
    {
        const auto box_filter = [&ray]( const auto& box ) {
            return box.epsilon_intersects( ray );
        };
        compute_generic_element_bbox_intersections( box_filter, action );
    }

    template < index_t dimension >
    template < class EvalIntersection >
    void AABBTree< dimension >::compute_line_element_bbox_intersections(
        const InfiniteLine< dimension >& line, EvalIntersection& action ) const
    {
        const auto box_filter = [&line]( const auto& box ) {
            return box.epsilon_intersects( line );
        };
        compute_generic_element_bbox_intersections( box_filter, action );
    }

    template < index_t dimension >
    template < class EvalBox, class EvalIntersection >
    void AABBTree< dimension >::compute_generic_element_bbox_intersections(
        const EvalBox& box_filter, EvalIntersection& action ) const
    {
        if( nb_bboxes() == 0 )
        {
            return;
        }
        impl_->generic_intersect_recursive(
            box_filter, Impl::ROOT_INDEX, 0, nb_bboxes(), action );
    }

    template < index_t dimension >
    template < class EvalIntersection >
    void AABBTree< dimension >::compute_triangle_element_bbox_intersections(
        const Triangle< dimension >& triangle, EvalIntersection& action ) const
    {
        const auto box_filter = [&triangle]( const auto& box ) {
            return box.epsilon_intersects( triangle );
        };
        compute_generic_element_bbox_intersections( box_filter, action );
    }

    template < index_t dimension >
    template < class EvalIntersection >
    void AABBTree< dimension >::compute_segment_element_bbox_intersections(
        const Segment< dimension >& segment, EvalIntersection& action ) const
    {
        const auto box_filter = [&segment]( const auto& box ) {
            return box.epsilon_intersects( segment );
        };
        compute_generic_element_bbox_intersections( box_filter, action );
    }
} // namespace geode
