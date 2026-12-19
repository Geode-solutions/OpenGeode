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

#include <geode/basic/common.hpp>
#include <geode/basic/logger.hpp>

namespace geode
{
    struct ProgressOperation;
    struct uuid;
} // namespace geode

namespace geode
{
    /*!
     * Receiver of ProgressLogger events, registered with
     * ProgressLoggerManager::register_client.
     * Every callback runs under the ProgressLoggerManager lock, possibly on
     * a worker thread: it must not create a ProgressLogger. An exception
     * thrown by a callback is logged and does not reach the other clients.
     */
    class opengeode_basic_api ProgressLoggerClient
    {
    public:
        virtual ~ProgressLoggerClient() = default;

        virtual void start( const uuid& progress_logger_id,
            Logger::LEVEL level,
            const std::string& message,
            index_t nb_steps ) = 0;

        virtual void update( const uuid& progress_logger_id,
            Logger::LEVEL level,
            index_t current_step,
            index_t nb_steps ) = 0;

        virtual void completed(
            const uuid& progress_logger_id, Logger::LEVEL level ) = 0;

        virtual void failed(
            const uuid& progress_logger_id, Logger::LEVEL level ) = 0;

        /*!
         * Snapshot of an operation started by a root ProgressLogger: sent
         * when its root starts, at most once per operation refresh interval
         * while its loggers report events, and when its root ends (final
         * status, no loggers listed).
         * The default implementation ignores it.
         * @see ProgressOperation
         */
        virtual void operation_update( const ProgressOperation& /*operation*/ )
        {
        }

    protected:
        ProgressLoggerClient() = default;
    };
} // namespace geode
