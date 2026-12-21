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

#include <geode/mesh/core/polygonal_surface.hpp>
#include <geode/mesh/core/triangulated_surface.hpp>

#include <geode/model/mixin/core/surface.hpp>

#define PYTHON_SURFACE( dimension )                                            \
    const auto name##dimension =                                               \
        "Surface" + std::to_string( dimension ) + "D";                         \
    pybind11::class_< Surface##dimension##D, Component##dimension##D,          \
        pybind11::smart_holder >(                                              \
        module, name##dimension.c_str(), DOC( geode, Surface ) )               \
        .def( "mesh",                                                          \
            &Surface##dimension##D::mesh< SurfaceMesh##dimension##D >,         \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( geode, Surface,                                               \
                mesh ) "\n\nThe mesh is returned as its concrete type (e.g. "  \
                       "PolygonalSurface" #dimension                           \
                       "D or TriangulatedSurface" #dimension                   \
                       "D, SurfaceMesh subclasses)" )                          \
        .def( "polygonal_mesh",                                                \
            &Surface##dimension##D::mesh< PolygonalSurface##dimension##D >,    \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( geode, Surface,                                               \
                mesh ) "\n\nThe mesh is returned as a PolygonalSurface; "      \
                       "raise a RuntimeError (bad cast) if the mesh is of "    \
                       "another type" )                                        \
        .def( "triangulated_mesh",                                             \
            &Surface##dimension##D::mesh< TriangulatedSurface##dimension##D >, \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( geode, Surface,                                               \
                mesh ) "\n\nThe mesh is returned as a TriangulatedSurface; "   \
                       "raise a RuntimeError (bad cast) if the mesh is of "    \
                       "another type" )                                        \
        .def( "component_id", &Surface##dimension##D::component_id,            \
            DOC( geode, Component, component_id ) )                            \
        .def_static( "component_type_static",                                  \
            &Surface##dimension##D::component_type_static,                     \
            DOC( geode, Surface, component_type_static ) )

namespace geode
{
    void define_surface( pybind11::module& module )
    {
        PYTHON_SURFACE( 2 );
        PYTHON_SURFACE( 3 );
    }
} // namespace geode
