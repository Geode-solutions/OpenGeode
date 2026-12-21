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
#include "../../model_vertex_check.hpp"

#include <geode/mesh/core/mesh_id.hpp>

#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/corner_collection.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/line_collection.hpp>
#include <geode/model/mixin/core/model_boundary.hpp>
#include <geode/model/representation/builder/wire_builder.hpp>
#include <geode/model/representation/core/wire.hpp>

namespace geode
{
    void define_wire_builder( pybind11::module& module )
    {
        pybind11::class_< WireBuilder, TopologyBuilder, CornersBuilder1D,
            LinesBuilder1D, ModelBoundariesBuilder1D,
            CornerCollectionsBuilder1D, LineCollectionsBuilder1D,
            IdentifierBuilder >( module, "WireBuilder",
            pybind11::dynamic_attr(), DOC( geode, WireBuilder ) )
            .def( pybind11::init< Wire& >(), pybind11::arg( "wire" ),
                pybind11::keep_alive< 1, 2 >(), remember_model(),
                DOC( geode, WireBuilder,
                    WireBuilder ) ", which is kept alive by the builder" )
            .def( "copy", &WireBuilder::copy, pybind11::arg( "wire" ),
                DOC( geode, WireBuilder, copy ) )
            .def( "add_corner",
                static_cast< const uuid& (WireBuilder::*) () >(
                    &WireBuilder::add_corner ),
                DOC( geode, WireBuilder, add_corner__ ) )
            .def( "add_line",
                static_cast< const uuid& (WireBuilder::*) () >(
                    &WireBuilder::add_line ),
                DOC( geode, WireBuilder, add_line__ ) )
            .def( "add_corner",
                static_cast< const uuid& (WireBuilder::*) ( const MeshImpl& ) >(
                    &WireBuilder::add_corner ),
                pybind11::arg( "impl" ),
                DOC( geode, WireBuilder, add_corner__impl ) )
            .def( "add_line",
                static_cast< const uuid& (WireBuilder::*) ( const MeshImpl& ) >(
                    &WireBuilder::add_line ),
                pybind11::arg( "impl" ),
                DOC( geode, WireBuilder, add_line__impl ) )
            .def( "add_model_boundary",
                static_cast< const uuid& (WireBuilder::*) () >(
                    &WireBuilder::add_model_boundary ),
                DOC( geode, WireBuilder, add_model_boundary ) )
            .def( "add_corner_collection",
                static_cast< const uuid& (WireBuilder::*) () >(
                    &WireBuilder::add_corner_collection ),
                DOC( geode, WireBuilder, add_corner_collection ) )
            .def( "add_line_collection",
                static_cast< const uuid& (WireBuilder::*) () >(
                    &WireBuilder::add_line_collection ),
                DOC( geode, WireBuilder, add_line_collection ) )
            .def( "remove_corner", &WireBuilder::remove_corner,
                pybind11::arg( "corner" ),
                DOC( geode, WireBuilder,
                    remove_corner ) ". The object passed, and every other "
                                    "Python object of this Corner or of its "
                                    "mesh (from corner(), corners(), "
                                    "mesh()...), refer to freed memory "
                                    "afterwards and must not be used: keep its "
                                    "uuid instead (has_corner)" )
            .def( "remove_line", &WireBuilder::remove_line,
                pybind11::arg( "line" ),
                DOC( geode, WireBuilder,
                    remove_line ) ". The object passed, and every other Python "
                                  "object of this Line or of its mesh (from "
                                  "line(), lines(), mesh()...), refer to freed "
                                  "memory afterwards and must not be used: "
                                  "keep its uuid instead (has_line)" )
            .def(
                "remove_corners",
                []( WireBuilder& builder, const std::vector< uuid >& ids ) {
                    builder.remove_corners( ids );
                },
                pybind11::arg( "ids" ),
                "Remove the Corners of the given uuids, as remove_corner does "
                "for "
                "each one, without needing their Python objects (a repeated "
                "uuid is removed once). Raise an error, before removing "
                "anything, if the model has no Corner with one of the uuids"
                ". The Python objects of the removed Corners and of their "
                "meshes (from corner(), corners(), mesh()...) refer to freed "
                "memory afterwards and must not be used" )
            .def(
                "remove_lines",
                []( WireBuilder& builder, const std::vector< uuid >& ids ) {
                    builder.remove_lines( ids );
                },
                pybind11::arg( "ids" ),
                "Remove the Lines of the given uuids, as remove_line does for "
                "each one, without needing their Python objects (a repeated "
                "uuid is removed once). Raise an error, before removing "
                "anything, if the model has no Line with one of the uuids"
                ". The Python objects of the removed Lines and of their meshes "
                "(from line(), lines(), mesh()...) refer to freed memory "
                "afterwards and must not be used" )
            .def( "remove_model_boundary", &WireBuilder::remove_model_boundary,
                pybind11::arg( "boundary" ),
                DOC( geode, WireBuilder,
                    remove_model_boundary ) ". The object passed, and every "
                                            "other Python object of this "
                                            "ModelBoundary (from "
                                            "model_boundary(), "
                                            "model_boundaries()...), refer to "
                                            "freed memory afterwards and must "
                                            "not be used: keep its uuid "
                                            "instead (has_model_boundary)" )
            .def( "remove_corner_collection",
                &WireBuilder::remove_corner_collection,
                pybind11::arg( "collection" ),
                DOC( geode, WireBuilder,
                    remove_corner_collection ) ". The object passed, and every "
                                               "other Python object of this "
                                               "CornerCollection (from "
                                               "corner_collection(), "
                                               "corner_collections()...), "
                                               "refer to freed memory "
                                               "afterwards and must not be "
                                               "used: keep its uuid instead "
                                               "(has_corner_collection)" )
            .def( "remove_line_collection",
                &WireBuilder::remove_line_collection,
                pybind11::arg( "collection" ),
                DOC( geode, WireBuilder,
                    remove_line_collection ) ". The object passed, and every "
                                             "other Python object of this "
                                             "LineCollection (from "
                                             "line_collection(), "
                                             "line_collections()...), refer to "
                                             "freed memory afterwards and must "
                                             "not be used: keep its uuid "
                                             "instead (has_line_collection)" )
            .def( "add_corner_line_boundary_relationship",
                &WireBuilder::add_corner_line_boundary_relationship,
                pybind11::arg( "corner" ), pybind11::arg( "line" ),
                DOC( geode, WireBuilder,
                    add_corner_line_boundary_relationship ) )
            .def( "add_corner_line_internal_relationship",
                &WireBuilder::add_corner_line_internal_relationship,
                pybind11::arg( "corner" ), pybind11::arg( "line" ),
                DOC( geode, WireBuilder,
                    add_corner_line_internal_relationship ) )
            .def( "add_corner_in_model_boundary",
                &WireBuilder::add_corner_in_model_boundary,
                pybind11::arg( "corner" ), pybind11::arg( "boundary" ),
                DOC( geode, WireBuilder, add_corner_in_model_boundary ) )
            .def( "add_corner_in_corner_collection",
                &WireBuilder::add_corner_in_corner_collection,
                pybind11::arg( "corner" ), pybind11::arg( "collection" ),
                DOC( geode, WireBuilder, add_corner_in_corner_collection ) )
            .def( "add_line_in_line_collection",
                &WireBuilder::add_line_in_line_collection,
                pybind11::arg( "line" ), pybind11::arg( "collection" ),
                DOC( geode, WireBuilder, add_line_in_line_collection ) );
    }
} // namespace geode
