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

#include "../../../common.hpp"

#include <geode/model/mixin/core/corner_collection.hpp>

#define PYTHON_CORNER_COLLECTION( dimension )                                  \
    const auto name##dimension =                                               \
        "CornerCollection" + std::to_string( dimension ) + "D";                \
    pybind11::class_< CornerCollection##dimension##D, Component##dimension##D, \
        pybind11::smart_holder >( module, name##dimension.c_str(),             \
        "Collection component grouping Corners; its items are given by "       \
        "corner_collection_items()" )                                          \
        .def( "component_id", &CornerCollection##dimension##D::component_id,   \
            "Return the ComponentID (type and uuid) of the component" )        \
        .def_static( "component_type_static",                                  \
            &CornerCollection##dimension##D::component_type_static,            \
            "Return the ComponentType of all the CornerCollections, without "  \
            "needing an instance" )

namespace geode
{
    void define_corner_collection( pybind11::module& module )
    {
        PYTHON_CORNER_COLLECTION( 1 );
        PYTHON_CORNER_COLLECTION( 2 );
        PYTHON_CORNER_COLLECTION( 3 );
    }
} // namespace geode
