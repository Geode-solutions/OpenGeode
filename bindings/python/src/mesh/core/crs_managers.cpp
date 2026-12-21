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
#include "../../doc.hpp"
#include "../../docstrings.hpp"
#include "../index_check.hpp"

#include <geode/geometry/point.hpp>

#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/coordinate_reference_system_managers.hpp>

#define PYTHON_CRS_MANAGERS( dimension )                                       \
    const auto name##dimension = "CoordinateReferenceSystemManagers"           \
                                 + std::to_string( dimension ) + "D";          \
    pybind11::class_< CoordinateReferenceSystemManagers##dimension##D,         \
        pybind11::smart_holder >( module, name##dimension.c_str(),             \
        DOC( geode, CoordinateReferenceSystemManagers ) )                      \
        .def( "coordinate_reference_system_manager1D",                         \
            static_cast< const CoordinateReferenceSystemManager1D& (           \
                CoordinateReferenceSystemManagers##dimension##D::*) ()         \
                    const >(                                                   \
                &CoordinateReferenceSystemManagers##dimension##D::             \
                    coordinate_reference_system_manager1D ),                   \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( geode, CoordinateReferenceSystemManagers,                     \
                coordinate_reference_system_manager1D ) )                      \
        .def( "coordinate_reference_system_manager2D",                         \
            static_cast< const CoordinateReferenceSystemManager2D& (           \
                CoordinateReferenceSystemManagers##dimension##D::*) ()         \
                    const >(                                                   \
                &CoordinateReferenceSystemManagers##dimension##D::             \
                    coordinate_reference_system_manager2D ),                   \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( geode, CoordinateReferenceSystemManagers,                     \
                coordinate_reference_system_manager2D ) )                      \
        .def( "coordinate_reference_system_manager3D",                         \
            static_cast< const CoordinateReferenceSystemManager3D& (           \
                CoordinateReferenceSystemManagers##dimension##D::*) ()         \
                    const >(                                                   \
                &CoordinateReferenceSystemManagers##dimension##D::             \
                    coordinate_reference_system_manager3D ),                   \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( geode, CoordinateReferenceSystemManagers,                     \
                coordinate_reference_system_manager3D ) )                      \
        .def( "main_coordinate_reference_system_manager",                      \
            static_cast<                                                       \
                const CoordinateReferenceSystemManager##dimension##D& (        \
                    CoordinateReferenceSystemManagers##dimension##D::*) ()     \
                    const >(                                                   \
                &CoordinateReferenceSystemManagers##dimension##D::             \
                    main_coordinate_reference_system_manager ),                \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( geode, CoordinateReferenceSystemManagers,                     \
                main_coordinate_reference_system_manager ) )                   \
        .def(                                                                  \
            "point",                                                           \
            []( const CoordinateReferenceSystemManagers##dimension##D&         \
                    managers,                                                  \
                index_t vertex_id ) {                                          \
                check_crs_point( "point",                                      \
                    managers.main_coordinate_reference_system_manager()        \
                        .active_coordinate_reference_system(),                 \
                    vertex_id );                                               \
                return managers.point( vertex_id );                            \
            },                                                                 \
            "Return the coordinates of a vertex in the active coordinate "     \
            "reference system of the main manager. Raise IndexError if the "   \
            "vertex is out of range for a coordinate reference system "        \
            "storing one point per vertex",                                    \
            pybind11::arg( "vertex_id" ) )

namespace geode
{
    void define_crs_managers( pybind11::module& module )
    {
        PYTHON_CRS_MANAGERS( 1 );
        PYTHON_CRS_MANAGERS( 2 );
        PYTHON_CRS_MANAGERS( 3 );
    }
} // namespace geode
