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

#include <geode/mesh/builder/hybrid_solid_builder.hpp>
#include <geode/mesh/core/hybrid_solid.hpp>

#define PYTHON_HYBRID_SOLID_BUILDER( dimension )                               \
    const auto name##dimension =                                               \
        "HybridSolidBuilder" + std::to_string( dimension ) + "D";              \
    pybind11::class_< HybridSolidBuilder##dimension##D,                        \
        SolidMeshBuilder##dimension##D >(                                      \
        module, name##dimension.c_str(), DOC( HybridSolidBuilder ) )           \
        .def_static( "create",                                                 \
            geode::builder_creator(                                            \
                &HybridSolidBuilder##dimension##D::create ),                   \
            pybind11::arg( "mesh" ), pybind11::keep_alive< 0, 1 >(),           \
            DOC( HybridSolidBuilder,                                           \
                create ) "\n\nThe builder keeps the mesh alive" )              \
        .def( "create_tetrahedron",                                            \
            geode::checked_builder< HybridSolidBuilder##dimension##D,          \
                SolidMesh< dimension > >( "create_tetrahedron",                \
                &HybridSolidBuilder##dimension##D::create_tetrahedron,         \
                geode::VertexCheck{} ),                                        \
            DOC( HybridSolidBuilder,                                           \
                create_tetrahedron ) "\n\nRaise IndexError if a vertex is "    \
                                     "not in [0, nb_vertices)",                \
            pybind11::arg( "vertices" ) )                                      \
        .def( "create_hexahedron",                                             \
            geode::checked_builder< HybridSolidBuilder##dimension##D,          \
                SolidMesh< dimension > >( "create_hexahedron",                 \
                &HybridSolidBuilder##dimension##D::create_hexahedron,          \
                geode::VertexCheck{} ),                                        \
            DOC( HybridSolidBuilder,                                           \
                create_hexahedron ) "\n\nRaise IndexError if a vertex is not " \
                                    "in [0, nb_vertices)",                     \
            pybind11::arg( "vertices" ) )                                      \
        .def( "create_prism",                                                  \
            geode::checked_builder< HybridSolidBuilder##dimension##D,          \
                SolidMesh< dimension > >( "create_prism",                      \
                &HybridSolidBuilder##dimension##D::create_prism,               \
                geode::VertexCheck{} ),                                        \
            DOC( HybridSolidBuilder,                                           \
                create_prism ) "\n\nRaise IndexError if a vertex is not in "   \
                               "[0, nb_vertices)",                             \
            pybind11::arg( "vertices" ) )                                      \
        .def( "create_pyramid",                                                \
            geode::checked_builder< HybridSolidBuilder##dimension##D,          \
                SolidMesh< dimension > >( "create_pyramid",                    \
                &HybridSolidBuilder##dimension##D::create_pyramid,             \
                geode::VertexCheck{} ),                                        \
            DOC( HybridSolidBuilder,                                           \
                create_pyramid ) "\n\nRaise IndexError if a vertex is not in " \
                                 "[0, nb_vertices)",                           \
            pybind11::arg( "vertices" ) )

namespace geode
{
    void define_hybrid_solid_builder( pybind11::module& module )
    {
        PYTHON_HYBRID_SOLID_BUILDER( 3 );
    }
} // namespace geode
