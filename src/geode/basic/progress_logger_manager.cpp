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

#include <geode/basic/progress_logger_manager.hpp>

#include <mutex>
#include <utility>

#include <absl/time/clock.h>

#include <geode/basic/cancellation.hpp>
#include <geode/basic/console_progress_logger_client.hpp>
#include <geode/basic/internal/progress_steps.hpp>
#include <geode/basic/internal/progress_tree.hpp>
#include <geode/basic/pimpl_impl.hpp>
#include <geode/basic/progress_logger_client.hpp>
#include <geode/basic/progress_operation.hpp>
#include <geode/basic/uuid.hpp>

namespace geode
{
    class ProgressLoggerManager::Impl
    {
        struct RegisteredClient
        {
            std::unique_ptr< ProgressLoggerClient > client;
            bool is_console;
        };

    public:
        void register_client( std::unique_ptr< ProgressLoggerClient >&& client )
        {
            const auto is_console =
                dynamic_cast< const ConsoleProgressLoggerClient* >(
                    client.get() )
                != nullptr;
            const std::lock_guard< std::mutex > locking{ lock_ };
            loggers_.emplace_back(
                RegisteredClient{ std::move( client ), is_console } );
        }

        void set_console_output( bool enabled )
        {
            const std::lock_guard< std::mutex > locking{ lock_ };
            console_output_ = enabled;
        }

        bool is_console_output_enabled()
        {
            const std::lock_guard< std::mutex > locking{ lock_ };
            return console_output_;
        }

        void set_operation_refresh_interval( absl::Duration interval )
        {
            const std::lock_guard< std::mutex > locking{ lock_ };
            tree_.set_refresh_interval( interval );
        }

        /*!
         * The parent steps, if any, are applied to the tree only, under the
         * same lock as the start.
         */
        void start( const uuid& progress_logger_id,
            const std::optional< uuid >& parent,
            const std::optional< std::pair< index_t, index_t > >& parent_steps,
            bool root,
            Logger::LEVEL level,
            const std::string& message,
            index_t nb_steps )
        {
            const std::lock_guard< std::mutex > locking{ lock_ };
            const auto now = absl::Now();
            if( parent && parent_steps )
            {
                tree_.update( parent.value(), parent_steps->first,
                    parent_steps->second, now );
            }
            const auto operation = tree_.start( progress_logger_id, parent,
                root, level, message, nb_steps, now );
            dispatch( [&]( ProgressLoggerClient& logger ) {
                logger.start( progress_logger_id, level, message, nb_steps );
            } );
            send_operation( operation, now );
        }

        void start_with_steps( const uuid& progress_logger_id,
            const std::optional< uuid >& parent,
            bool root,
            Logger::LEVEL level,
            const std::string& message,
            std::shared_ptr< const internal::ProgressSteps > steps )
        {
            const std::lock_guard< std::mutex > locking{ lock_ };
            const auto now = absl::Now();
            const auto nb_steps = steps->nb_steps();
            const auto operation = tree_.start( progress_logger_id, parent,
                root, level, message, std::move( steps ), now );
            dispatch( [&]( ProgressLoggerClient& logger ) {
                logger.start( progress_logger_id, level, message, nb_steps );
            } );
            send_operation( operation, now );
        }

        void update( const uuid& progress_logger_id,
            Logger::LEVEL level,
            index_t current_step,
            index_t nb_steps )
        {
            const std::lock_guard< std::mutex > locking{ lock_ };
            const auto now = absl::Now();
            const auto operation =
                tree_.update( progress_logger_id, current_step, nb_steps, now );
            dispatch( [&]( ProgressLoggerClient& logger ) {
                logger.update(
                    progress_logger_id, level, current_step, nb_steps );
            } );
            send_operation( operation, now );
        }

        void completed( const uuid& progress_logger_id, Logger::LEVEL level )
        {
            const std::lock_guard< std::mutex > locking{ lock_ };
            const auto now = absl::Now();
            const auto operation = tree_.end(
                progress_logger_id, PROGRESS_STATUS::completed, now );
            dispatch( [&]( ProgressLoggerClient& logger ) {
                logger.completed( progress_logger_id, level );
            } );
            send_operation( operation, now );
        }

        void failed( const uuid& progress_logger_id, Logger::LEVEL level )
        {
            const std::lock_guard< std::mutex > locking{ lock_ };
            const auto now = absl::Now();
            const auto status = Cancellation::is_requested()
                                    ? PROGRESS_STATUS::cancelled
                                    : PROGRESS_STATUS::failed;
            const auto operation = tree_.end( progress_logger_id, status, now );
            dispatch( [&]( ProgressLoggerClient& logger ) {
                logger.failed( progress_logger_id, level );
            } );
            send_operation( operation, now );
        }

        bool is_active( const uuid& progress_logger_id )
        {
            const std::lock_guard< std::mutex > locking{ lock_ };
            return tree_.is_active( progress_logger_id );
        }

    private:
        /*!
         * Call the function on every enabled client. The lock must be held.
         * A throwing client is logged and affects neither the other clients
         * nor the tree.
         */
        template < typename Function >
        void dispatch( const Function& function )
        {
            for( auto& logger : loggers_ )
            {
                if( console_output_ || !logger.is_console )
                {
                    try
                    {
                        function( *logger.client );
                    }
                    catch( ... )
                    {
                        geode_lippincott();
                    }
                }
            }
        }

        /*!
         * Send the snapshot of the operation, if any and if due (see
         * ProgressTree::should_send). The lock must be held.
         */
        void send_operation(
            const std::optional< uuid >& operation, absl::Time now )
        {
            if( !operation || !tree_.should_send( operation.value(), now ) )
            {
                return;
            }
            const auto snapshot = tree_.snapshot( operation.value(), now );
            dispatch( [&snapshot]( ProgressLoggerClient& logger ) {
                logger.operation_update( snapshot );
            } );
        }

    private:
        std::vector< RegisteredClient > loggers_;
        internal::ProgressTree tree_;
        std::mutex lock_;
        bool console_output_{ true };
    };

    ProgressLoggerManager::ProgressLoggerManager() = default;

    ProgressLoggerManager::~ProgressLoggerManager() = default;

    void ProgressLoggerManager::register_client(
        std::unique_ptr< ProgressLoggerClient >&& client )
    {
        instance().impl_->register_client( std::move( client ) );
    }

    void ProgressLoggerManager::set_console_output( bool enabled )
    {
        instance().impl_->set_console_output( enabled );
    }

    bool ProgressLoggerManager::is_console_output_enabled()
    {
        return instance().impl_->is_console_output_enabled();
    }

    void ProgressLoggerManager::set_operation_refresh_interval(
        absl::Duration interval )
    {
        instance().impl_->set_operation_refresh_interval( interval );
    }

    void ProgressLoggerManager::start( const uuid& progress_logger_id,
        Logger::LEVEL level,
        const std::string& message,
        index_t nb_steps )
    {
        instance().impl_->start( progress_logger_id, std::nullopt, std::nullopt,
            false, level, message, nb_steps );
    }

    void ProgressLoggerManager::start( const uuid& progress_logger_id,
        const std::optional< uuid >& parent,
        bool root,
        Logger::LEVEL level,
        const std::string& message,
        index_t nb_steps )
    {
        instance().impl_->start( progress_logger_id, parent, std::nullopt, root,
            level, message, nb_steps );
    }

    void ProgressLoggerManager::start( const uuid& progress_logger_id,
        const std::optional< uuid >& parent,
        bool root,
        Logger::LEVEL level,
        const std::string& message,
        std::shared_ptr< const internal::ProgressSteps > steps )
    {
        instance().impl_->start_with_steps( progress_logger_id, parent, root,
            level, message, std::move( steps ) );
    }

    void ProgressLoggerManager::start( const uuid& progress_logger_id,
        const uuid& parent,
        index_t parent_current,
        index_t parent_nb_steps,
        bool root,
        Logger::LEVEL level,
        const std::string& message,
        index_t nb_steps )
    {
        instance().impl_->start( progress_logger_id, parent,
            std::make_pair( parent_current, parent_nb_steps ), root, level,
            message, nb_steps );
    }

    bool ProgressLoggerManager::is_active( const uuid& progress_logger_id )
    {
        return instance().impl_->is_active( progress_logger_id );
    }

    void ProgressLoggerManager::update( const uuid& progress_logger_id,
        Logger::LEVEL level,
        index_t current_step,
        index_t nb_steps )
    {
        instance().impl_->update(
            progress_logger_id, level, current_step, nb_steps );
    }

    void ProgressLoggerManager::completed(
        const uuid& progress_logger_id, Logger::LEVEL level )
    {
        instance().impl_->completed( progress_logger_id, level );
    }

    void ProgressLoggerManager::failed(
        const uuid& progress_logger_id, Logger::LEVEL level )
    {
        instance().impl_->failed( progress_logger_id, level );
    }

    ProgressLoggerManager& ProgressLoggerManager::instance()
    {
        static ProgressLoggerManager manager;
        return manager;
    }
} // namespace geode
