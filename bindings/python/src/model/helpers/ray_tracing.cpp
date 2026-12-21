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

#include <pybind11/native_enum.h>

#include <geode/model/mixin/core/block.hpp>
#include <geode/model/representation/core/brep.hpp>

#include <geode/model/helpers/ray_tracing.hpp>

namespace geode
{
    void define_model_ray_tracing( pybind11::module& module )
    {
        auto cls_RayTracingResult =
            pybind11::class_< RayTracingResult >(
                module, "RayTracingResult", DOC( geode, RayTracingResult ) )
                .def(
                    "__repr__",
                    []( const RayTracingResult& object ) {
                        return python_call_repr( "RayTracingResult",
                            { "position=RayTracingResult.Position."
                                + pybind11::cast( object.position )
                                    .attr( "name" )
                                    .cast< std::string >() } );
                    },
                    "Return an unambiguous description of the result: its type "
                    "and its position" )
                .def( pybind11::init<>(),
                    "Build a result whose position is outside" )
                .def( "__bool__", &RayTracingResult::operator bool );
        pybind11::native_enum< RayTracingResult::POSITION >(
            cls_RayTracingResult, "Position", "enum.Enum",
            DOC( geode, RayTracingResult, POSITION ) )
            .value( "outside", RayTracingResult::POSITION::outside )
            .value( "inside", RayTracingResult::POSITION::inside )
            .value( "on_border", RayTracingResult::POSITION::on_border )
            .finalize();

        def_readwrite_named( cls_RayTracingResult, "position",
            &RayTracingResult::position,
            DOC( geode, RayTracingResult, position ) );

        pybind11::class_< BRepRayTracing >(
            module, "BRepRayTracing", DOC( geode, BRepRayTracing ) )
            .def( pybind11::init< const BRep& >(), pybind11::arg( "brep" ),
                pybind11::keep_alive< 1, 2 >(),
                DOC( geode, BRepRayTracing,
                    BRepRayTracing ) ", which is kept alive by the object" )
            .def( "is_point_inside_block",
                &BRepRayTracing::is_point_inside_block,
                pybind11::arg( "point" ), pybind11::arg( "block" ),
                pybind11::call_guard< pybind11::gil_scoped_release >(),
                DOC( geode, BRepRayTracing, is_point_inside_block ) )
            .def( "block_containing_point",
                &BRepRayTracing::block_containing_point,
                pybind11::arg( "point" ),
                pybind11::call_guard< pybind11::gil_scoped_release >(),
                DOC( geode, BRepRayTracing, block_containing_point ) );
    }
} // namespace geode