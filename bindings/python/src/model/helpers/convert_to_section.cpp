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

#include <geode/mesh/core/surface_mesh.hpp>

#include <geode/model/helpers/convert_to_section.hpp>
#include <geode/model/representation/core/section.hpp>

namespace geode
{
    void define_convert_to_section( pybind11::module& module )
    {
        module.def(
            "convert_surface_into_section",
            []( const SurfaceMesh2D& surface,
                const std::vector< int64_t >& corner_vertices ) {
                std::vector< index_t > vertices;
                vertices.reserve( corner_vertices.size() );
                for( const auto vertex : corner_vertices )
                {
                    if( vertex < 0 )
                    {
                        throw pybind11::index_error( absl::StrCat(
                            "[convert_surface_into_section] surface vertex ",
                            vertex, " is negative" ) );
                    }
                    if( vertex
                        >= static_cast< int64_t >( surface.nb_vertices() ) )
                    {
                        throw pybind11::index_error( absl::StrCat(
                            "[convert_surface_into_section] surface vertex ",
                            vertex, " out of range [0, ", surface.nb_vertices(),
                            ")" ) );
                    }
                    vertices.push_back( static_cast< index_t >( vertex ) );
                }
                pybind11::gil_scoped_release release;
                return convert_surface_into_section( surface, vertices );
            },
            pybind11::arg( "surface" ), pybind11::arg( "corner_vertices" ),
            "Return a Section built from a 2D surface mesh (SurfaceMesh2D), "
            "keeping its native 2D coordinates. The surface must have at "
            "least one polygon, be connected (through its vertices), have no "
            "isolated vertex and have manifold edges (each edge shared by at "
            "most two polygons). One Surface is created, holding a copy of "
            "the surface mesh (same mesh type, e.g. triangulated, same vertex "
            "and polygon indices, attributes and coordinate reference "
            "systems). The border edges (edges of one polygon) form closed "
            "loops. Corners are created at the surface vertices listed in "
            "corner_vertices (integer vertex indices on the border, in any "
            "order; duplicates are ignored), at the border vertices with more "
            "than two border edges (pinch points) and, on each loop holding "
            "no Corner yet, at its lowest-index vertex. One Line is created "
            "along the border between each pair of consecutive Corners; a "
            "Line closing on a single Corner has this Corner as boundary once "
            "(its mesh starts and ends on two vertices at the Corner "
            "position). Each Corner is a boundary of its Lines, and each Line "
            "a boundary of the Surface. One unique vertex is created per "
            "surface vertex, with the same index. The Surface mesh is a full "
            "copy of the surface, so it keeps its vertex attributes; they are "
            "also copied onto the Corner and Line meshes, except "
            "the Point attributes storing the coordinate reference systems of "
            "the surface. These coordinate reference systems (e.g. its 3D "
            "ones) are copied onto every component mesh under their names, "
            "keeping the active one of each dimension: the 3D position of a "
            "Section vertex is then read with component_mesh_vertex_point3D. "
            "A surface prepared for a Section should name its 3D coordinate "
            "reference system COMPONENT_MESH_3D_CRS_NAME, as "
            "convert_curve_into_wire does for Wires. No 3D coordinate "
            "reference system is created: a surface without one gives "
            "component meshes without one. Raise an IndexError if a corner "
            "vertex is negative or not a vertex of the surface, a TypeError "
            "if a value is not an integer, and an OpenGeodeDataError if the "
            "surface does not meet the above conditions or if a corner vertex "
            "is not on the border" );
    }
} // namespace geode
