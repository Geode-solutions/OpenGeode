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

#include <geode/tests/common.hpp>

#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <absl/algorithm/container.h>
#include <absl/strings/str_cat.h>
#include <absl/time/time.h>

#include <geode/basic/assert.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/progress_logger.hpp>
#include <geode/basic/progress_logger_client.hpp>
#include <geode/basic/progress_logger_manager.hpp>
#include <geode/basic/progress_operation.hpp>
#include <geode/basic/range.hpp>

#include <geode/mesh/core/solid_mesh.hpp>
#include <geode/mesh/core/triangulated_surface.hpp>
#include <geode/mesh/io/triangulated_surface_input.hpp>
#include <geode/mesh/io/triangulated_surface_output.hpp>

#include <geode/model/helpers/convert_to_mesh.hpp>
#include <geode/model/representation/core/brep.hpp>
#include <geode/model/representation/io/brep_input.hpp>
#include <geode/model/representation/io/brep_output.hpp>

namespace
{
    class RecordingClient : public geode::ProgressLoggerClient
    {
    public:
        static std::vector< geode::ProgressOperation > take()
        {
            const std::lock_guard< std::mutex > locking{ mutex() };
            auto result = std::move( operations() );
            operations().clear();
            return result;
        }

        static std::vector< geode::uuid > take_failed()
        {
            const std::lock_guard< std::mutex > locking{ mutex() };
            auto result = std::move( failed_loggers() );
            failed_loggers().clear();
            return result;
        }

    private:
        static std::vector< geode::uuid >& failed_loggers()
        {
            static std::vector< geode::uuid > loggers;
            return loggers;
        }

        static std::mutex& mutex()
        {
            static std::mutex mutex;
            return mutex;
        }

        static std::vector< geode::ProgressOperation >& operations()
        {
            static std::vector< geode::ProgressOperation > operations;
            return operations;
        }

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

        void completed( const geode::uuid& /*progress_logger_id*/,
            geode::Logger::LEVEL /*level*/ ) override
        {
        }

        void failed( const geode::uuid& progress_logger_id,
            geode::Logger::LEVEL /*level*/ ) override
        {
            const std::lock_guard< std::mutex > locking{ mutex() };
            failed_loggers().push_back( progress_logger_id );
        }

        void operation_update(
            const geode::ProgressOperation& operation ) override
        {
            const std::lock_guard< std::mutex > locking{ mutex() };
            operations().push_back( operation );
        }
    };

    // Sends every operation update while alive, and forgets the updates
    // recorded before it
    class EveryOperationEvent
    {
    public:
        EveryOperationEvent()
        {
            geode::ProgressLoggerManager::set_operation_refresh_interval(
                absl::ZeroDuration() );
            RecordingClient::take();
            RecordingClient::take_failed();
        }

        ~EveryOperationEvent()
        {
            geode::ProgressLoggerManager::set_operation_refresh_interval(
                absl::Seconds( 1 ) );
        }

        EveryOperationEvent( const EveryOperationEvent& ) = delete;
        EveryOperationEvent& operator=( const EveryOperationEvent& ) = delete;
        EveryOperationEvent( EveryOperationEvent&& ) = delete;
        EveryOperationEvent& operator=( EveryOperationEvent&& ) = delete;
    };

    const geode::ProgressNode* find_logger(
        const geode::ProgressOperation& operation, std::string_view message )
    {
        const auto node = absl::c_find_if(
            operation.loggers, [&message]( const geode::ProgressNode& node ) {
                return node.message == message;
            } );
        return node == operation.loggers.end() ? nullptr : &*node;
    }

    bool has_child( const geode::ProgressOperation& operation,
        const geode::ProgressNode& parent )
    {
        return absl::c_any_of(
            operation.loggers, [&parent]( const geode::ProgressNode& node ) {
                return node.parent == parent.id;
            } );
    }

    constexpr auto TEST_OPERATION = "Test operation";

    /*
     * Runs the operation (load, save, conversion) under a root opened by the
     * test, as a host would, then checks that the recorded updates belong to
     * this single operation, with a running snapshot listing the entry logger
     * (with at least one child when nested messages are given) as a child of
     * the test root, each nested logger and no other logger (no orphan, no
     * logger per component mesh), no failed logger, and a completed update
     * with fraction 1.
     */
    void check_progress( const std::function< void() >& run_operation,
        std::string_view entry_message,
        const std::vector< std::string_view >& nested_messages )
    {
        const EveryOperationEvent every_event;
        {
            geode::ProgressLogger operation{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, TEST_OPERATION, 1 };
            run_operation();
            operation.increment();
        }
        const auto operations = RecordingClient::take();
        geode::OpenGeodeModelException::test(
            RecordingClient::take_failed().empty(), "[Test] ", entry_message,
            " should not end any logger as failed" );
        std::optional< geode::uuid > operation_id;
        bool has_entry{ false };
        bool entry_has_child{ false };
        bool entry_under_root{ false };
        std::vector< std::string > unexpected_loggers;
        std::vector< bool > has_nested( nested_messages.size(), false );
        for( const auto& operation : operations )
        {
            if( operation.status != geode::PROGRESS_STATUS::running
                || operation.loggers.empty()
                || operation.loggers.front().message != TEST_OPERATION )
            {
                continue;
            }
            operation_id = operation.id;
            if( const auto* entry = find_logger( operation, entry_message ) )
            {
                has_entry = true;
                entry_has_child =
                    entry_has_child || has_child( operation, *entry );
                entry_under_root =
                    entry_under_root
                    || entry->parent == operation.loggers.front().id;
            }
            for( const auto& node : operation.loggers )
            {
                if( node.message != TEST_OPERATION
                    && node.message != entry_message
                    && absl::c_find( nested_messages, node.message )
                           == nested_messages.end() )
                {
                    unexpected_loggers.push_back( node.message );
                }
            }
            for( const auto n : geode::Indices{ nested_messages } )
            {
                has_nested[n] =
                    has_nested[n]
                    || find_logger( operation, nested_messages[n] ) != nullptr;
            }
        }
        geode::OpenGeodeModelException::test(
            operation_id.has_value(), "[Test] No running test operation" );
        geode::OpenGeodeModelException::test( has_entry,
            "[Test] Progress operation should list ", entry_message );
        geode::OpenGeodeModelException::test( entry_under_root, "[Test] ",
            entry_message, " should be a child of the test root" );
        geode::OpenGeodeModelException::test( unexpected_loggers.empty(),
            "[Test] ", entry_message, " should not report other loggers, got ",
            unexpected_loggers.empty() ? "" : unexpected_loggers.front() );
        geode::OpenGeodeModelException::test(
            nested_messages.empty() || entry_has_child, "[Test] ",
            entry_message, " should have a child logger" );
        for( const auto n : geode::Indices{ nested_messages } )
        {
            geode::OpenGeodeModelException::test( has_nested[n],
                "[Test] Progress operation should list ", nested_messages[n] );
        }
        geode::OpenGeodeModelException::test(
            absl::c_all_of( operations,
                [&operation_id]( const geode::ProgressOperation& operation ) {
                    return operation.id == operation_id.value();
                } ),
            "[Test] ", entry_message,
            " should report in the test operation only" );
        const auto completed = absl::c_any_of(
            operations, [&operation_id]( const auto& operation ) {
                return operation.id == operation_id.value()
                       && operation.status == geode::PROGRESS_STATUS::completed
                       && operation.fraction == 1.;
            } );
        geode::OpenGeodeModelException::test( completed,
            "[Test] Progress operation of ", entry_message,
            " should complete with fraction 1" );
    }
} // namespace

void test_brep_io_progress()
{
    const auto filename = absl::StrCat( geode::DATA_PATH, "layers.og_brep" );
    std::optional< geode::BRep > brep;
    check_progress(
        [&filename, &brep] {
            brep.emplace(
                geode::load_one( geode::load_brep( filename ), filename ) );
        },
        "Loading BRep", { "Loading model components" } );
    const auto output = absl::StrCat( "progress.", brep->native_extension() );
    check_progress(
        [&brep, &output] {
            geode::save_brep( brep.value(), output );
        },
        "Saving BRep", { "Saving model components" } );
    std::filesystem::remove( output );
}

void test_mesh_io_progress()
{
    const auto filename = absl::StrCat( geode::DATA_PATH, "triangle.og_tsf3d" );
    std::unique_ptr< geode::TriangulatedSurface3D > surface;
    check_progress(
        [&filename, &surface] {
            surface = geode::load_one(
                geode::load_triangulated_surface< 3 >( filename ), filename );
        },
        "Loading TriangulatedSurface3D", {} );
    const auto output =
        absl::StrCat( "progress.", surface->native_extension() );
    check_progress(
        [&surface, &output] {
            geode::save_triangulated_surface( *surface, output );
        },
        "Saving TriangulatedSurface3D", {} );
    std::filesystem::remove( output );
}

void test_brep_conversion_progress()
{
    const auto filename =
        absl::StrCat( geode::DATA_PATH, "test_mesh3.og_brep" );
    const auto brep = geode::load_one( geode::load_brep( filename ), filename );
    std::unique_ptr< geode::SolidMesh3D > solid;
    check_progress(
        [&brep, &solid] {
            solid = std::get< 0 >( geode::convert_brep_into_solid( brep ) );
        },
        "Converting BRep into solid", { "Converting Block polyhedra" } );
    geode::OpenGeodeModelException::test( solid && solid->nb_polyhedra() > 0,
        "[Test] BRep conversion into solid should create polyhedra" );
}

void test()
{
    geode::OpenGeodeModelLibrary::initialize();
    geode::ProgressLoggerManager::register_client(
        std::make_unique< RecordingClient >() );
    test_brep_io_progress();
    test_mesh_io_progress();
    test_brep_conversion_progress();
}

OPENGEODE_TEST( "model-io-progress" )
