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

#include <geode/mesh/core/point_set.hpp>

#include <geode/model/mixin/core/corner.hpp>

#define PYTHON_CORNER( dimension )                                             \
    const auto name##dimension = "Corner" + std::to_string( dimension ) + "D"; \
    pybind11::class_< Corner##dimension##D, Component##dimension##D,           \
        pybind11::smart_holder >( module, name##dimension.c_str(),             \
        "Geometric component of a model described by a PointSet mesh" )        \
        .def( "mesh", &Corner##dimension##D::mesh,                             \
            pybind11::return_value_policy::reference_internal,                 \
            "Return the PointSet mesh of the corner; modify it through the "   \
            "mesh builder given by the model builder (corner_mesh_builder)" )  \
        .def( "component_id", &Corner##dimension##D::component_id,             \
            "Return the ComponentID (type and uuid) of the component" )        \
        .def_static( "component_type_static",                                  \
            &Corner##dimension##D::component_type_static,                      \
            "Return the ComponentType of all the Corners, without needing an " \
            "instance" )

namespace geode
{
    void define_corner( pybind11::module& module )
    {
        PYTHON_CORNER( 1 );
        PYTHON_CORNER( 2 );
        PYTHON_CORNER( 3 );
    }
} // namespace geode
