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

#include <geode/mesh/core/point_set.hpp>

#include <geode/model/representation/core/brep.hpp>
#include <geode/model/representation/core/external_time_series.hpp>

namespace geode
{
    void define_external_time_series( pybind11::module& module )
    {
        pybind11::class_< ExternalTimeSeries >(
            module, "ExternalTimeSeries", DOC( geode, ExternalTimeSeries ) )
            .def( pybind11::init<>(),
                DOC( geode, ExternalTimeSeries, ExternalTimeSeries ) )
            .def_static( "native_extension_static",
                &ExternalTimeSeries::native_extension_static,
                DOC( geode, ExternalTimeSeries, native_extension_static ) )
            .def( "native_extension", &ExternalTimeSeries::native_extension,
                DOC( geode, ExternalTimeSeries, native_extension ) )
            .def( "set_unique_vertices",
                &ExternalTimeSeries::set_unique_vertices,
                pybind11::arg( "vertices" ),
                DOC( geode, ExternalTimeSeries,
                    set_unique_vertices ) "\n\nThe point set is taken over: do "
                                          "not use it afterwards" )
            .def( "set_cell_barycenters",
                &ExternalTimeSeries::set_cell_barycenters,
                pybind11::arg( "barycenters" ),
                DOC( geode, ExternalTimeSeries,
                    set_cell_barycenters ) "\n\nThe point set is taken over: "
                                           "do not use it afterwards" )
            .def( "apply_to", &ExternalTimeSeries::apply_to,
                pybind11::arg( "model" ),
                DOC( geode, ExternalTimeSeries, apply_to ) );
    }
} // namespace geode
