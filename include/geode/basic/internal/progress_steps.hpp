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

#include <atomic>

#include <geode/basic/common.hpp>

namespace geode::internal
{
    /*!
     * Live step counters of a ProgressLogger. The logger increments them
     * without lock from any thread; the operation tree reads them when it
     * takes a snapshot, so that steps not sent yet to the clients (held by
     * the logger refresh interval) still count in the operation.
     */
    class ProgressSteps
    {
    public:
        explicit ProgressSteps( index_t nb_steps ) : nb_steps_( nb_steps ) {}

        [[nodiscard]] index_t current() const
        {
            return current_.load( std::memory_order_relaxed );
        }

        [[nodiscard]] index_t nb_steps() const
        {
            return nb_steps_.load( std::memory_order_relaxed );
        }

        index_t increment( index_t nb_increments )
        {
            return current_.fetch_add(
                       nb_increments, std::memory_order_relaxed )
                   + nb_increments;
        }

        index_t increment_nb_steps( index_t nb_steps )
        {
            return nb_steps_.fetch_add( nb_steps, std::memory_order_relaxed )
                   + nb_steps;
        }

    private:
        std::atomic< index_t > nb_steps_;
        std::atomic< index_t > current_{ 0 };
    };
} // namespace geode::internal
