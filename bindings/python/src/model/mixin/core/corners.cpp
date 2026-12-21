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

#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/corners.hpp>

#define PYTHON_CORNERS( dimension )                                            \
    const auto name##dimension =                                               \
        "Corners" + std::to_string( dimension ) + "D";                         \
    pybind11::class_< Corners##dimension##D, pybind11::smart_holder >(         \
        module, name##dimension.c_str(), DOC( geode, Corners ) )               \
        .def( "nb_corners", &Corners##dimension##D::nb_corners,                \
            DOC( geode, Corners, nb_corners ) )                                \
        .def( "has_corner", &Corners##dimension##D::has_corner,                \
            pybind11::arg( "id" ), DOC( geode, Corners, has_corner ) )         \
        .def( "corner", &Corners##dimension##D::corner, pybind11::arg( "id" ), \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( geode, Corners, corner ) )                                    \
        .def(                                                                  \
            "corners",                                                         \
            []( const Corners##dimension##D& self ) {                          \
                std::vector< const Corner##dimension##D* > components;         \
                for( const auto& component : self.corners() )                  \
                {                                                              \
                    components.push_back( &component );                        \
                }                                                              \
                return components;                                             \
            },                                                                 \
            pybind11::return_value_policy::reference_internal,                 \
            "Return the list of the Corner components of the model" )

namespace geode
{
    void define_corners( pybind11::module& module )
    {
        PYTHON_CORNERS( 1 );
        PYTHON_CORNERS( 2 );
        PYTHON_CORNERS( 3 );
    }
} // namespace geode
