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
     * when it reached its number of steps without exception, cancelled when
     * it ended by exception while a cancellation was requested, failed
     * otherwise.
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
     * - orphan: a logger without parent that joined the only active
     * operation as activity only.
     */
    enum struct PROGRESS_KIND : std::uint8_t
    {
        root,
        descendant,
        orphan
    };

    /*!
     * State of one active ProgressLogger of an operation.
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
         * Progress of the operation in [0, 1], never decreasing.
         */
        double fraction;
        /*!
         * Active loggers of the operation, in start order.
         * The final snapshot (status not running) lists no loggers.
         */
        std::vector< ProgressNode > loggers;
        /*!
         * Active chain from the root down: indices into loggers.
         */
        std::vector< index_t > chain;
    };
} // namespace geode
