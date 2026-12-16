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

#include "../common.hpp"

#include <chrono>
#include <optional>
#include <thread>

#include <geode/basic/assert.hpp>
#include <geode/basic/cancellation.hpp>
#include <geode/basic/library.hpp>

namespace
{
    // Python context manager owning a geode::CancellationScope while its
    // with block runs
    struct PythonCancellationScope
    {
        std::optional< geode::CancellationScope > scope;
    };
} // namespace

namespace geode
{
    void define_cancellation( pybind11::module& module )
    {
        pybind11::class_< Cancellation >( module, "Cancellation",
            "Process-wide cooperative cancellation: a host requests a "
            "cancellation (from any thread) and long operations of the "
            "library check it at regular intervals (every "
            "ProgressLogger.increment does), raising OpenGeodeCancelledError. "
            "Without request, nothing changes. A request is effective only "
            "inside a CancellationScope: outside any scope, is_requested "
            "returns False and check never raises. Only one cancellable "
            "operation per process at a time is supported: the request is "
            "shared by every thread and every running operation. Delimit the "
            "operation with a CancellationScope." )
            .def_static( "request", &Cancellation::request,
                "Request the cancellation of the running operation. Can be "
                "called from any thread: a Python thread can call it while "
                "another one runs a library call releasing the GIL. The "
                "request is effective only inside a CancellationScope, and is "
                "cleared when a CancellationScope is entered or exited: a "
                "request made before the scope is entered is dropped" )
            .def_static( "is_requested", &Cancellation::is_requested,
                "Return True if a CancellationScope is active and a "
                "cancellation has been requested in it" )
            .def_static( "check", &Cancellation::check,
                "Raise OpenGeodeCancelledError if a CancellationScope is "
                "active and a cancellation has been requested in it, do "
                "nothing otherwise (never raises outside any scope)" );

        pybind11::class_< PythonCancellationScope >( module,
            "CancellationScope",
            "Context manager delimiting a cancellable operation: requests are "
            "effective only inside the with block. Entering and exiting it "
            "(normally or by an exception) clear any pending cancellation "
            "request, so a request made before entering is dropped: a host "
            "enters the scope before enabling its cancel button. Only the "
            "host delimiting the operation enters a scope, library code never "
            "does: scopes do not nest. It never swallows the exception (an "
            "OpenGeodeCancelledError goes on to the caller). Only one "
            "cancellable operation per process at a time is supported" )
            .def( pybind11::init<>(),
                "Create the scope; the pending request is cleared when "
                "entering the with block, not here" )
            .def(
                "__enter__",
                []( PythonCancellationScope& self )
                    -> PythonCancellationScope& {
                    self.scope.emplace();
                    return self;
                },
                pybind11::return_value_policy::reference,
                "Clear the pending cancellation request and return the scope" )
            .def(
                "__exit__",
                []( PythonCancellationScope& self,
                    const pybind11::object& /*exc_type*/,
                    const pybind11::object& /*exc_value*/,
                    const pybind11::object& /*traceback*/ ) {
                    self.scope.reset();
                    return false;
                },
                pybind11::arg( "exc_type" ), pybind11::arg( "exc_value" ),
                pybind11::arg( "traceback" ),
                "Clear the pending cancellation request and return False: the "
                "exception raised in the with block, if any, propagates" );

        // Internal, test-only: a cancellation thrown in the library goes
        // through throw_lippincott unchanged.
        module.def( "_throw_cancellation_through_lippincott_for_test", [] {
            try
            {
                throw OperationCancelled{};
            }
            catch( ... )
            {
                throw_lippincott< OpenGeodeBasicException >(
                    OpenGeodeException::TYPE::internal,
                    "[Test] should not wrap a cancellation" );
            }
        } );
        // Internal, test-only: checks the cancellation every millisecond with
        // the GIL released, for at most timeout seconds; returns False if no
        // cancellation was requested in time.
        module.def(
            "_wait_for_cancellation_for_test",
            []( double timeout ) {
                const auto deadline =
                    std::chrono::steady_clock::now()
                    + std::chrono::duration< double >( timeout );
                while( std::chrono::steady_clock::now() < deadline )
                {
                    Cancellation::check();
                    std::this_thread::sleep_for(
                        std::chrono::milliseconds( 1 ) );
                }
                return false;
            },
            pybind11::arg( "timeout" ),
            pybind11::call_guard< pybind11::gil_scoped_release >() );
    }
} // namespace geode
