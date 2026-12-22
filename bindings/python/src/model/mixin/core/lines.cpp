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
#include "../../../doc.hpp"
#include "../../../docstrings.hpp"

#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/lines.hpp>

#define PYTHON_LINES( dimension )                                              \
    const auto name##dimension = "Lines" + std::to_string( dimension ) + "D";  \
    pybind11::class_< Lines##dimension##D, pybind11::smart_holder >(           \
        module, name##dimension.c_str(), DOC( Lines ) )                        \
        .def( "nb_lines", &Lines##dimension##D::nb_lines,                      \
            DOC( Lines, nb_lines ) )                                           \
        .def( "has_line", &Lines##dimension##D::has_line,                      \
            pybind11::arg( "id" ), DOC( Lines, has_line ) )                    \
        .def( "line", &Lines##dimension##D::line, pybind11::arg( "id" ),       \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( Lines, line ) )                                               \
        .def(                                                                  \
            "lines",                                                           \
            []( const Lines##dimension##D& self ) {                            \
                std::vector< const Line##dimension##D* > components;           \
                for( const auto& component : self.lines() )                    \
                {                                                              \
                    components.push_back( &component );                        \
                }                                                              \
                return components;                                             \
            },                                                                 \
            pybind11::return_value_policy::reference_internal,                 \
            "Return the list of the Line components of the model" )

namespace geode
{
    void define_lines( pybind11::module& module )
    {
        PYTHON_LINES( 1 );
        PYTHON_LINES( 2 );
        PYTHON_LINES( 3 );
    }
} // namespace geode
