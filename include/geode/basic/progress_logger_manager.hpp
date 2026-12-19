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

#pragma once

#include <memory>
#include <optional>

#include <absl/time/time.h>

#include <geode/basic/common.hpp>
#include <geode/basic/pimpl.hpp>

namespace geode
{
    class ProgressLoggerClient;
    struct uuid;
} // namespace geode

namespace geode::internal
{
    class ProgressSteps;
} // namespace geode::internal

namespace geode
{
    class opengeode_basic_api ProgressLoggerManager
    {
    public:
        ~ProgressLoggerManager();

        static void register_client(
            std::unique_ptr< ProgressLoggerClient >&& client );

        /*!
         * Enable or disable the output of every registered
         * ConsoleProgressLoggerClient (enabled by default). The other clients
         * are not affected.
         */
        static void set_console_output( bool enabled );

        [[nodiscard]] static bool is_console_output_enabled();

        /*!
         * Minimum time between two operation updates sent while an operation
         * runs (default 1 s). The updates at root start and at root end are
         * always sent. Independent of ProgressLogger::set_refresh_interval,
         * which throttles the updates of each logger.
         */
        static void set_operation_refresh_interval( absl::Duration interval );

        static void start( const uuid& progress_logger_id,
            Logger::LEVEL level,
            const std::string& message,
            index_t nb_steps );

        /*!
         * Start a logger with its parent (if any; ignored if not active).
         * A logger marked root without active parent starts an operation; a
         * logger without parent nor marker joins the only active operation
         * as an orphan, if exactly one is active.
         * @see ProgressLogger
         */
        static void start( const uuid& progress_logger_id,
            const std::optional< uuid >& parent,
            bool root,
            Logger::LEVEL level,
            const std::string& message,
            index_t nb_steps );

        /*!
         * Start a logger with an explicit parent, first raising the parent's
         * steps in the operation tree to the given ones: steps the parent
         * holds back because of its refresh interval then count in the
         * operation snapshots. The clients get no update event of the
         * parent.
         * @see start
         */
        static void start( const uuid& progress_logger_id,
            const uuid& parent,
            index_t parent_current,
            index_t parent_nb_steps,
            bool root,
            Logger::LEVEL level,
            const std::string& message,
            index_t nb_steps );

        /*!
         * Start a logger with its parent (see the overload with nb_steps) and
         * its live step counters: the operation snapshots read them, so that
         * the steps the logger holds back because of its refresh interval
         * count in the operation without sending a client update.
         */
        static void start( const uuid& progress_logger_id,
            const std::optional< uuid >& parent,
            bool root,
            Logger::LEVEL level,
            const std::string& message,
            std::shared_ptr< const internal::ProgressSteps > steps );

        /*!
         * Return true if the logger has started and not ended yet.
         */
        [[nodiscard]] static bool is_active( const uuid& progress_logger_id );

        static void update( const uuid& progress_logger_id,
            Logger::LEVEL level,
            index_t current_step,
            index_t nb_steps );

        static void completed(
            const uuid& progress_logger_id, Logger::LEVEL level );

        static void failed(
            const uuid& progress_logger_id, Logger::LEVEL level );

    private:
        ProgressLoggerManager();

        [[nodiscard]] static ProgressLoggerManager& instance();

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
} // namespace geode
