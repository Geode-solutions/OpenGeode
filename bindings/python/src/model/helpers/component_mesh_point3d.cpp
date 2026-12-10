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

#include <geode/geometry/point.hpp>

#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/core/surface_mesh.hpp>

#include <geode/model/helpers/component_mesh_point3d.hpp>
#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/surface.hpp>

namespace
{
    constexpr auto COMPONENT_MESH_VERTEX_POINT3D_DOC =
        "Return the 3D point (Point3D) of a vertex of the mesh of a "
        "component: a Corner1D or Line1D (Wire), or a Corner2D, Line2D or "
        "Surface2D (Section). The point is read in the active 3D coordinate "
        "reference system of the mesh, created as COMPONENT_MESH_3D_CRS_NAME "
        "by convert_curve_into_wire and copied from the surface by "
        "convert_surface_into_section. Raise an IndexError if the vertex is "
        "not a vertex of the component mesh, a TypeError if it is negative or "
        "does not fit an unsigned 32-bit index, and an OpenGeodeDataError if "
        "the mesh has no active 3D coordinate "
        "reference system";

    template < typename Component >
    void define_component_overload(
        pybind11::module& module, const char* component_name )
    {
        module.def(
            "component_mesh_vertex_point3D",
            []( const Component& component, geode::index_t vertex ) {
                geode::check_index( "component_mesh_vertex_point3D", "vertex",
                    vertex, component.mesh().nb_vertices() );
                return geode::component_mesh_vertex_point3d(
                    component, vertex );
            },
            pybind11::arg( component_name ), pybind11::arg( "vertex" ),
            COMPONENT_MESH_VERTEX_POINT3D_DOC );
    }
} // namespace

namespace geode
{
    void define_component_mesh_point3d( pybind11::module& module )
    {
        module.attr( "COMPONENT_MESH_3D_CRS_NAME" ) =
            std::string{ COMPONENT_MESH_3D_CRS_NAME };
        define_component_overload< Corner1D >( module, "corner" );
        define_component_overload< Line1D >( module, "line" );
        define_component_overload< Corner2D >( module, "corner" );
        define_component_overload< Line2D >( module, "line" );
        define_component_overload< Surface2D >( module, "surface" );
    }
} // namespace geode
