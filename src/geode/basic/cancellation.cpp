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

#include <geode/basic/cancellation.hpp>

#include <atomic>

namespace
{
    std::atomic< bool > cancellation_requested{ false };
    std::atomic< bool > scope_active{ false };

    void clear_request()
    {
        cancellation_requested.store( false, std::memory_order_release );
    }
} // namespace

namespace geode
{
    const char* OperationCancelled::what() const noexcept
    {
        return "Operation cancelled";
    }

    void Cancellation::request()
    {
        cancellation_requested.store( true, std::memory_order_release );
    }

    bool Cancellation::is_requested()
    {
        return scope_active.load( std::memory_order_acquire )
               && cancellation_requested.load( std::memory_order_acquire );
    }

    void Cancellation::check()
    {
        if( is_requested() )
        {
            throw OperationCancelled{};
        }
    }

    CancellationScope::CancellationScope()
    {
        clear_request();
        scope_active.store( true, std::memory_order_release );
    }

    CancellationScope::~CancellationScope()
    {
        scope_active.store( false, std::memory_order_release );
        clear_request();
    }
} // namespace geode
