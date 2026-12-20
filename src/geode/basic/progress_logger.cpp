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

#include <geode/basic/progress_logger.hpp>

#include <atomic>
#include <chrono>
#include <exception>
#include <memory>
#include <optional>
#include <vector>

#include <absl/algorithm/container.h>
#include <absl/time/time.h>

#include <geode/basic/cancellation.hpp>
#include <geode/basic/internal/progress_steps.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/pimpl_impl.hpp>
#include <geode/basic/progress_logger_manager.hpp>
#include <geode/basic/uuid.hpp>

namespace geode
{
    namespace internal
    {
        /*!
         * Live step counters of a logger, with its id and level. Shared with
         * the operation tree, which reads the counters when it takes a
         * snapshot, and with the thread stack, to find implicit parents.
         */
        class ProgressLoggerSteps : public ProgressSteps
        {
        public:
            ProgressLoggerSteps(
                geode::Logger::LEVEL level, geode::index_t nb_steps )
                : ProgressSteps( nb_steps ), level_( level )
            {
            }

            [[nodiscard]] const geode::uuid& id() const
            {
                return id_;
            }

            [[nodiscard]] geode::Logger::LEVEL level() const
            {
                return level_;
            }

            [[nodiscard]] bool is_done() const
            {
                const auto total = nb_steps();
                return total == 0 || current() == total;
            }

            void send( geode::index_t current ) const
            {
                geode::ProgressLoggerManager::update(
                    id_, level_, current, nb_steps() );
            }

        private:
            geode::uuid id_;
            geode::Logger::LEVEL level_;
        };
    } // namespace internal
} // namespace geode

namespace
{
    using Steps = geode::internal::ProgressLoggerSteps;

    /*!
     * Logger created on a thread. The steps expire when the logger is
     * destroyed, possibly on another thread.
     */
    struct ThreadLogger
    {
        geode::uuid id;
        std::weak_ptr< Steps > steps;
    };

    /*!
     * Loggers created on this thread, innermost last. It may contain loggers
     * already ended on another thread: they are skipped.
     */
    std::vector< ThreadLogger >& thread_loggers()
    {
        thread_local std::vector< ThreadLogger > loggers;
        return loggers;
    }

    std::shared_ptr< Steps > implicit_parent()
    {
        auto& loggers = thread_loggers();
        while( !loggers.empty() )
        {
            auto steps = loggers.back().steps.lock();
            if( steps
                && geode::ProgressLoggerManager::is_active(
                    loggers.back().id ) )
            {
                return steps;
            }
            loggers.pop_back();
        }
        return nullptr;
    }

    void remove_thread_logger( const geode::uuid& id )
    {
        auto& loggers = thread_loggers();
        const auto logger_it =
            absl::c_find_if( loggers, [&id]( const ThreadLogger& logger ) {
                return logger.id == id;
            } );
        if( logger_it != loggers.end() )
        {
            loggers.erase( logger_it );
        }
    }
} // namespace

namespace geode
{
    class ProgressLogger::Impl
    {
        using Clock = std::chrono::steady_clock;

    public:
        /*!
         * The operation tree reads the live steps of this logger: steps held
         * back by the refresh interval count in the operation snapshots
         * without any client update.
         */
        Impl( const std::shared_ptr< Steps >& parent,
            bool is_root,
            Logger::LEVEL level,
            const std::string& message,
            index_t nb_steps )
            : steps_{ std::make_shared< Steps >( level, nb_steps ) },
              next_refresh_{ now() + refresh_interval_.load() },
              nb_uncaught_exceptions_{ std::uncaught_exceptions() }
        {
            std::optional< uuid > parent_id;
            if( parent )
            {
                parent_id = parent->id();
            }
            // Pushed first: once the logger is in the tree, nothing may throw
            // before its destructor is guaranteed to run.
            thread_loggers().push_back( ThreadLogger{ id(), steps_ } );
            try
            {
                ProgressLoggerManager::start(
                    id(), parent_id, is_root, level, message, steps_ );
            }
            catch( ... )
            {
                remove_thread_logger( id() );
                throw;
            }
        }

        ~Impl()
        {
            try
            {
                remove_thread_logger( id() );
                if( steps_->is_done()
                    && std::uncaught_exceptions() <= nb_uncaught_exceptions_ )
                {
                    ProgressLoggerManager::completed( id(), steps_->level() );
                }
                else
                {
                    ProgressLoggerManager::failed( id(), steps_->level() );
                }
            }
            catch( ... )
            {
                try
                {
                    geode_lippincott();
                }
                catch( ... )
                {
                }
            }
        }

        /*!
         * Steps incremented within the refresh interval are held: sent to the
         * clients by a later increment; the operation snapshots read them
         * live.
         */
        index_t increment( index_t nb_increments )
        {
            Cancellation::check();
            const auto current = steps_->increment( nb_increments );
            const auto current_time = now();
            auto next_refresh = next_refresh_.load( std::memory_order_relaxed );
            if( current_time >= next_refresh
                && next_refresh_.compare_exchange_strong( next_refresh,
                    current_time
                        + refresh_interval_.load( std::memory_order_relaxed ),
                    std::memory_order_relaxed ) )
            {
                steps_->send( current );
            }
            return current;
        }

        index_t increment_nb_steps( index_t nb_steps )
        {
            return steps_->increment_nb_steps( nb_steps );
        }

        void set_refresh_interval( absl::Duration refresh_interval )
        {
            refresh_interval_.store(
                absl::ToInt64Nanoseconds( refresh_interval ),
                std::memory_order_relaxed );
        }

        [[nodiscard]] const uuid& id() const
        {
            return steps_->id();
        }

        [[nodiscard]] const std::shared_ptr< Steps >& steps() const
        {
            return steps_;
        }

    private:
        static std::int64_t now()
        {
            return std::chrono::duration_cast< std::chrono::nanoseconds >(
                Clock::now().time_since_epoch() )
                .count();
        }

    private:
        std::shared_ptr< Steps > steps_;
        std::atomic< std::int64_t > refresh_interval_{ absl::ToInt64Nanoseconds(
            absl::Seconds( 1 ) ) };
        std::atomic< std::int64_t > next_refresh_;
        int nb_uncaught_exceptions_;
    };

    ProgressLogger::ProgressLogger(
        Logger::LEVEL level, const std::string& message, index_t nb_steps )
        : impl_( implicit_parent(), false, level, message, nb_steps )
    {
    }

    ProgressLogger::ProgressLogger( RootTag /*root*/,
        Logger::LEVEL level,
        const std::string& message,
        index_t nb_steps )
        : impl_( implicit_parent(), true, level, message, nb_steps )
    {
    }

    ProgressLogger::ProgressLogger( const ProgressLogger& parent,
        Logger::LEVEL level,
        const std::string& message,
        index_t nb_steps )
        : impl_( parent.impl_->steps(), false, level, message, nb_steps )
    {
    }

    ProgressLogger::~ProgressLogger() = default;

    const uuid& ProgressLogger::id() const
    {
        return impl_->id();
    }

    index_t ProgressLogger::increment()
    {
        return impl_->increment( 1 );
    }

    index_t ProgressLogger::increment( index_t nb_increments )
    {
        return impl_->increment( nb_increments );
    }

    index_t ProgressLogger::increment_nb_steps()
    {
        return impl_->increment_nb_steps( 1 );
    }

    index_t ProgressLogger::increment_nb_steps( index_t nb_steps )
    {
        return impl_->increment_nb_steps( nb_steps );
    }

    void ProgressLogger::set_refresh_interval( absl::Duration refresh_interval )
    {
        impl_->set_refresh_interval( std::move( refresh_interval ) );
    }
} // namespace geode
