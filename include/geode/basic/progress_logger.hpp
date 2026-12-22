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
     * Report the progress of a long task to the registered
     * ProgressLoggerClients.
     *
     * Parent. Every logger may have a parent:
     * - explicit: the logger given to the constructor;
     * - implicit: otherwise, the innermost logger still active on the
     * current thread, if any. Each thread keeps the loggers it created; a
     * logger destroyed on another thread (class member, task logger) is
     * skipped once it has ended.
     * A parent that has already ended is ignored.
     * When a logger ends before its children, they are re-linked to its
     * nearest active ancestor; when an operation root ends first, they
     * belong to no operation anymore.
     *
     * Operation. A logger marked root (ProgressLogger::root) starts an
     * operation unless it is already inside one: when its implicit parent
     * belongs to an operation, it is an ordinary child of that parent; when
     * it has no implicit parent, or one outside any operation, it starts a
     * new operation (and is not linked to that parent). Roots mark an
     * application's
     * operation: libraries use plain loggers at their entry points, which nest
     * under the application's root or are orphans, because a library may be
     * called from inside a task of an operation, where a library root would
     * have no implicit parent and start a second concurrent operation.
     * A logger without the marker never starts an operation.
     * The loggers of an operation are its root, the root's descendants and
     * its orphans.
     * A logger without parent and without marker, started while exactly one
     * operation is active, joins it as an orphan: it is listed in the
     * operation snapshots but does not count in its fraction. With zero or
     * several active operations, it belongs to none.
     * Each operation is reported through
     * ProgressLoggerClient::operation_update, with a fraction aggregating its
     * descendants (see ProgressOperation::fraction).
     *
     * Completion. A logger completes when it ends without a new exception
     * after reaching its number of steps; a logger without step count
     * (nb_steps == 0) completes when it ends without exception, whatever the
     * number of increments. Otherwise it fails.
     *
     * Levels mean verbosity only: loggers of every level count in the
     * operation fraction and are listed in its snapshots.
     *
     * Limitations of the implicit parent:
     * - when async++ runs a task inline on a thread waiting for another
     * task, a logger created in that task gets the waiting thread's logger
     * as parent (still an ancestor of the real work);
     * - in an OpenMP loop, only the master thread sees the caller's
     * loggers: loggers created on the other threads have no implicit
     * parent.
     * Pass the parent explicitly when the fraction matters.
     */
    class opengeode_basic_api ProgressLogger
    {
    public:
        struct RootTag
        {
        };
        static constexpr RootTag root{};

        /*!
         * Start a progress of nb_steps steps described by message, without
         * root marker: implicit parent, if any; never starts an operation.
         */
        ProgressLogger(
            Logger::LEVEL level, const std::string& message, index_t nb_steps );

        /*!
         * Logger marked root: starts an operation, unless its implicit
         * parent (the innermost active logger of the current thread) belongs
         * to an operation, in which case it is an ordinary child of that
         * logger. Under a logger outside any operation, it starts a new
         * operation, without parent.
         */
        ProgressLogger( RootTag /*root*/,
            Logger::LEVEL level,
            const std::string& message,
            index_t nb_steps );

        /*!
         * Logger with an explicit parent, for instance a logger created in a
         * task spawned by the parent's thread. It is a descendant of the
         * parent, never a root.
         */
        ProgressLogger( const ProgressLogger& parent,
            Logger::LEVEL level,
            const std::string& message,
            index_t nb_steps );

        ~ProgressLogger();

        /*!
         * Return the identifier of the logger, as in the events sent to the
         * ProgressLoggerClients
         */
        [[nodiscard]] const uuid& id() const;

        /*!
         * Advance the progress by one step and return the current step.
         * Clients are updated at most once per refresh interval (default
         * 1 s). Held steps (not sent yet) need no client update to count in
         * the operation: they appear in the next operation snapshot, which
         * is sent on the next event of the operation (start, update or end
         * of any of its loggers, throttled by the operation refresh
         * interval).
         * May be called from any thread.
         * @exception OperationCancelled if a cancellation has been requested:
         * each increment is a cancellation point.
         * @see Cancellation
         */
        index_t increment();

        /*!
         * Advance the progress by nb_increments steps and return the current
         * step
         * @exception OperationCancelled if a cancellation has been requested:
         * each increment is a cancellation point.
         * @see Cancellation
         */
        index_t increment( index_t nb_increments );

        /*!
         * Add one step to the total number of steps and return it, for a
         * total not known at start. The operation fraction never decreases,
         * even when the total grows.
         */
        index_t increment_nb_steps();

        /*!
         * Add nb_steps steps to the total number of steps and return it
         * @see increment_nb_steps()
         */
        index_t increment_nb_steps( index_t nb_steps );

        /*!
         * Minimum time between two updates of this logger sent to the
         * clients (default 1 s).
         */
        void set_refresh_interval( absl::Duration refresh_interval );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
} // namespace geode
