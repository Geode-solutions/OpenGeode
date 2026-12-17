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

#include <atomic>
#include <stdexcept>
#include <thread>

#include <async++.h>

#include <geode/basic/assert.hpp>
#include <geode/basic/cancellation.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/progress_logger.hpp>

#include <geode/tests/common.hpp>

namespace
{
    template < typename Function >
    bool throws_cancelled( Function&& function )
    {
        try
        {
            function();
        }
        catch( const geode::OperationCancelled& )
        {
            return true;
        }
        return false;
    }
} // namespace

void test_no_request()
{
    const geode::CancellationScope scope;
    geode::OpenGeodeBasicException::test( !geode::Cancellation::is_requested(),
        "[Test] No cancellation should be requested" );
    const auto cancelled = throws_cancelled( [] {
        geode::Cancellation::check();
    } );
    geode::OpenGeodeBasicException::test(
        !cancelled, "[Test] check() should do nothing without request" );
}

void test_request()
{
    const geode::CancellationScope scope;
    geode::Cancellation::request();
    geode::OpenGeodeBasicException::test( geode::Cancellation::is_requested(),
        "[Test] Cancellation should be requested" );
    const auto cancelled = throws_cancelled( [] {
        geode::Cancellation::check();
    } );
    geode::OpenGeodeBasicException::test(
        cancelled, "[Test] check() should throw after request()" );
    geode::OpenGeodeBasicException::test(
        std::string_view{ geode::OperationCancelled{}.what() }.size() > 0,
        "[Test] OperationCancelled should have a message" );
}

void test_request_without_scope()
{
    geode::Cancellation::request();
    geode::OpenGeodeBasicException::test( !geode::Cancellation::is_requested(),
        "[Test] A request should not be effective outside a scope" );
    const auto check_cancelled = throws_cancelled( [] {
        geode::Cancellation::check();
    } );
    geode::OpenGeodeBasicException::test(
        !check_cancelled, "[Test] check() should not throw outside a scope" );
    geode::ProgressLogger logger{ geode::Logger::LEVEL::info,
        "Unscoped operation", 2 };
    const auto increment_cancelled = throws_cancelled( [&logger] {
        logger.increment();
    } );
    geode::OpenGeodeBasicException::test( !increment_cancelled,
        "[Test] ProgressLogger::increment() should not throw outside a "
        "scope" );
    {
        const geode::CancellationScope scope;
        geode::OpenGeodeBasicException::test(
            !geode::Cancellation::is_requested(),
            "[Test] Opening a scope should drop an earlier request" );
        const auto cancelled = throws_cancelled( [] {
            geode::Cancellation::check();
        } );
        geode::OpenGeodeBasicException::test( !cancelled,
            "[Test] check() should not throw for a request made before the "
            "scope" );
    }
}

void test_scope()
{
    geode::Cancellation::request();
    {
        const geode::CancellationScope scope;
        geode::OpenGeodeBasicException::test(
            !geode::Cancellation::is_requested(),
            "[Test] Scope should clear the request on entry" );
        geode::Cancellation::request();
    }
    geode::OpenGeodeBasicException::test( !geode::Cancellation::is_requested(),
        "[Test] Scope should clear the request on normal exit" );

    try
    {
        const geode::CancellationScope scope;
        geode::Cancellation::request();
        throw std::runtime_error{ "error" };
    }
    catch( const std::exception& )
    {
    }
    geode::OpenGeodeBasicException::test( !geode::Cancellation::is_requested(),
        "[Test] Scope should clear the request on exceptional exit" );

    const auto cancelled = throws_cancelled( [] {
        const geode::CancellationScope scope;
        geode::Cancellation::request();
        geode::Cancellation::check();
    } );
    geode::OpenGeodeBasicException::test(
        cancelled && !geode::Cancellation::is_requested(),
        "[Test] Scope should clear the request when cancelled" );
}

void test_throw_lippincott()
{
    const geode::CancellationScope scope;
    geode::Cancellation::request();
    bool wrapped{ false };
    const auto cancelled = throws_cancelled( [&wrapped] {
        try
        {
            try
            {
                geode::Cancellation::check();
            }
            catch( ... )
            {
                geode::throw_lippincott< geode::OpenGeodeBasicException >(
                    geode::OpenGeodeException::TYPE::internal, "inner" );
            }
        }
        catch( const geode::OpenGeodeException& )
        {
            wrapped = true;
        }
        catch( ... )
        {
            geode::throw_lippincott< geode::OpenGeodeBasicException >(
                geode::OpenGeodeException::TYPE::data, "outer" );
        }
    } );
    geode::OpenGeodeBasicException::test( cancelled && !wrapped,
        "[Test] throw_lippincott should let OperationCancelled through" );
}

void test_progress_logger()
{
    const geode::CancellationScope scope;
    geode::ProgressLogger logger{ geode::Logger::LEVEL::info,
        "Cancellable operation", 10 };
    logger.increment();
    geode::Cancellation::request();
    const auto cancelled = throws_cancelled( [&logger] {
        logger.increment();
    } );
    geode::OpenGeodeBasicException::test( cancelled,
        "[Test] ProgressLogger::increment() should throw after request()" );
}

void test_parallel_for()
{
    const geode::CancellationScope scope;
    constexpr int nb_iterations{ 1000000 };
    constexpr int request_at{ 100 };
    std::atomic< int > nb_started{ 0 };
    std::atomic< int > nb_done{ 0 };
    const auto cancelled = throws_cancelled( [&] {
        async::parallel_for(
            async::irange( 0, nb_iterations ), [&]( int /*unused*/ ) {
                if( ++nb_started == request_at )
                {
                    std::thread requester{ [] {
                        geode::Cancellation::request();
                    } };
                    requester.join();
                }
                geode::Cancellation::check();
                ++nb_done;
            } );
    } );
    geode::OpenGeodeBasicException::test( cancelled,
        "[Test] OperationCancelled should propagate out of parallel_for" );
    geode::OpenGeodeBasicException::test( nb_done.load() < nb_iterations,
        "[Test] Cancellation should stop the parallel_for loop" );
    geode::Logger::info( "[Test] parallel_for stopped after ", nb_done.load(),
        " iterations out of ", nb_iterations );
}

void test()
{
    test_no_request();
    test_request();
    test_request_without_scope();
    test_scope();
    test_throw_lippincott();
    test_progress_logger();
    test_parallel_for();
    geode::OpenGeodeBasicException::test( !geode::Cancellation::is_requested(),
        "[Test] No cancellation should remain requested" );
}

OPENGEODE_TEST( "cancellation" )
