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

#include <optional>
#include <string>
#include <vector>

#include <absl/time/time.h>

#include <geode/basic/common.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/uuid.hpp>

namespace geode
{
    /*!
     * Status of a progress operation.
     * The final status is given by the end of the operation root: completed
     * when it reached its number of steps without exception; otherwise
     * cancelled when a cancellation was requested at its end (whether it
     * ended by exception or short of its number of steps), failed when not.
     */
    enum struct PROGRESS_STATUS : std::uint8_t
    {
        running,
        completed,
        failed,
        cancelled
    };

    /*!
     * Role of a ProgressLogger in a progress operation.
     * - root: the logger that started the operation;
     * - descendant: a logger whose parent belongs to the operation;
     * - orphan: a logger without parent and without root marker, started
     * while exactly one operation was active: it is listed as activity
     * only and does not count in the fraction.
     */
    enum struct PROGRESS_KIND : std::uint8_t
    {
        root,
        descendant,
        orphan
    };

    /*!
     * State of one active ProgressLogger of an operation.
     * current and nb_steps are the logger's live counters when the snapshot
     * is taken, including the steps not sent yet to the clients (throttled
     * by the logger refresh interval). current never exceeds a non-zero
     * nb_steps.
     */
    struct ProgressNode
    {
        uuid id;
        std::optional< uuid > parent;
        PROGRESS_KIND kind;
        Logger::LEVEL level;
        std::string message;
        index_t current;
        index_t nb_steps;
    };

    /*!
     * Snapshot of a progress operation: a root ProgressLogger and every
     * active logger running under it.
     * A snapshot is sent when the root starts, at most once per operation
     * refresh interval while loggers of the operation report events (see
     * ProgressLoggerManager::set_operation_refresh_interval), and when the
     * root ends.
     * @see ProgressLoggerClient::operation_update
     */
    struct ProgressOperation
    {
        /*!
         * Identifier of the operation: the id of its root logger.
         */
        uuid id;
        PROGRESS_STATUS status;
        /*!
         * Time elapsed since the root logger started.
         */
        absl::Duration elapsed;
        /*!
         * Progress of the operation in [0, 1]: f(root), never lower than
         * the last value sent, and 1 when the root completes.
         * For a logger L with nb_steps(L) > 0:
         * f(L) = min( 1, ( current(L) + min( nb_steps(L) - current(L),
         *                  sum of f(C) over active children C ) )
         *                / nb_steps(L) )
         * A child fills one step of its parent; parallel children each fill
         * one step, capped at the parent's remaining steps. A logger with
         * nb_steps(L) == 0 has f(L) = 0. Orphans do not count.
         */
        double fraction;
        /*!
         * Active loggers of the operation, in start order.
         * The final snapshot (status not running) lists no loggers.
         */
        std::vector< ProgressNode > loggers;
        /*!
         * Active chain from the root down, at each level the most recently
         * started active child: indices into loggers.
         */
        std::vector< index_t > chain;
    };
} // namespace geode
