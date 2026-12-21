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

#include <geode/geometry/vector.hpp>

#define PYTHON_VECTOR( dimension )                                             \
    const auto name##dimension = "Vector" + std::to_string( dimension ) + "D"; \
    pybind11::class_< Vector##dimension##D, Point##dimension##D >(             \
        module, name##dimension.c_str(), DOC( geode, Vector ) )                \
        .def(                                                                  \
            "__repr__",                                                        \
            []( const Vector##dimension##D& vector ) {                         \
                return python_call_repr(                                       \
                    "Vector" #dimension "D", { coordinates_repr( vector ) } ); \
            },                                                                 \
            "Return an unambiguous description of the vector: its type and "   \
            "its coordinates" )                                                \
        .def( pybind11::init<>(), DOC( geode, Vector, Vector__ ) )             \
        .def( pybind11::init< std::array< double, dimension > >(),             \
            pybind11::arg( "values" ), DOC( geode, Vector, Vector__values ) )  \
        .def( pybind11::init< const Point##dimension##D&,                      \
                  const Point##dimension##D& >(),                              \
            pybind11::arg( "from_point" ), pybind11::arg( "to_point" ),        \
            DOC( geode, Vector, Vector__from_to ) )                            \
        .def( "length", &Vector##dimension##D::length,                         \
            DOC( geode, Vector, length ) )                                     \
        .def( "length2", &Vector##dimension##D::length2,                       \
            DOC( geode, Vector, length2 ) )                                    \
        .def( "normalize", &Vector##dimension##D::normalize,                   \
            DOC( geode, Vector, normalize ) )                                  \
        .def( "dot", &Vector##dimension##D::dot, pybind11::arg( "other" ),     \
            DOC( geode, Vector, dot ) )

namespace geode
{
    void define_vector( pybind11::module& module )
    {
        PYTHON_VECTOR( 1 );
        PYTHON_VECTOR( 2 );
        PYTHON_VECTOR( 3 ).def( "cross", &Vector3D::cross,
            pybind11::arg( "other" ), DOC( geode, Vector, cross ) );
    }
} // namespace geode
