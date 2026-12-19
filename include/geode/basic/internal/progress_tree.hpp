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
#include <string>

#include <absl/time/time.h>

#include <geode/basic/common.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/pimpl.hpp>
#include <geode/basic/progress_operation.hpp>

namespace geode::internal
{
    class ProgressSteps;
} // namespace geode::internal

namespace geode::internal
{
    /*!
     * Tree of the active ProgressLoggers and of the operations they belong
     * to. No locking, no client: the caller serializes the calls and passes
     * the current time.
     * Each event returns the operation it belongs to, if any.
     */
    class opengeode_basic_api ProgressTree
    {
        OPENGEODE_DISABLE_COPY_AND_MOVE( ProgressTree );

    public:
        ProgressTree();
        ~ProgressTree();

        /*!
         * Add an active logger.
         * A logger with a known active parent joins its parent's operation
         * (if any), even when marked root. A root without parent starts a
         * new operation identified by its id. A logger without parent, not
         * marked root, joins the only active operation as an orphan, or
         * none if zero or several operations are active.
         * A parent that is not active is ignored.
         */
        std::optional< uuid > start( const uuid& id,
            const std::optional< uuid >& parent,
            bool root,
            Logger::LEVEL level,
            std::string message,
            index_t nb_steps,
            absl::Time now );

        /*!
         * Set the current step and number of steps of an active logger. An
         * update with a lower current step than the stored one (late update
         * from another thread) is ignored: a logger never goes back.
         */
        /*!
         * Same as start, with the live step counters of the logger: its
         * snapshots then use them (never lower than the last update), so
         * that steps the logger holds back still count.
         */
        std::optional< uuid > start( const uuid& id,
            const std::optional< uuid >& parent,
            bool root,
            Logger::LEVEL level,
            std::string message,
            std::shared_ptr< const ProgressSteps > steps,
            absl::Time now );

        std::optional< uuid > update(
            const uuid& id, index_t current, index_t nb_steps, absl::Time now );

        /*!
         * Remove an active logger. Its children are re-linked to its parent.
         * When an operation root ends, the operation ends with the given
         * status and its remaining loggers belong to no operation anymore.
         */
        std::optional< uuid > end(
            const uuid& id, PROGRESS_STATUS status, absl::Time now );

        [[nodiscard]] bool is_active( const uuid& id ) const;

        /*!
         * Minimum time between two snapshots of a running operation
         * (default 1 s).
         */
        void set_refresh_interval( absl::Duration interval );

        /*!
         * Return true if a snapshot of the operation should be sent now: at
         * its start (no snapshot taken yet), at its end (last ended
         * operation), or when the refresh interval has elapsed since its
         * last snapshot. Unknown operations are never sent.
         */
        [[nodiscard]] bool should_send(
            const uuid& operation, absl::Time now ) const;

        /*!
         * Snapshot of an active operation, or of the last ended one: the
         * snapshot of an ended operation is valid only until the next end.
         * Not const: the operation remembers the fraction returned, so that
         * the next snapshots never report a lower one, and the time of the
         * snapshot, for should_send. Take a snapshot only to send it.
         */
        [[nodiscard]] ProgressOperation snapshot(
            const uuid& operation, absl::Time now );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
} // namespace geode::internal
