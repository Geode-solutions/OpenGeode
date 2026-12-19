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

#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <vector>

#include <async++.h>

#include <absl/algorithm/container.h>
#include <absl/container/flat_hash_map.h>
#include <absl/time/clock.h>
#include <absl/time/time.h>

#include <geode/basic/cancellation.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/progress_logger.hpp>
#include <geode/basic/progress_logger_client.hpp>
#include <geode/basic/progress_logger_manager.hpp>
#include <geode/basic/progress_operation.hpp>
#include <geode/basic/range.hpp>
#include <geode/basic/uuid.hpp>

#include <geode/tests/common.hpp>

namespace
{
    struct Recorder
    {
        std::mutex mutex;
        std::vector< geode::ProgressOperation > operations;
        std::vector< geode::uuid > updated_loggers;
    };

    Recorder& recorder()
    {
        static Recorder instance;
        return instance;
    }

    class RecordingClient : public geode::ProgressLoggerClient
    {
    public:
        static std::vector< geode::ProgressOperation > take()
        {
            auto& records = recorder();
            const std::lock_guard< std::mutex > locking{ records.mutex };
            auto result = std::move( records.operations );
            records.operations.clear();
            return result;
        }

        /*!
         * Number of per-logger update events received for the logger since
         * the last call; forget the others.
         */
        static std::size_t take_updates( const geode::uuid& id )
        {
            auto& records = recorder();
            const std::lock_guard< std::mutex > locking{ records.mutex };
            const auto count = static_cast< std::size_t >(
                absl::c_count( records.updated_loggers, id ) );
            records.updated_loggers.clear();
            return count;
        }

    private:
        void start( const geode::uuid& /*progress_logger_id*/,
            geode::Logger::LEVEL /*level*/,
            const std::string& /*message*/,
            geode::index_t /*nb_steps*/ ) override
        {
        }

        void update( const geode::uuid& progress_logger_id,
            geode::Logger::LEVEL /*level*/,
            geode::index_t /*current_step*/,
            geode::index_t /*nb_steps*/ ) override
        {
            auto& records = recorder();
            const std::lock_guard< std::mutex > locking{ records.mutex };
            records.updated_loggers.push_back( progress_logger_id );
        }

        void completed( const geode::uuid& /*progress_logger_id*/,
            geode::Logger::LEVEL /*level*/ ) override
        {
        }

        void failed( const geode::uuid& /*progress_logger_id*/,
            geode::Logger::LEVEL /*level*/ ) override
        {
        }

        void operation_update(
            const geode::ProgressOperation& operation ) override
        {
            auto& records = recorder();
            const std::lock_guard< std::mutex > locking{ records.mutex };
            records.operations.push_back( operation );
        }
    };

    std::atomic< bool > client_throws{ false };

    class ThrowingClient : public geode::ProgressLoggerClient
    {
        void start( const geode::uuid& /*progress_logger_id*/,
            geode::Logger::LEVEL /*level*/,
            const std::string& /*message*/,
            geode::index_t /*nb_steps*/ ) override
        {
            throw_if_enabled();
        }

        void update( const geode::uuid& /*progress_logger_id*/,
            geode::Logger::LEVEL /*level*/,
            geode::index_t /*current_step*/,
            geode::index_t /*nb_steps*/ ) override
        {
        }

        void completed( const geode::uuid& /*progress_logger_id*/,
            geode::Logger::LEVEL /*level*/ ) override
        {
            throw_if_enabled();
        }

        void failed( const geode::uuid& /*progress_logger_id*/,
            geode::Logger::LEVEL /*level*/ ) override
        {
        }

        void operation_update(
            const geode::ProgressOperation& /*operation*/ ) override
        {
            throw_if_enabled();
        }

        static void throw_if_enabled()
        {
            if( client_throws )
            {
                throw std::runtime_error{ "[Test] Throwing client" };
            }
        }
    };

    const geode::ProgressNode* find_node(
        const geode::ProgressOperation& operation, const geode::uuid& id )
    {
        for( const auto& node : operation.loggers )
        {
            if( node.id == id )
            {
                return &node;
            }
        }
        return nullptr;
    }

    /*!
     * The returned node points into operations: keep them alive.
     */
    const geode::ProgressNode* find_node_in_any(
        const std::vector< geode::ProgressOperation >& operations,
        const geode::uuid& id )
    {
        for( const auto& operation : operations )
        {
            if( const auto* node = find_node( operation, id ) )
            {
                return node;
            }
        }
        return nullptr;
    }

    /*!
     * Set the operation refresh interval for one test, then restore the
     * default.
     */
    class RefreshInterval
    {
    public:
        explicit RefreshInterval( absl::Duration interval )
        {
            geode::ProgressLoggerManager::set_operation_refresh_interval(
                interval );
        }

        ~RefreshInterval()
        {
            geode::ProgressLoggerManager::set_operation_refresh_interval(
                absl::Seconds( 1 ) );
        }

        RefreshInterval( const RefreshInterval& ) = delete;
        RefreshInterval& operator=( const RefreshInterval& ) = delete;
        RefreshInterval( RefreshInterval&& ) = delete;
        RefreshInterval& operator=( RefreshInterval&& ) = delete;
    };

    void test_increments()
    {
        geode::index_t nb{ 30000 };
        geode::ProgressLogger logger{ geode::Logger::LEVEL::info,
            "Cool message", nb };
        for( const auto i : geode::Range{ nb } )
        {
            auto test = 0;
            for( const auto ii : geode::Range{ i, nb } )
            {
                test += ii;
            }
            logger.increment();
            logger.increment_nb_steps();
        }
        for( const auto i : geode::Range{ nb } )
        {
            auto test = 0;
            for( const auto ii : geode::Range{ i, nb } )
            {
                test += ii;
            }
            logger.increment();
        }
    }

    void test_implicit_parent()
    {
        const RefreshInterval every_event{ absl::ZeroDuration() };
        RecordingClient::take();
        geode::uuid root_id;
        geode::uuid child_id;
        {
            geode::ProgressLogger root{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "op", 2 };
            root_id = root.id();
            {
                geode::ProgressLogger child{ geode::Logger::LEVEL::info, "c",
                    1 };
                child_id = child.id();
                child.increment();
            }
            root.increment();
            root.increment();
        }
        const auto operations = RecordingClient::take();
        geode::OpenGeodeBasicException::test( operations.size() >= 2,
            "[Test] Operation should be sent at root start and end" );
        for( const auto& operation : operations )
        {
            geode::OpenGeodeBasicException::test( operation.id == root_id,
                "[Test] Every snapshot should belong to the root operation" );
        }
        const auto& first = operations.front();
        geode::OpenGeodeBasicException::test(
            first.status == geode::PROGRESS_STATUS::running
                && first.loggers.size() == 1
                && first.loggers[0].kind == geode::PROGRESS_KIND::root,
            "[Test] First snapshot should be the root start" );
        geode::OpenGeodeBasicException::test(
            operations.back().status == geode::PROGRESS_STATUS::completed,
            "[Test] Last snapshot should be completed" );
        const auto* child = find_node_in_any( operations, child_id );
        geode::OpenGeodeBasicException::test(
            child != nullptr && child->parent == root_id
                && child->kind == geode::PROGRESS_KIND::descendant,
            "[Test] Child should have the root as implicit parent" );
    }

    void test_explicit_parent_in_task()
    {
        const RefreshInterval every_event{ absl::ZeroDuration() };
        RecordingClient::take();
        geode::uuid child_id;
        geode::uuid root_id;
        {
            geode::ProgressLogger root{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "op", 1 };
            root_id = root.id();
            child_id = async::spawn( [&root] {
                geode::ProgressLogger child{ root, geode::Logger::LEVEL::info,
                    "task", 1 };
                child.increment();
                return child.id();
            } ).get();
            root.increment();
        }
        const auto operations = RecordingClient::take();
        const auto* child = find_node_in_any( operations, child_id );
        geode::OpenGeodeBasicException::test(
            child != nullptr && child->parent == root_id
                && child->kind == geode::PROGRESS_KIND::descendant,
            "[Test] Task logger should have the explicit parent" );
    }

    void test_root_nests_under_active_logger()
    {
        const RefreshInterval every_event{ absl::ZeroDuration() };
        RecordingClient::take();
        geode::uuid outer_id;
        geode::uuid inner_id;
        {
            geode::ProgressLogger outer{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "outer", 1 };
            outer_id = outer.id();
            {
                geode::ProgressLogger inner{ geode::ProgressLogger::root,
                    geode::Logger::LEVEL::info, "inner", 1 };
                inner_id = inner.id();
                inner.increment();
            }
            outer.increment();
        }
        const auto operations = RecordingClient::take();
        for( const auto& operation : operations )
        {
            geode::OpenGeodeBasicException::test( operation.id == outer_id,
                "[Test] A nested root should not start another operation" );
        }
        const auto* inner = find_node_in_any( operations, inner_id );
        geode::OpenGeodeBasicException::test(
            inner != nullptr && inner->parent == outer_id
                && inner->kind == geode::PROGRESS_KIND::descendant,
            "[Test] Nested root should be a descendant of the outer root" );
    }

    void test_destroyed_on_other_thread()
    {
        const RefreshInterval every_event{ absl::ZeroDuration() };
        RecordingClient::take();
        geode::uuid root_id;
        geode::uuid other_id;
        geode::uuid next_id;
        {
            geode::ProgressLogger root{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "op", 1 };
            root_id = root.id();
            auto other = std::make_unique< geode::ProgressLogger >(
                geode::Logger::LEVEL::info, "other", 1 );
            other_id = other->id();
            std::thread destroyer{ [&other] {
                other.reset();
            } };
            destroyer.join();
            geode::OpenGeodeBasicException::test(
                !geode::ProgressLoggerManager::is_active( other_id ),
                "[Test] Logger destroyed on another thread should end" );
            geode::ProgressLogger next{ geode::Logger::LEVEL::info, "next", 1 };
            next_id = next.id();
            next.increment();
            root.increment();
        }
        const auto operations = RecordingClient::take();
        const auto* next = find_node_in_any( operations, next_id );
        geode::OpenGeodeBasicException::test(
            next != nullptr && next->parent == root_id,
            "[Test] Next logger should skip the ended one and have the root "
            "as parent" );
    }

    /*!
     * In the first snapshot listing the child, the root should be at the
     * given step.
     */
    void check_root_when_child_starts( const geode::uuid& root_id,
        const geode::uuid& child_id,
        geode::index_t expected,
        std::string_view context )
    {
        const auto operations = RecordingClient::take();
        for( const auto& operation : operations )
        {
            if( find_node( operation, child_id ) == nullptr )
            {
                continue;
            }
            const auto* root = find_node( operation, root_id );
            geode::OpenGeodeBasicException::test(
                root != nullptr && root->current == expected, "[Test] ",
                context, ": root should be at ", expected,
                " when the child starts, got ",
                root != nullptr ? root->current : geode::NO_ID );
            return;
        }
        throw geode::OpenGeodeBasicException{ nullptr,
            geode::OpenGeodeException::TYPE::internal, "[Test] ", context,
            ": no snapshot lists the child" };
    }

    void test_held_steps_sent_when_child_starts()
    {
        const RefreshInterval every_event{ absl::ZeroDuration() };
        RecordingClient::take();
        geode::uuid root_id;
        geode::uuid child_id;
        {
            geode::ProgressLogger root{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "held", 10 };
            root_id = root.id();
            root.set_refresh_interval( absl::Hours( 1 ) );
            for( const auto step : geode::Range{ 4 } )
            {
                geode_unused( step );
                root.increment();
            }
            {
                geode::ProgressLogger child{ geode::Logger::LEVEL::info,
                    "child", 1 };
                child_id = child.id();
                child.increment();
            }
            root.increment( 6 );
        }
        check_root_when_child_starts( root_id, child_id, 4, "Implicit" );
    }

    void test_held_steps_sent_when_task_child_starts()
    {
        const RefreshInterval every_event{ absl::ZeroDuration() };
        RecordingClient::take();
        geode::uuid root_id;
        geode::uuid child_id;
        {
            geode::ProgressLogger root{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "held", 10 };
            root_id = root.id();
            root.set_refresh_interval( absl::Hours( 1 ) );
            for( const auto step : geode::Range{ 4 } )
            {
                geode_unused( step );
                root.increment();
            }
            child_id = async::spawn( [&root] {
                geode::ProgressLogger child{ root, geode::Logger::LEVEL::info,
                    "task", 1 };
                child.increment();
                return child.id();
            } ).get();
            root.increment( 6 );
        }
        check_root_when_child_starts( root_id, child_id, 4, "Explicit" );
    }

    void test_child_start_sends_no_logger_update()
    {
        const RefreshInterval every_event{ absl::ZeroDuration() };
        RecordingClient::take();
        geode::uuid root_id;
        {
            geode::ProgressLogger root{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "idle", 1 };
            root_id = root.id();
            root.set_refresh_interval( absl::Hours( 1 ) );
            RecordingClient::take_updates( root_id );
            {
                geode::ProgressLogger child{ geode::Logger::LEVEL::info,
                    "child", 1 };
                child.increment();
            }
            geode::OpenGeodeBasicException::test(
                RecordingClient::take_updates( root_id ) == 0,
                "[Test] A child start should send no update of its parent" );
            root.increment();
        }
        RecordingClient::take();
    }

    void test_parent_incremented_between_children()
    {
        const RefreshInterval every_event{ absl::ZeroDuration() };
        geode::ProgressLoggerManager::set_console_output( false );
        RecordingClient::take();
        constexpr geode::index_t nb_children{ 1000 };
        geode::uuid root_id;
        absl::flat_hash_map< geode::uuid, geode::index_t > children;
        std::size_t nb_root_updates{ 0 };
        const auto begin = absl::Now();
        {
            geode::ProgressLogger root{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "loop", nb_children };
            root_id = root.id();
            RecordingClient::take_updates( root_id );
            for( const auto child_index : geode::Range{ nb_children } )
            {
                {
                    geode::ProgressLogger child{ geode::Logger::LEVEL::debug,
                        "short", 1 };
                    children.emplace( child.id(), child_index );
                    child.increment();
                }
                root.increment();
            }
            nb_root_updates = RecordingClient::take_updates( root_id );
        }
        const auto elapsed = absl::Now() - begin;
        geode::ProgressLoggerManager::set_console_output( true );
        const auto max_updates =
            static_cast< std::size_t >( elapsed / absl::Seconds( 1 ) ) + 1;
        geode::OpenGeodeBasicException::test( nb_root_updates <= max_updates,
            "[Test] ", nb_root_updates, " root updates for ", nb_children,
            " children in ", absl::FormatDuration( elapsed ),
            ", should be at most ", max_updates );
        geode::index_t nb_checked{ 0 };
        for( const auto& operation : RecordingClient::take() )
        {
            const auto* root = find_node( operation, root_id );
            for( const auto& node : operation.loggers )
            {
                const auto child = children.find( node.id );
                if( child == children.end() )
                {
                    continue;
                }
                geode::OpenGeodeBasicException::test(
                    root != nullptr && root->current == child->second,
                    "[Test] Root should be at ", child->second, " when child ",
                    child->second, " starts" );
                children.erase( child );
                nb_checked++;
            }
        }
        geode::OpenGeodeBasicException::test( nb_checked == nb_children,
            "[Test] Every child should be listed in a snapshot" );
    }

    /*!
     * The last snapshot sent should show the root at the given step and the
     * given fraction.
     */
    void check_last_snapshot( const geode::uuid& root_id,
        geode::index_t expected_current,
        double expected_fraction,
        std::string_view context )
    {
        const auto operations = RecordingClient::take();
        geode::OpenGeodeBasicException::test( !operations.empty(), "[Test] ",
            context, ": a snapshot should be sent" );
        const auto& last = operations.back();
        const auto* root = find_node( last, root_id );
        geode::OpenGeodeBasicException::test(
            root != nullptr && root->current == expected_current, "[Test] ",
            context, ": root should be at ", expected_current, ", got ",
            root != nullptr ? root->current : geode::NO_ID );
        geode::OpenGeodeBasicException::test(
            std::fabs( last.fraction - expected_fraction ) < 1e-9, "[Test] ",
            context, ": fraction is ", last.fraction, ", should be ",
            expected_fraction );
    }

    void test_held_steps_after_child_ends()
    {
        const RefreshInterval every_event{ absl::ZeroDuration() };
        RecordingClient::take();
        {
            geode::ProgressLogger root{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "parent", 3 };
            root.set_refresh_interval( absl::Hours( 1 ) );
            RecordingClient::take_updates( root.id() );
            geode::ProgressLogger long_child{ root, geode::Logger::LEVEL::info,
                "long", 1 };
            for( const auto quick_index : geode::Range{ 2 } )
            {
                geode_unused( quick_index );
                {
                    geode::ProgressLogger quick{ root,
                        geode::Logger::LEVEL::info, "quick", 1 };
                    quick.increment();
                }
                root.increment();
            }
            RecordingClient::take();
            {
                geode::ProgressLogger grandchild{ long_child,
                    geode::Logger::LEVEL::info, "grandchild", 1 };
                check_last_snapshot( root.id(), 2, 2. / 3.,
                    "Children ended, parent steps held" );
                grandchild.increment();
            }
            long_child.increment();
            RecordingClient::take();
            {
                geode::ProgressLogger grandchild{ long_child,
                    geode::Logger::LEVEL::info, "grandchild", 1 };
                check_last_snapshot(
                    root.id(), 2, 1., "Long child step held as well" );
                grandchild.increment();
            }
            geode::OpenGeodeBasicException::test(
                RecordingClient::take_updates( root.id() ) <= 1,
                "[Test] Held steps should not send logger updates" );
            root.increment();
        }
        RecordingClient::take();
    }

    void test_held_steps_after_parallel_children_end()
    {
        const RefreshInterval every_event{ absl::ZeroDuration() };
        RecordingClient::take();
        constexpr geode::index_t nb_steps{ 8 };
        {
            geode::ProgressLogger root{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "parallel", nb_steps };
            root.set_refresh_interval( absl::Hours( 1 ) );
            RecordingClient::take_updates( root.id() );
            geode::ProgressLogger long_child{ root, geode::Logger::LEVEL::info,
                "long", 1 };
            std::vector< async::task< void > > tasks;
            tasks.reserve( nb_steps - 1 );
            for( const auto task_index : geode::Range{ nb_steps - 1 } )
            {
                geode_unused( task_index );
                tasks.push_back( async::spawn( [&root] {
                    {
                        geode::ProgressLogger child{ root,
                            geode::Logger::LEVEL::debug, "task", 1 };
                        child.increment();
                    }
                    root.increment();
                } ) );
            }
            for( auto& task : async::when_all( tasks ).get() )
            {
                task.get();
            }
            RecordingClient::take();
            {
                geode::ProgressLogger grandchild{ long_child,
                    geode::Logger::LEVEL::info, "grandchild", 1 };
                check_last_snapshot( root.id(), nb_steps - 1,
                    static_cast< double >( nb_steps - 1 ) / nb_steps,
                    "Parallel children ended, parent steps held" );
                grandchild.increment();
            }
            geode::OpenGeodeBasicException::test(
                RecordingClient::take_updates( root.id() ) <= 1,
                "[Test] Held steps should not send logger updates" );
            long_child.increment();
            root.increment();
        }
        RecordingClient::take();
    }

    geode::PROGRESS_STATUS final_status( const geode::uuid& operation )
    {
        const auto operations = RecordingClient::take();
        geode::OpenGeodeBasicException::test(
            !operations.empty() && operations.back().id == operation,
            "[Test] Operation should be sent" );
        return operations.back().status;
    }

    struct EndedLoggers
    {
        std::mutex mutex;
        std::vector< geode::uuid > completed;
        std::vector< geode::uuid > failed;
    };

    EndedLoggers& ended_loggers()
    {
        static EndedLoggers instance;
        return instance;
    }

    bool contains(
        const std::vector< geode::uuid >& ids, const geode::uuid& id )
    {
        return std::find( ids.begin(), ids.end(), id ) != ids.end();
    }

    class EndedClient : public geode::ProgressLoggerClient
    {
    private:
        void start( const geode::uuid& /*progress_logger_id*/,
            geode::Logger::LEVEL /*level*/,
            const std::string& /*message*/,
            geode::index_t /*nb_steps*/ ) override
        {
        }

        void update( const geode::uuid& /*progress_logger_id*/,
            geode::Logger::LEVEL /*level*/,
            geode::index_t /*current_step*/,
            geode::index_t /*nb_steps*/ ) override
        {
        }

        void completed( const geode::uuid& progress_logger_id,
            geode::Logger::LEVEL /*level*/ ) override
        {
            auto& ended = ended_loggers();
            const std::lock_guard< std::mutex > locking{ ended.mutex };
            ended.completed.push_back( progress_logger_id );
        }

        void failed( const geode::uuid& progress_logger_id,
            geode::Logger::LEVEL /*level*/ ) override
        {
            auto& ended = ended_loggers();
            const std::lock_guard< std::mutex > locking{ ended.mutex };
            ended.failed.push_back( progress_logger_id );
        }

        void operation_update(
            const geode::ProgressOperation& /*operation*/ ) override
        {
        }
    };

    void test_no_step_count()
    {
        RecordingClient::take();
        geode::uuid normal_id;
        geode::uuid root_id;
        {
            geode::ProgressLogger root{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "op", 1 };
            root_id = root.id();
            {
                geode::ProgressLogger loop{ geode::Logger::LEVEL::info,
                    "unknown count", 0 };
                normal_id = loop.id();
                loop.increment();
                loop.increment();
                loop.increment();
            }
            root.increment();
        }
        geode::uuid thrown_id;
        try
        {
            geode::ProgressLogger loop{ geode::Logger::LEVEL::info,
                "unknown count", 0 };
            thrown_id = loop.id();
            loop.increment();
            throw std::runtime_error{ "error" };
        }
        catch( const std::runtime_error& )
        {
        }
        const auto operations = RecordingClient::take();
        auto& ended = ended_loggers();
        const std::lock_guard< std::mutex > locking{ ended.mutex };
        geode::OpenGeodeBasicException::test(
            contains( ended.completed, normal_id )
                && !contains( ended.failed, normal_id ),
            "[Test] Logger without step count should complete on normal "
            "exit" );
        geode::OpenGeodeBasicException::test(
            contains( ended.failed, thrown_id )
                && !contains( ended.completed, thrown_id ),
            "[Test] Logger without step count ended by exception should "
            "fail" );
        geode::OpenGeodeBasicException::test(
            !operations.empty() && operations.front().id == root_id
                && operations.back().id == root_id
                && operations.back().status == geode::PROGRESS_STATUS::completed
                && operations.back().fraction == 1.,
            "[Test] Operation with a no-step-count logger should complete" );
    }

    void test_failed_and_cancelled()
    {
        RecordingClient::take();
        bool thrown{ false };
        geode::uuid failed_id;
        try
        {
            geode::ProgressLogger root{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "failing", 2 };
            failed_id = root.id();
            throw std::runtime_error{ "error" };
        }
        catch( const std::runtime_error& )
        {
            thrown = true;
        }
        geode::OpenGeodeBasicException::test(
            thrown
                && final_status( failed_id ) == geode::PROGRESS_STATUS::failed,
            "[Test] Root ended by exception should be failed" );

        thrown = false;
        geode::uuid cancelled_id;
        try
        {
            const geode::CancellationScope scope;
            geode::ProgressLogger root{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "cancelled", 2 };
            cancelled_id = root.id();
            geode::Cancellation::request();
            throw std::runtime_error{ "error" };
        }
        catch( const std::runtime_error& )
        {
            thrown = true;
        }
        geode::OpenGeodeBasicException::test(
            thrown
                && final_status( cancelled_id )
                       == geode::PROGRESS_STATUS::cancelled,
            "[Test] Root ended by exception after a cancellation request "
            "should be cancelled" );
    }

    void test_no_root_no_operation()
    {
        RecordingClient::take();
        {
            geode::ProgressLogger logger{ geode::Logger::LEVEL::info, "plain",
                1 };
            geode::ProgressLogger nested{ geode::Logger::LEVEL::info, "nested",
                1 };
            nested.increment();
            logger.increment();
        }
        geode::OpenGeodeBasicException::test( RecordingClient::take().empty(),
            "[Test] Loggers without root should send no operation" );
    }
    void test_throwing_client()
    {
        const RefreshInterval every_event{ absl::ZeroDuration() };
        geode::ProgressLoggerManager::register_client(
            std::make_unique< ThrowingClient >() );
        client_throws = true;
        RecordingClient::take();
        geode::uuid first_id;
        {
            geode::ProgressLogger root{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "first", 1 };
            first_id = root.id();
            root.increment();
        }
        const auto operations = RecordingClient::take();
        geode::OpenGeodeBasicException::test(
            !operations.empty() && operations.back().id == first_id
                && operations.back().status
                       == geode::PROGRESS_STATUS::completed,
            "[Test] A throwing client should not prevent the final "
            "snapshot" );
        geode::OpenGeodeBasicException::test(
            !geode::ProgressLoggerManager::is_active( first_id ),
            "[Test] A throwing client should not keep the root active" );

        geode::uuid second_id;
        geode::uuid parentless_id;
        {
            geode::ProgressLogger root{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "second", 1 };
            second_id = root.id();
            std::thread other{ [&parentless_id] {
                geode::ProgressLogger parentless{ geode::Logger::LEVEL::info,
                    "parentless", 1 };
                parentless_id = parentless.id();
                parentless.increment();
            } };
            other.join();
            root.increment();
        }
        client_throws = false;
        const auto second_operations = RecordingClient::take();
        const auto* parentless =
            find_node_in_any( second_operations, parentless_id );
        geode::OpenGeodeBasicException::test(
            parentless != nullptr
                && parentless->kind == geode::PROGRESS_KIND::orphan,
            "[Test] A parentless logger should join the only active "
            "operation, not a stale one" );
    }
    void test_churn_is_throttled_and_cleaned()
    {
        const auto interval = absl::Milliseconds( 200 );
        const RefreshInterval throttled{ interval };
        geode::ProgressLoggerManager::set_console_output( false );
        RecordingClient::take();
        geode::index_t nb_children{ 0 };
        const auto begin = absl::Now();
        {
            geode::ProgressLogger root{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "churn", 1 };
            const auto deadline = begin + absl::Seconds( 1 );
            while( nb_children < 10000 || absl::Now() < deadline )
            {
                geode::ProgressLogger child{ geode::Logger::LEVEL::debug,
                    "short", 1 };
                child.increment();
                nb_children++;
            }
            absl::SleepFor( interval );
            // The snapshot before last comes from this update: it is sent
            // only because the root's own 1 s update throttle has elapsed
            // (the loop above runs at least 1 s).
            root.increment();
        }
        const auto elapsed = absl::Now() - begin;
        geode::ProgressLoggerManager::set_console_output( true );
        const auto operations = RecordingClient::take();
        const auto max_snapshots =
            static_cast< std::size_t >( elapsed / interval ) + 2;
        geode::OpenGeodeBasicException::test(
            operations.size() >= 3 && operations.size() <= max_snapshots,
            "[Test] ", operations.size(), " snapshots for ", nb_children,
            " children in ", absl::FormatDuration( elapsed ),
            ", should be between 3 and ", max_snapshots );
        const auto& before_last = operations[operations.size() - 2];
        geode::OpenGeodeBasicException::test(
            before_last.status == geode::PROGRESS_STATUS::running
                && before_last.loggers.size() == 1
                && before_last.loggers[0].kind == geode::PROGRESS_KIND::root,
            "[Test] Ended children should leave the root alone" );
        const auto& last = operations.back();
        geode::OpenGeodeBasicException::test(
            last.status == geode::PROGRESS_STATUS::completed
                && last.loggers.empty(),
            "[Test] Final snapshot should be completed" );
    }

    void test_concurrent_increments()
    {
        RecordingClient::take();
        geode::uuid root_id;
        {
            constexpr geode::index_t nb_tasks{ 8 };
            geode::ProgressLogger root{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "concurrent", nb_tasks };
            root_id = root.id();
            std::vector< async::task< void > > tasks;
            tasks.reserve( nb_tasks );
            for( const auto task_index : geode::Range{ nb_tasks } )
            {
                geode_unused( task_index );
                tasks.push_back( async::spawn( [&root] {
                    constexpr geode::index_t nb_increments{ 10000 };
                    geode::ProgressLogger child{ root,
                        geode::Logger::LEVEL::debug, "task", nb_increments };
                    for( const auto increment : geode::Range{ nb_increments } )
                    {
                        geode_unused( increment );
                        child.increment();
                    }
                } ) );
            }
            for( auto& task : async::when_all( tasks ).get() )
            {
                task.get();
                root.increment();
            }
        }
        const auto operations = RecordingClient::take();
        geode::OpenGeodeBasicException::test(
            !operations.empty() && operations.back().id == root_id
                && operations.back().status == geode::PROGRESS_STATUS::completed
                && operations.back().fraction == 1.,
            "[Test] Concurrent increments should end completed and done" );
    }
} // namespace

void test()
{
    geode::ProgressLoggerManager::register_client(
        std::make_unique< RecordingClient >() );
    geode::ProgressLoggerManager::register_client(
        std::make_unique< EndedClient >() );
    test_increments();
    test_implicit_parent();
    test_explicit_parent_in_task();
    test_root_nests_under_active_logger();
    test_destroyed_on_other_thread();
    test_held_steps_sent_when_child_starts();
    test_held_steps_sent_when_task_child_starts();
    test_child_start_sends_no_logger_update();
    test_parent_incremented_between_children();
    test_held_steps_after_child_ends();
    test_held_steps_after_parallel_children_end();
    test_failed_and_cancelled();
    test_no_step_count();
    test_no_root_no_operation();
    test_throwing_client();
    test_churn_is_throttled_and_cleaned();
    test_concurrent_increments();
}

OPENGEODE_TEST( "progress-logger" )
