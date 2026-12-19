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

#include <string>

#include <absl/time/time.h>

#include <geode/basic/common.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/pimpl.hpp>

namespace geode
{
    struct uuid;
} // namespace geode

namespace geode
{
    /*!
     * Report the progress of a task to the registered ProgressLoggerClients.
     * Every logger has a parent: the one given to the constructor, or else
     * the innermost logger still active on the current thread (if any).
     * A logger marked root (ProgressLogger::root) without parent starts an
     * operation: its descendants are aggregated into one
     * ProgressLoggerClient::operation_update stream. Marked root under an
     * active logger, it is an ordinary child of that logger.
     * Limitations of the implicit parent:
     * - when async++ runs a task inline on a waiting thread, a logger
     * created in that task gets the waiting thread's logger as parent;
     * - in an OpenMP loop, loggers of the non-master threads have no
     * implicit parent.
     * Pass the parent explicitly when it matters.
     */
    class opengeode_basic_api ProgressLogger
    {
    public:
        struct RootTag
        {
        };
        static constexpr RootTag root{};

        ProgressLogger(
            Logger::LEVEL level, const std::string& message, index_t nb_steps );

        /*!
         * Logger starting an operation, unless created under an active logger
         * of the current thread.
         */
        ProgressLogger( RootTag /*root*/,
            Logger::LEVEL level,
            const std::string& message,
            index_t nb_steps );

        /*!
         * Logger with an explicit parent, for instance a logger created in a
         * task spawned by the parent's thread.
         */
        ProgressLogger( const ProgressLogger& parent,
            Logger::LEVEL level,
            const std::string& message,
            index_t nb_steps );

        ~ProgressLogger();

        [[nodiscard]] const uuid& id() const;

        /*!
         * Each increment is a cancellation point: it throws
         * OperationCancelled if a cancellation has been requested.
         * @see Cancellation
         */
        index_t increment();

        /*!
         * @see increment()
         */
        index_t increment( index_t nb_increments );

        index_t increment_nb_steps();

        index_t increment_nb_steps( index_t nb_steps );

        void set_refresh_interval( absl::Duration refresh_interval );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
} // namespace geode
