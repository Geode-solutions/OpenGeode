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

#include <cmath>
#include <memory>
#include <string_view>
#include <vector>

#include <geode/basic/internal/progress_steps.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/progress_operation.hpp>
#include <geode/basic/range.hpp>
#include <geode/basic/uuid.hpp>

#include <geode/tests/common.hpp>

namespace
{
    absl::Time start_time()
    {
        return absl::FromUnixSeconds( 1000 );
    }

    absl::Time later()
    {
        return start_time() + absl::Seconds( 5 );
    }

    std::optional< geode::uuid > start_logger(
        geode::internal::ProgressTree& tree,
        const geode::uuid& id,
        const std::optional< geode::uuid >& parent,
        bool root )
    {
        return tree.start( id, parent, root, geode::Logger::LEVEL::info,
            "message", 10, start_time() );
    }

    const geode::ProgressNode& find_node(
        const geode::ProgressOperation& operation, const geode::uuid& id )
    {
        for( const auto& node : operation.loggers )
        {
            if( node.id == id )
            {
                return node;
            }
        }
        throw geode::OpenGeodeBasicException{ nullptr,
            geode::OpenGeodeException::TYPE::internal, "[Test] Logger ",
            id.string(), " not found in snapshot" };
    }

    void test_root_starts_operation()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid root;
        const auto operation = start_logger( tree, root, std::nullopt, true );
        geode::OpenGeodeBasicException::test(
            operation == root, "[Test] A root should start an operation" );
        const auto snapshot = tree.snapshot( root, later() );
        geode::OpenGeodeBasicException::test(
            snapshot.id == root, "[Test] Operation id should be the root id" );
        geode::OpenGeodeBasicException::test( snapshot.loggers.size() == 1,
            "[Test] Operation should contain its root only" );
        geode::OpenGeodeBasicException::test(
            snapshot.loggers[0].kind == geode::PROGRESS_KIND::root,
            "[Test] Root kind should be root" );
        geode::OpenGeodeBasicException::test(
            snapshot.status == geode::PROGRESS_STATUS::running,
            "[Test] Operation should be running" );
        geode::OpenGeodeBasicException::test(
            snapshot.elapsed == absl::Seconds( 5 ),
            "[Test] Elapsed time should be measured from the root start" );
    }

    void test_unmarked_parentless_is_independent()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid logger;
        const auto operation =
            start_logger( tree, logger, std::nullopt, false );
        geode::OpenGeodeBasicException::test( !operation,
            "[Test] An unmarked logger should not start an operation" );
        geode::OpenGeodeBasicException::test( tree.is_active( logger ),
            "[Test] An independent logger should be active" );
    }

    void test_child_joins_operation()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid root;
        const geode::uuid child;
        start_logger( tree, root, std::nullopt, true );
        const auto operation = start_logger( tree, child, root, false );
        geode::OpenGeodeBasicException::test( operation == root,
            "[Test] A child should join its parent's operation" );
        const auto snapshot = tree.snapshot( root, later() );
        geode::OpenGeodeBasicException::test( snapshot.loggers.size() == 2,
            "[Test] Operation should contain the root and the child" );
        const auto& node = find_node( snapshot, child );
        geode::OpenGeodeBasicException::test(
            node.kind == geode::PROGRESS_KIND::descendant,
            "[Test] Child kind should be descendant" );
        geode::OpenGeodeBasicException::test(
            node.parent == root, "[Test] Child parent should be the root" );
    }

    void test_root_marker_with_parent_nests()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid root;
        const geode::uuid inner_root;
        start_logger( tree, root, std::nullopt, true );
        const auto operation = start_logger( tree, inner_root, root, true );
        geode::OpenGeodeBasicException::test( operation == root,
            "[Test] A root with a parent should nest in its parent's "
            "operation" );
        const auto snapshot = tree.snapshot( root, later() );
        const auto& node = find_node( snapshot, inner_root );
        geode::OpenGeodeBasicException::test(
            node.kind == geode::PROGRESS_KIND::descendant,
            "[Test] Nested root kind should be descendant" );
        geode::OpenGeodeBasicException::test( node.parent == root,
            "[Test] Nested root parent should be the outer root" );
    }

    void test_root_marker_under_independent_starts_operation()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid independent;
        const geode::uuid root;
        start_logger( tree, independent, std::nullopt, false );
        const auto operation = start_logger( tree, root, independent, true );
        geode::OpenGeodeBasicException::test( operation == root,
            "[Test] A root whose parent is in no operation should start "
            "one" );
        const auto snapshot = tree.snapshot( root, later() );
        geode::OpenGeodeBasicException::test( !snapshot.loggers[0].parent,
            "[Test] An operation root should have no parent" );
    }

    void test_orphan_single_operation()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid root;
        const geode::uuid orphan;
        start_logger( tree, root, std::nullopt, true );
        const auto operation =
            start_logger( tree, orphan, std::nullopt, false );
        geode::OpenGeodeBasicException::test( operation == root,
            "[Test] A parentless logger should join the only operation" );
        const auto snapshot = tree.snapshot( root, later() );
        const auto& node = find_node( snapshot, orphan );
        geode::OpenGeodeBasicException::test(
            node.kind == geode::PROGRESS_KIND::orphan && !node.parent,
            "[Test] Parentless logger in an operation should be an orphan" );

        const geode::uuid other_root;
        const geode::uuid lost;
        start_logger( tree, other_root, std::nullopt, true );
        const auto no_operation =
            start_logger( tree, lost, std::nullopt, false );
        geode::OpenGeodeBasicException::test( !no_operation,
            "[Test] A parentless logger should join no operation when two "
            "are active" );
    }

    void test_parent_ends_first_relinks()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid root;
        const geode::uuid middle;
        const geode::uuid leaf;
        start_logger( tree, root, std::nullopt, true );
        start_logger( tree, middle, root, false );
        start_logger( tree, leaf, middle, false );
        const auto middle_operation =
            tree.end( middle, geode::PROGRESS_STATUS::completed, later() );
        geode::OpenGeodeBasicException::test( middle_operation == root,
            "[Test] Ending a child should return its operation" );
        const auto snapshot = tree.snapshot( root, later() );
        geode::OpenGeodeBasicException::test( snapshot.loggers.size() == 2,
            "[Test] Ended logger should be removed at once" );
        geode::OpenGeodeBasicException::test(
            find_node( snapshot, leaf ).parent == root,
            "[Test] Leaf should be re-linked to the root" );

        tree.end( root, geode::PROGRESS_STATUS::completed, later() );
        geode::OpenGeodeBasicException::test(
            tree.is_active( leaf ), "[Test] Leaf should still be active" );
        geode::OpenGeodeBasicException::test(
            !tree.update( leaf, 1, 10, later() ),
            "[Test] Leaf should belong to no operation after the root end" );
        geode::OpenGeodeBasicException::test(
            !tree.end( leaf, geode::PROGRESS_STATUS::completed, later() ),
            "[Test] Leaf end should belong to no operation" );
    }

    void test_root_end_status()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid root;
        const geode::uuid child;
        start_logger( tree, root, std::nullopt, true );
        start_logger( tree, child, root, false );
        const auto operation =
            tree.end( root, geode::PROGRESS_STATUS::cancelled, later() );
        geode::OpenGeodeBasicException::test(
            operation == root, "[Test] Root end should return its operation" );
        const auto snapshot = tree.snapshot( root, later() );
        geode::OpenGeodeBasicException::test(
            snapshot.status == geode::PROGRESS_STATUS::cancelled,
            "[Test] Operation status should be the root end status" );
        geode::OpenGeodeBasicException::test( snapshot.loggers.empty(),
            "[Test] Ended operation should have no logger" );
        geode::OpenGeodeBasicException::test(
            !tree.is_active( root ), "[Test] Ended root should not be active" );
        tree.end( child, geode::PROGRESS_STATUS::failed, later() );
        geode::OpenGeodeBasicException::test( !tree.is_active( child ),
            "[Test] Ended child should not be active" );
    }

    void test_update()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid root;
        start_logger( tree, root, std::nullopt, true );
        const auto operation = tree.update( root, 3, 12, later() );
        geode::OpenGeodeBasicException::test(
            operation == root, "[Test] Update should return its operation" );
        const auto snapshot = tree.snapshot( root, later() );
        const auto& node = snapshot.loggers[0];
        geode::OpenGeodeBasicException::test(
            node.current == 3 && node.nb_steps == 12,
            "[Test] Update should store current and number of steps" );
        geode::OpenGeodeBasicException::test(
            !tree.update( geode::uuid{}, 1, 1, later() ),
            "[Test] Update of an unknown logger should return no "
            "operation" );
    }

    void test_update_never_lowers()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid root;
        start_logger( tree, root, std::nullopt, true );
        tree.update( root, 7, 12, later() );
        tree.update( root, 5, 10, later() );
        const auto snapshot = tree.snapshot( root, later() );
        const auto& node = snapshot.loggers[0];
        geode::OpenGeodeBasicException::test(
            node.current == 7 && node.nb_steps == 12,
            "[Test] A stale update (lower current step) should be ignored "
            "entirely" );
    }

    void test_live_steps()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid root;
        const geode::uuid child;
        auto root_steps =
            std::make_shared< geode::internal::ProgressSteps >( 4 );
        tree.start( root, std::nullopt, true, geode::Logger::LEVEL::info,
            "root", root_steps, start_time() );
        start_logger( tree, child, root, false );
        tree.update( root, 1, 4, later() );
        root_steps->increment( 3 );
        auto snapshot = tree.snapshot( root, later() );
        geode::OpenGeodeBasicException::test(
            find_node( snapshot, root ).current == 3
                && find_node( snapshot, root ).nb_steps == 4,
            "[Test] A snapshot should read the live steps" );
        geode::OpenGeodeBasicException::test(
            std::fabs( snapshot.fraction - 0.75 ) < 1e-12,
            "[Test] The fraction should use the live steps" );
        root_steps->increment_nb_steps( 4 );
        tree.update( root, 5, 6, later() );
        snapshot = tree.snapshot( root, later() );
        geode::OpenGeodeBasicException::test(
            find_node( snapshot, root ).current == 5
                && find_node( snapshot, root ).nb_steps == 8,
            "[Test] Live steps and last update: the highest wins" );
    }

    void check_fraction( geode::internal::ProgressTree& tree,
        const geode::uuid& operation,
        double expected,
        std::string_view message )
    {
        const auto fraction = tree.snapshot( operation, later() ).fraction;
        geode::OpenGeodeBasicException::test(
            std::fabs( fraction - expected ) < 1e-12, "[Test] ", message,
            ": fraction is ", fraction, ", should be ", expected );
    }

    void test_child_fills_current_step()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid root;
        const geode::uuid child;
        start_logger( tree, root, std::nullopt, true );
        start_logger( tree, child, root, false );
        tree.update( root, 1, 4, later() );
        tree.update( child, 5, 10, later() );
        check_fraction( tree, root, 0.375,
            "A child should fill its parent's current step" );
    }

    void test_parallel_children_capped()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid root;
        start_logger( tree, root, std::nullopt, true );
        tree.update( root, 1, 2, later() );
        for( const auto child_index : geode::Range{ 3 } )
        {
            geode_unused( child_index );
            const geode::uuid child;
            start_logger( tree, child, root, false );
            tree.update( child, 1, 1, later() );
        }
        check_fraction( tree, root, 1.,
            "Parallel children should be capped by the remaining steps" );
    }

    void test_zero_total_child()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid root;
        const geode::uuid child;
        start_logger( tree, root, std::nullopt, true );
        start_logger( tree, child, root, false );
        tree.update( root, 1, 4, later() );
        tree.update( child, 7, 0, later() );
        check_fraction(
            tree, root, 0.25, "A child without total should add nothing" );
    }

    void test_growing_total_never_decreases()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid root;
        start_logger( tree, root, std::nullopt, true );
        tree.update( root, 1, 2, later() );
        check_fraction( tree, root, 0.5, "Root half done" );
        tree.update( root, 1, 4, later() );
        check_fraction( tree, root, 0.5,
            "A growing total should not decrease the fraction" );
    }

    void test_completed_root_is_one()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid root;
        start_logger( tree, root, std::nullopt, true );
        tree.update( root, 3, 10, later() );
        tree.end( root, geode::PROGRESS_STATUS::completed, later() );
        check_fraction(
            tree, root, 1., "A completed operation should be done" );
    }

    void test_chain_most_recent_child()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid root;
        const geode::uuid first;
        const geode::uuid second;
        const geode::uuid leaf;
        start_logger( tree, root, std::nullopt, true );
        start_logger( tree, first, root, false );
        start_logger( tree, second, root, false );
        start_logger( tree, leaf, second, false );
        const auto snapshot = tree.snapshot( root, later() );
        const std::vector< geode::index_t > expected{ 0, 2, 3 };
        geode::OpenGeodeBasicException::test( snapshot.chain == expected,
            "[Test] Chain should follow the most recently started child" );
    }
    void check_sent( geode::internal::ProgressTree& tree,
        const geode::uuid& operation,
        absl::Duration elapsed,
        bool expected )
    {
        const auto now = start_time() + elapsed;
        const auto sent = tree.should_send( operation, now );
        geode::OpenGeodeBasicException::test( sent == expected,
            "[Test] Snapshot at ", absl::FormatDuration( elapsed ),
            expected ? " should" : " should not", " be sent" );
        if( sent )
        {
            geode::OpenGeodeBasicException::test(
                tree.snapshot( operation, now ).id == operation,
                "[Test] Snapshot should be of the operation" );
        }
    }

    void test_throttle()
    {
        geode::internal::ProgressTree tree;
        const geode::uuid root;
        start_logger( tree, root, std::nullopt, true );
        check_sent( tree, root, absl::ZeroDuration(), true );
        tree.update( root, 1, 10, start_time() + absl::Milliseconds( 500 ) );
        check_sent( tree, root, absl::Milliseconds( 500 ), false );
        tree.update( root, 2, 10, start_time() + absl::Milliseconds( 1100 ) );
        check_sent( tree, root, absl::Milliseconds( 1100 ), true );
        tree.end( root, geode::PROGRESS_STATUS::completed,
            start_time() + absl::Milliseconds( 1200 ) );
        check_sent( tree, root, absl::Milliseconds( 1200 ), true );
    }
} // namespace

void test()
{
    test_root_starts_operation();
    test_unmarked_parentless_is_independent();
    test_child_joins_operation();
    test_root_marker_with_parent_nests();
    test_root_marker_under_independent_starts_operation();
    test_orphan_single_operation();
    test_parent_ends_first_relinks();
    test_root_end_status();
    test_update();
    test_update_never_lowers();
    test_live_steps();
    test_child_fills_current_step();
    test_parallel_children_capped();
    test_zero_total_child();
    test_growing_total_never_decreases();
    test_completed_root_is_one();
    test_chain_most_recent_child();
    test_throttle();
}

OPENGEODE_TEST( "progress-tree" )
