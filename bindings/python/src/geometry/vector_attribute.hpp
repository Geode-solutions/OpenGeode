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

#include "../basic/attribute.hpp"

#include <geode/geometry/vector.hpp>

namespace geode
{
    template < index_t dimension >
    struct AttributeArrayTraits< Vector< dimension > >
    {
        using Scalar = double;
        static constexpr size_t nb_items = dimension;
        static Scalar item( const Vector< dimension >& value, size_t i )
        {
            return value.value( static_cast< local_index_t >( i ) );
        }
        static void set_item(
            Vector< dimension >& value, size_t i, Scalar item )
        {
            value.set_value( static_cast< local_index_t >( i ), item );
        }
    };

    /*!
     * Vector is a value class: an optional Vector field (no_value of
     * AttributeValues) is a copy that can be set to None.
     */
    template < index_t dimension >
    struct is_python_value_type< Vector< dimension > > : std::true_type
    {
    };
} // namespace geode
