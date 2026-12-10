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

#include <geode/mesh/core/edged_curve.hpp>

#include <geode/model/helpers/convert_to_wire.hpp>
#include <geode/model/representation/core/wire.hpp>

namespace geode
{
    void define_convert_to_wire( pybind11::module& module )
    {
        module.def(
            "convert_curve_into_wire",
            []( const EdgedCurve3D& curve,
                const std::vector< int64_t >& corner_vertices ) {
                std::vector< index_t > vertices;
                vertices.reserve( corner_vertices.size() );
                for( const auto vertex : corner_vertices )
                {
                    if( vertex < 0 )
                    {
                        throw pybind11::index_error( absl::StrCat(
                            "[convert_curve_into_wire] curve vertex ", vertex,
                            " is negative" ) );
                    }
                    if( vertex
                        >= static_cast< int64_t >( curve.nb_vertices() ) )
                    {
                        throw pybind11::index_error( absl::StrCat(
                            "[convert_curve_into_wire] curve vertex ", vertex,
                            " out of range [0, ", curve.nb_vertices(), ")" ) );
                    }
                    vertices.push_back( static_cast< index_t >( vertex ) );
                }
                pybind11::gil_scoped_release release;
                return convert_curve_into_wire( curve, vertices );
            },
            pybind11::arg( "curve" ), pybind11::arg( "corner_vertices" ),
            "Return a Wire built from a 3D trajectory curve, which must be a "
            "single linear chain (connected, no branching). The abscissa "
            "starts at 0 on the chain end holding the lowest vertex index and "
            "is the cumulated 3D length along the chain. Corners are created "
            "at both chain ends and at the curve vertices listed in "
            "corner_vertices (integer vertex indices, in any order; "
            "duplicates and chain ends are ignored), and one Line between "
            "each pair of consecutive Corners. The native coordinate of each "
            "Corner and Line vertex is its abscissa and its 3D position is "
            "stored in the active 3D coordinate reference system named "
            "COMPONENT_MESH_3D_CRS_NAME (\"position_3D\") of its mesh, read "
            "with component_mesh_vertex_point3D; the vertex attributes of the "
            "curve are copied onto the Corner and Line meshes, except the "
            "Point3D attributes storing the 3D coordinate reference systems "
            "of the curve (its coordinates), which are not carried. Every "
            "carried float (double) attribute is flagged interpolable on the "
            "Wire "
            "meshes. Raise an IndexError "
            "if an index is negative or not a vertex of the curve, a "
            "TypeError if a value is not an integer, and an error if the "
            "curve is not a linear chain. To place Corners at abscissas, use "
            "convert_curve_into_wire_at_abscissas" );
        module.def(
            "convert_curve_into_wire_at_abscissas",
            []( const EdgedCurve3D& curve,
                const std::vector< double >& corner_abscissas ) {
                pybind11::gil_scoped_release release;
                return convert_curve_into_wire( curve, corner_abscissas );
            },
            pybind11::arg( "curve" ), pybind11::arg( "corner_abscissas" ),
            "Same as convert_curve_into_wire, but the Corners are placed at "
            "the given abscissas (integers or floats, converted to float, in "
            "any order; duplicates and chain ends are ignored), inserting a "
            "vertex when no curve vertex lies within the global epsilon. The "
            "double attributes of an inserted vertex are linearly "
            "interpolated, the other attributes take their default value "
            "unless flagged interpolable. Raise an error if the curve is not "
            "a linear chain or if an abscissa is outside [0, chain length]" );
        module.def( "wire_trajectory_point", &wire_trajectory_point,
            pybind11::arg( "wire" ), pybind11::arg( "abscissa" ),
            "Return the 3D point (Point3D) of the Wire at the given abscissa "
            "(native 1D coordinate), linearly interpolated in abscissa in the "
            "active 3D coordinate reference system of the Line (or Corner) "
            "holding it, created as COMPONENT_MESH_3D_CRS_NAME by "
            "convert_curve_into_wire. Raise an error if the abscissa is "
            "outside the Wire or if the component holding it has no active 3D "
            "coordinate reference system" );
    }
} // namespace geode
