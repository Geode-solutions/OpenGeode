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

#include <geode/geometry/coordinate_system.hpp>

#define PYTHON_COORDINATE_SYSTEM( dimension )                                  \
    const auto name##dimension =                                               \
        "CoordinateSystem" + std::to_string( dimension ) + "D";                \
    define_string_representation(                                              \
        pybind11::class_< CoordinateSystem##dimension##D,                      \
            pybind11::smart_holder >(                                          \
            module, name##dimension.c_str(), DOC( geode, CoordinateSystem ) ), \
        []( const CoordinateSystem##dimension##D& system ) {                   \
            std::array< Vector< dimension >, dimension > directions;           \
            for( const auto i : LRange{ dimension } )                          \
            {                                                                  \
                directions[i] = system.direction( i );                         \
            }                                                                  \
            return python_call_repr( "CoordinateSystem" #dimension "D",        \
                { "directions=" + python_repr( directions ),                   \
                    "origin=" + python_repr( system.origin() ) } );            \
        } )                                                                    \
        .def( pybind11::init<>(),                                              \
            DOC( geode, CoordinateSystem, CoordinateSystem__ ) )               \
        .def( pybind11::init< std::array< Vector< dimension >, dimension >,    \
                  Point< dimension > >(),                                      \
            pybind11::arg( "directions" ), pybind11::arg( "origin" ),          \
            DOC( geode, CoordinateSystem,                                      \
                CoordinateSystem__directions_origin ) " Raise an error if "    \
                                                      "the directions are "    \
                                                      "colinear" )             \
        .def( pybind11::init< Point< dimension >,                              \
                  const std::array< Point< dimension >, dimension >& >(),      \
            pybind11::arg( "origin" ), pybind11::arg( "other_points" ),        \
            DOC( geode, CoordinateSystem,                                      \
                CoordinateSystem__origin_other_points ) " Raise an error if "  \
                                                        "the axes are "        \
                                                        "colinear" )           \
        .def( "origin", &CoordinateSystem##dimension##D::origin,               \
            DOC( geode, CoordinateSystem, origin ) )                           \
        .def( "set_origin", &CoordinateSystem##dimension##D::set_origin,       \
            pybind11::arg( "origin" ),                                         \
            DOC( geode, CoordinateSystem, set_origin ) )                       \
        .def( "coordinates", &CoordinateSystem##dimension##D::coordinates,     \
            pybind11::arg( "global_coordinates" ),                             \
            DOC( geode, CoordinateSystem, coordinates ) )                      \
        .def( "global_coordinates",                                            \
            &CoordinateSystem##dimension##D::global_coordinates,               \
            pybind11::arg( "coordinates" ),                                    \
            DOC( geode, CoordinateSystem, global_coordinates ) )

namespace geode
{
    void define_coordinate_system( pybind11::module& module )
    {
        PYTHON_COORDINATE_SYSTEM( 1 );
        PYTHON_COORDINATE_SYSTEM( 2 );
        PYTHON_COORDINATE_SYSTEM( 3 );
    }
} // namespace geode
