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
#include "../doc.hpp"
#include "../docstrings.hpp"

#include <geode/geometry/barycentric_coordinates.hpp>
#include <geode/geometry/basic_objects/segment.hpp>
#include <geode/geometry/basic_objects/tetrahedron.hpp>
#include <geode/geometry/basic_objects/triangle.hpp>
#include <geode/geometry/point.hpp>

#define PYTHON_BARYCENTRIC( dimension )                                        \
    const auto triangle_barycentric_coordinates##dimension =                   \
        "triangle_barycentric_coordinates" + std::to_string( dimension )       \
        + "D";                                                                 \
    module.def( triangle_barycentric_coordinates##dimension.c_str(),           \
        &triangle_barycentric_coordinates< dimension >,                        \
        pybind11::arg( "point" ), pybind11::arg( "triangle" ),                 \
        DOC( geode, triangle_barycentric_coordinates ) );                      \
    const auto segment_barycentric_coordinates##dimension =                    \
        "segment_barycentric_coordinates" + std::to_string( dimension ) + "D"; \
    module.def( segment_barycentric_coordinates##dimension.c_str(),            \
        &segment_barycentric_coordinates< dimension >,                         \
        pybind11::arg( "point" ), pybind11::arg( "segment" ),                  \
        DOC( geode, segment_barycentric_coordinates ) )

namespace geode
{
    void define_barycentric( pybind11::module& module )
    {
        PYTHON_BARYCENTRIC( 2 );
        PYTHON_BARYCENTRIC( 3 );
        module.def( "tetrahedron_barycentric_coordinates",
            &tetrahedron_barycentric_coordinates, pybind11::arg( "point" ),
            pybind11::arg( "tetrahedron" ),
            DOC( geode, tetrahedron_barycentric_coordinates ) );
    }
} // namespace geode
