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
                const std::vector< index_t >& corner_vertices ) {
                for( const auto vertex : corner_vertices )
                {
                    check_index( "convert_curve_into_wire", "curve vertex",
                        vertex, curve.nb_vertices() );
                }
                return convert_curve_into_wire( curve, corner_vertices );
            },
            pybind11::arg( "curve" ), pybind11::arg( "corner_vertices" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            "Return a Wire built from a 3D trajectory curve, which must be a "
            "single linear chain (connected, no branching). The abscissa "
            "starts at 0 on the chain end holding the lowest vertex index and "
            "is the cumulated 3D length along the chain. Corners are created "
            "at both chain ends and at the curve vertices listed in "
            "corner_vertices (vertex indices, in any order; duplicates and "
            "chain ends are ignored), and one Line between each pair of "
            "consecutive Corners. The native coordinate of each Corner and "
            "Line vertex is its abscissa and its 3D position is stored in the "
            "active 3D coordinate reference system named \"trajectory\" of "
            "its mesh; the vertex attributes of the curve are copied onto the "
            "Corner and Line meshes. Raise an IndexError if an index is not "
            "a vertex of the curve and an error if the curve is not a linear "
            "chain. A list of integers always selects this overload: to give "
            "whole-number abscissas, use the keyword corner_abscissas" );
        module.def(
            "convert_curve_into_wire",
            []( const EdgedCurve3D& curve,
                const std::vector< double >& corner_abscissas ) {
                return convert_curve_into_wire( curve, corner_abscissas );
            },
            pybind11::arg( "curve" ), pybind11::arg( "corner_abscissas" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            "Same as the overload taking vertex indices, but the Corners are "
            "placed at the given abscissas (a list of floats, in any order; "
            "use "
            "the keyword corner_abscissas to pass whole numbers; "
            "duplicates and chain ends are ignored), inserting a vertex when "
            "no curve vertex lies within the global epsilon. The double "
            "attributes of an inserted vertex are linearly interpolated, the "
            "other attributes take their default value unless flagged "
            "interpolable. Raise an error if the curve is not a linear chain "
            "or if an abscissa is outside [0, chain length]" );
    }
} // namespace geode
