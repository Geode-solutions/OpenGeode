# -*- coding: utf-8 -*-
# Copyright (c) 2019 - 2026 Geode-solutions
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.


import geode_test_env

import threading
import time

import opengeode
import opengeode_py_basic


def check(condition, message):
    if not condition:
        raise ValueError(f"[Test] {message}")


def expect_cancelled(function, message):
    try:
        function()
    except opengeode.OpenGeodeError as error:
        raise ValueError(f"[Test] {message}: cancel caught as OpenGeodeError") from error
    except opengeode.OperationCancelled as error:
        check(str(error) == "Operation cancelled", f"{message}: wrong message {error}")
        return
    raise ValueError(f"[Test] {message}: should raise OperationCancelled")


def check_class():
    check(
        issubclass(opengeode.OperationCancelled, BaseException),
        "OperationCancelled should derive BaseException",
    )
    for base in [Exception, opengeode.OpenGeodeError, RuntimeError]:
        check(
            not issubclass(opengeode.OperationCancelled, base),
            f"OperationCancelled should not derive {base.__name__}",
        )
    check(
        opengeode.OperationCancelled.__module__
        == opengeode_py_basic.__name__,
        "OperationCancelled should be qualified by its module",
    )


def check_not_caught_by_exception():
    try:
        with opengeode.CancellationScope():
            opengeode.Cancellation.request()
            try:
                opengeode.Cancellation.check()
            except Exception as error:
                raise ValueError("[Test] except Exception caught the cancel") from error
    except opengeode.OperationCancelled:
        return
    raise ValueError("[Test] The cancel should reach the outer handler")


def check_no_request():
    with opengeode.CancellationScope():
        check(not opengeode.Cancellation.is_requested(), "No request expected")
        opengeode.Cancellation.check()
        progress = opengeode.ProgressLogger(opengeode.Logger.Level.debug, "no cancel", 2)
        progress.increment()


def check_request():
    with opengeode.CancellationScope():
        opengeode.Cancellation.request()
        check(opengeode.Cancellation.is_requested(), "Request expected")
        expect_cancelled(opengeode.Cancellation.check, "check after request")
        # The request stays until the end of the scope
        check(opengeode.Cancellation.is_requested(), "Request should stay")
        progress = opengeode.ProgressLogger(opengeode.Logger.Level.debug, "cancel", 2)
        expect_cancelled(progress.increment, "ProgressLogger.increment")
    check(not opengeode.Cancellation.is_requested(), "Scope exit should clear")


def check_request_without_scope():
    # A request is effective only inside a scope: a late cancel cannot reach
    # a later unscoped call
    opengeode.Cancellation.request()
    check(not opengeode.Cancellation.is_requested(), "No effect outside a scope")
    opengeode.Cancellation.check()
    progress = opengeode.ProgressLogger(opengeode.Logger.Level.debug, "unscoped", 2)
    progress.increment()
    with opengeode.CancellationScope():
        check(not opengeode.Cancellation.is_requested(), "Entry should drop it")
        opengeode.Cancellation.check()


def check_scope_clears_on_entry():
    with opengeode.CancellationScope():
        opengeode.Cancellation.request()
        opengeode.CancellationScope()
        check(opengeode.Cancellation.is_requested(), "Construction should not clear")
    opengeode.Cancellation.request()
    scope = opengeode.CancellationScope()
    with scope as entered:
        check(entered is scope, "__enter__ should return the scope")
        check(not opengeode.Cancellation.is_requested(), "Entry should clear")
        opengeode.Cancellation.request()
    check(not opengeode.Cancellation.is_requested(), "Exit should clear")
    # A kept reference does not keep the flag alive, and the scope is reusable
    opengeode.Cancellation.request()
    with scope:
        check(not opengeode.Cancellation.is_requested(), "Re-entry should clear")


def check_scope_clears_on_exception():
    try:
        with opengeode.CancellationScope():
            opengeode.Cancellation.request()
            opengeode.Cancellation.check()
    except opengeode.OperationCancelled:
        pass
    else:
        raise ValueError("[Test] The cancel should not be swallowed")
    check(not opengeode.Cancellation.is_requested(), "Exceptional exit should clear")
    try:
        with opengeode.CancellationScope():
            opengeode.Cancellation.request()
            raise KeyError("other")
    except KeyError:
        pass
    else:
        raise ValueError("[Test] Other exceptions should not be swallowed")
    check(not opengeode.Cancellation.is_requested(), "Exit by KeyError should clear")


def check_library_cancel():
    # A cancel thrown in the library goes through throw_lippincott unchanged
    with opengeode.CancellationScope():
        expect_cancelled(
            opengeode_py_basic._throw_cancellation_through_lippincott_for_test,
            "cancel through throw_lippincott",
        )


def check_request_from_thread():
    # The library call releases the GIL: a Python thread requests the cancel
    with opengeode.CancellationScope():
        requester = threading.Thread(
            target=lambda: (time.sleep(0.1), opengeode.Cancellation.request())
        )
        requester.start()
        start = time.monotonic()
        expect_cancelled(
            lambda: opengeode_py_basic._wait_for_cancellation_for_test(30.0),
            "cancel requested by another thread",
        )
        requester.join()
        check(time.monotonic() - start < 10.0, "The cancel took too long")
    check(not opengeode.Cancellation.is_requested(), "Scope exit should clear")


if __name__ == "__main__":
    check_class()
    check_not_caught_by_exception()
    check_no_request()
    check_request()
    check_request_without_scope()
    check_scope_clears_on_entry()
    check_scope_clears_on_exception()
    check_library_cancel()
    check_request_from_thread()
