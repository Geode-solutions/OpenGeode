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
    /*!
     * Report the progress of a long task to the registered clients
     */
    class opengeode_basic_api ProgressLogger
    {
    public:
        /*!
         * Start a progress of nb_steps steps described by message
         */
        ProgressLogger(
            Logger::LEVEL level, const std::string& message, index_t nb_steps );
        ~ProgressLogger();

        /*!
         * Advance the progress by one step and return the current step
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
         * Add one step to the total number of steps and return it
         */
        index_t increment_nb_steps();

        /*!
         * Add nb_steps steps to the total number of steps and return it
         */
        index_t increment_nb_steps( index_t nb_steps );

        void set_refresh_interval( absl::Duration refresh_interval );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
} // namespace geode
