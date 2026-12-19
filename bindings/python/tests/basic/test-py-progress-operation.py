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

import threading

import geode_test_env

import basic as opengeode

TIMEOUT = 30


class Recorder:
    def __init__(self):
        self.events = []
        self.condition = threading.Condition()

    def __call__(self, event):
        with self.condition:
            self.events.append(event)
            self.condition.notify_all()

    def wait_for(self, predicate, what):
        with self.condition:
            if not self.condition.wait_for(
                lambda: any(predicate(event) for event in self.events), TIMEOUT
            ):
                raise ValueError(f"[Test] No {what} event: {self.events}")
            return next(event for event in self.events if predicate(event))


def check_operation_events(Logger):
    ProgressLogger = opengeode.ProgressLogger
    recorder = Recorder()
    opengeode.add_operation_listener(recorder)
    opengeode.add_operation_listener(recorder)
    ProgressLogger.set_operation_refresh_interval(0)
    root = ProgressLogger.root(Logger.Level.info, "operation root", 2)
    root_id = root.id()
    if not isinstance(root_id, str) or not root_id:
        raise ValueError("[Test] ProgressLogger.id() should be a non-empty string")
    child = ProgressLogger(root, Logger.Level.debug, "operation child", 2)
    child_id = child.id()
    child.increment()
    child.increment()
    del child
    root.increment()
    root.increment()
    del root

    def lists_child(event):
        return event.status == "running" and any(
            logger[0] == child_id for logger in event.loggers
        )

    running = recorder.wait_for(lists_child, "running with child")
    if running.id != root_id:
        raise ValueError("[Test] Operation id should be the root id")
    loggers = {logger[0]: logger for logger in running.loggers}
    _, parent, kind, level, message, current, nb_steps = loggers[child_id]
    if parent != root_id or kind != "descendant":
        raise ValueError(f"[Test] Wrong child node: {loggers[child_id]}")
    if level != Logger.Level.debug or message != "operation child" or nb_steps != 2:
        raise ValueError(f"[Test] Wrong child node: {loggers[child_id]}")
    root_node = loggers[root_id]
    if root_node[1] is not None or root_node[2] != "root":
        raise ValueError(f"[Test] Wrong root node: {root_node}")
    if [running.loggers[index][0] for index in running.chain] != [root_id, child_id]:
        raise ValueError(f"[Test] Wrong active chain: {running.chain}")
    if not 0.0 <= running.fraction <= 1.0 or running.elapsed < 0.0:
        raise ValueError("[Test] Wrong running fraction or elapsed time")

    completed = recorder.wait_for(
        lambda event: event.status == "completed", "completed"
    )
    if completed.id != root_id or completed.fraction != 1.0:
        raise ValueError(f"[Test] Wrong completed event: {completed}")
    if completed.loggers or completed.chain:
        raise ValueError("[Test] The final snapshot should list no loggers")
    with recorder.condition:
        fractions = [event.fraction for event in recorder.events]
        if fractions != sorted(fractions):
            raise ValueError(f"[Test] Fraction decreased: {fractions}")
        if len([e for e in recorder.events if e.status == "completed"]) != 1:
            raise ValueError("[Test] Listener called twice per event")

    opengeode.remove_operation_listener(recorder)
    opengeode.remove_operation_listener(recorder)
    with recorder.condition:
        nb_events = len(recorder.events)
    unheard = ProgressLogger.root(Logger.Level.info, "unheard operation", 1)
    unheard.increment()
    del unheard
    # A progress listener drains the queue: the operation events queued
    # meanwhile must not reach the removed listener
    progress_recorder = Recorder()
    opengeode.add_progress_listener(progress_recorder)
    last = ProgressLogger(Logger.Level.info, "after removal", 1)
    last.increment()
    del last
    progress_recorder.wait_for(
        lambda event: event.message == "after removal" and event.kind == "completed",
        "progress",
    )
    opengeode.remove_progress_listener(progress_recorder)
    with recorder.condition:
        if len(recorder.events) != nb_events:
            raise ValueError("[Test] Removed listener still called")
    ProgressLogger.set_operation_refresh_interval(1.0)


def check_failed_operation(Logger):
    ProgressLogger = opengeode.ProgressLogger
    recorder = Recorder()
    opengeode.add_operation_listener(recorder)
    root = ProgressLogger.root(Logger.Level.info, "failed operation", 2)
    root_id = root.id()
    del root
    failed = recorder.wait_for(
        lambda event: event.id == root_id and event.status != "running", "final"
    )
    if failed.status != "failed":
        raise ValueError(f"[Test] Wrong final status: {failed.status}")
    opengeode.remove_operation_listener(recorder)


if __name__ == "__main__":
    Logger = opengeode.Logger
    check_operation_events(Logger)
    check_failed_operation(Logger)
