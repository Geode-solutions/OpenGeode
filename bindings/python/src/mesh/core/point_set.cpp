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

#include "../../common.hpp"
#include "../index_check.hpp"

#include <geode/geometry/bounding_box.hpp>
#include <geode/geometry/point.hpp>

#include <geode/mesh/core/point_set.hpp>

#define PYTHON_POINT_SET( dimension )                                          \
    const auto name##dimension =                                               \
        "PointSet" + std::to_string( dimension ) + "D";                        \
    pybind11::class_< PointSet##dimension##D, VertexSet,                       \
        CoordinateReferenceSystemManagers##dimension##D,                       \
        pybind11::smart_holder >( module, name##dimension.c_str(),             \
        "Set of points: vertices that have coordinates" )                      \
        .def_static( "create",                                                 \
            static_cast< std::unique_ptr< PointSet##dimension##D > ( * )() >(  \
                &PointSet##dimension##D::create ),                             \
            "Create an empty point set with the default data structure" )      \
        .def( "point",                                                         \
            geode::checked_as< PointSet##dimension##D >( "point",              \
                &CoordinateReferenceSystemManagers< dimension >::point,        \
                geode::VertexCheck{} ),                                        \
            "Return the coordinates of a vertex in the active coordinate "     \
            "reference system",                                                \
            pybind11::arg( "vertex_id" ) )                                     \
        .def( "clone", &PointSet##dimension##D::clone,                         \
            "Return a copy of the point set, with the same data structure, "   \
            "name and identifier" )                                            \
        .def( "bounding_box", &PointSet##dimension##D::bounding_box,           \
            "Return the bounding box of the vertices of the point set" )

namespace geode
{
    void define_point_set( pybind11::module& module )
    {
        PYTHON_POINT_SET( 1 );
        PYTHON_POINT_SET( 2 );
        PYTHON_POINT_SET( 3 );
    }
} // namespace geode
