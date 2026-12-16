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

#include <geode/basic/opengeode_basic_export.hpp>

namespace geode
{
    /*!
     * Exception thrown by Cancellation::check() when a cancellation has been
     * requested.
     * It does not derive from std::exception on purpose: it is control flow,
     * not an error, and it must pass through every
     * catch( const std::exception& ) that wraps or swallows errors.
     * Catch it explicitly with catch( const geode::OperationCancelled& ).
     */
    class opengeode_basic_api OperationCancelled
    {
    public:
        [[nodiscard]] const char* what() const noexcept;
    };

    /*!
     * Process-wide cooperative cancellation.
     * A host requests a cancellation (from any thread) and long operations
     * call check() at regular intervals (every ProgressLogger::increment()
     * already does). Without request, check() does nothing.
     * A request is effective only while a CancellationScope is active:
     * outside any scope, is_requested() returns false and check() never
     * throws, so a late request (made after the operation's scope closed)
     * cannot cancel a later, unrelated call.
     * Only one cancellable operation per process at a time is supported: the
     * request is shared by every thread and every running operation.
     * @see CancellationScope
     */
    class opengeode_basic_api Cancellation
    {
    public:
        /*!
         * Request the cancellation of the running operation.
         * Can be called from any thread, with or without an active scope.
         * The request is cleared when a CancellationScope is entered or
         * exited: a request made before the scope opens is dropped.
         */
        static void request();

        /*!
         * Return true if a CancellationScope is active and a cancellation
         * has been requested in it.
         */
        [[nodiscard]] static bool is_requested();

        /*!
         * Throw OperationCancelled if a CancellationScope is active and a
         * cancellation has been requested in it. Outside any scope, never
         * throws.
         */
        static void check();
    };

    /*!
     * RAII helper delimiting a cancellable operation: cancellation requests
     * are effective only while a scope is active. It clears any pending
     * request on construction and on destruction (normal or exceptional exit).
     * A request made before the scope opens is therefore dropped: a host opens
     * the scope before enabling its cancel button.
     * Only the host delimiting the operation creates a scope; library code
     * never does: a nested scope would clear the host's request on entry and
     * deactivate the cancellation on exit. Scopes do not nest.
     * Only one cancellable operation per process at a time is supported.
     */
    class opengeode_basic_api CancellationScope
    {
    public:
        CancellationScope();
        ~CancellationScope();

        CancellationScope( const CancellationScope& ) = delete;
        CancellationScope& operator=( const CancellationScope& ) = delete;
        CancellationScope( CancellationScope&& ) = delete;
        CancellationScope& operator=( CancellationScope&& ) = delete;
    };
} // namespace geode
