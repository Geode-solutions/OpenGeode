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

#include <geode/geometry/basic_objects/infinite_line.hpp>
#include <geode/geometry/basic_objects/segment.hpp>
#include <geode/geometry/bounding_box.hpp>
#include <geode/geometry/point.hpp>

#define PYTHON_BOUNDING_BOX( dimension )                                       \
    const auto name##dimension =                                               \
        "BoundingBox" + std::to_string( dimension ) + "D";                     \
    define_string_representation(                                              \
        pybind11::class_< BoundingBox##dimension##D >(                         \
            module, name##dimension.c_str(), DOC( geode, BoundingBox ) ),      \
        []( const BoundingBox##dimension##D& box ) {                           \
            return python_call_repr( "BoundingBox" #dimension "D",             \
                { "min=" + python_repr( box.min() ),                           \
                    "max=" + python_repr( box.max() ) } );                     \
        } )                                                                    \
        .def( pybind11::init<>(), DOC( geode, BoundingBox, BoundingBox ) )     \
        .def( "add_box", &BoundingBox##dimension##D::add_box,                  \
            pybind11::arg( "box" ), DOC( geode, BoundingBox, add_box ) )       \
        .def( "add_point", &BoundingBox##dimension##D::add_point,              \
            pybind11::arg( "point" ), DOC( geode, BoundingBox, add_point ) )   \
        .def( "extends", &BoundingBox##dimension##D::extends,                  \
            pybind11::arg( "length" ), DOC( geode, BoundingBox, extends ) )    \
        .def( "contains_point",                                                \
            static_cast< bool ( BoundingBox##dimension##D::* )(                \
                const Point< dimension >& ) const >(                           \
                &BoundingBox##dimension##D::contains ),                        \
            pybind11::arg( "point" ),                                          \
            DOC( geode, BoundingBox, contains__point ) )                       \
        .def( "contains_bbox",                                                 \
            static_cast< bool ( BoundingBox##dimension##D::* )(                \
                const BoundingBox< dimension >& ) const >(                     \
                &BoundingBox##dimension##D::contains ),                        \
            pybind11::arg( "bbox" ),                                           \
            DOC( geode, BoundingBox, contains__bbox ) )                        \
        .def( "intersects_bounding_box",                                       \
            static_cast< bool ( BoundingBox##dimension##D::* )(                \
                const BoundingBox< dimension >& ) const >(                     \
                &BoundingBox##dimension##D::intersects ),                      \
            pybind11::arg( "bbox" ),                                           \
            DOC( geode, BoundingBox, intersects__bbox ) )                      \
        .def( "signed_distance", &BoundingBox##dimension##D::signed_distance,  \
            pybind11::arg( "point" ),                                          \
            DOC( geode, BoundingBox, signed_distance ) )                       \
        .def( "min", &BoundingBox##dimension##D::min,                          \
            DOC( geode, BoundingBox, min ) )                                   \
        .def( "max", &BoundingBox##dimension##D::max,                          \
            DOC( geode, BoundingBox, max ) )                                   \
        .def( "center", &BoundingBox##dimension##D::center,                    \
            DOC( geode, BoundingBox, center ) )                                \
        .def( "diagonal", &BoundingBox##dimension##D::diagonal,                \
            DOC( geode, BoundingBox, diagonal ) )                              \
        .def( "smallest_length", &BoundingBox##dimension##D::smallest_length,  \
            DOC( geode, BoundingBox, smallest_length ) )                       \
        .def( "largest_length", &BoundingBox##dimension##D::largest_length,    \
            DOC( geode, BoundingBox, largest_length ) )                        \
        .def( "n_volume", &BoundingBox##dimension##D::n_volume,                \
            DOC( geode, BoundingBox, n_volume ) )

namespace geode
{
    void define_bounding_box( pybind11::module& module )
    {
        PYTHON_BOUNDING_BOX( 1 );
        PYTHON_BOUNDING_BOX( 2 );
        PYTHON_BOUNDING_BOX( 3 );
    }
} // namespace geode
