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
            pybind11::dynamic_attr(),
            "Builder of a Wire: the only way to modify it. It also gives "
            "the builders of the component meshes and inherits the methods of "
            "the topology, component and collection builders" )
            .def( pybind11::init< Wire& >(), pybind11::arg( "wire" ),
                pybind11::keep_alive< 1, 2 >(), remember_model(),
                "Build a builder of the Wire, which is kept alive by the "
                "builder" )
            .def( "copy", &WireBuilder::copy, pybind11::arg( "wire" ),
                "Copy the components, relationships, unique vertices and "
                "geometry of wire into the empty Wire, and return the "
                "ModelCopyMapping from the uuids of wire to the new ones; "
                "the name of wire is copied too if it has one; raise an "
                "error if the Wire is not empty" )
            .def( "add_corner",
                static_cast< const uuid& (WireBuilder::*) () >(
                    &WireBuilder::add_corner ),
                "Create a corner with the default mesh implementation, "
                "register it in the model (also for the unique vertices) and "
                "return its uuid" )
            .def( "add_line",
                static_cast< const uuid& (WireBuilder::*) () >(
                    &WireBuilder::add_line ),
                "Create a line with the default mesh implementation, register "
                "it in the model (also for the unique vertices) and return its "
                "uuid" )
            .def( "add_corner",
                static_cast< const uuid& (WireBuilder::*) ( const MeshImpl& ) >(
                    &WireBuilder::add_corner ),
                pybind11::arg( "impl" ),
                "Create a corner whose mesh uses the given implementation, "
                "register it in the model (also for the unique vertices) and "
                "return its uuid" )
            .def( "add_line",
                static_cast< const uuid& (WireBuilder::*) ( const MeshImpl& ) >(
                    &WireBuilder::add_line ),
                pybind11::arg( "impl" ),
                "Create a line whose mesh uses the given implementation, "
                "register it in the model (also for the unique vertices) and "
                "return its uuid" )
            .def( "add_model_boundary",
                static_cast< const uuid& (WireBuilder::*) () >(
                    &WireBuilder::add_model_boundary ),
                "Create a ModelBoundary, register it in the model and return "
                "its uuid" )
            .def( "add_corner_collection",
                static_cast< const uuid& (WireBuilder::*) () >(
                    &WireBuilder::add_corner_collection ),
                "Create a CornerCollection, register it in the model and "
                "return its uuid" )
            .def( "add_line_collection",
                static_cast< const uuid& (WireBuilder::*) () >(
                    &WireBuilder::add_line_collection ),
                "Create a LineCollection, register it in the model and return "
                "its uuid" )
            .def( "remove_corner", &WireBuilder::remove_corner,
                pybind11::arg( "corner" ),
                "Remove the corner from the model with all its relationships "
                "and the identification of its vertices; the unique vertices "
                "left without any component vertex are kept "
                "(delete_isolated_vertices removes them)"
                ". The object passed, and every other Python object of this "
                "Corner or of its mesh (from corner(), corners(), mesh()...), "
                "refer to freed memory afterwards and must not be used: keep "
                "its uuid instead (has_corner)" )
            .def( "remove_line", &WireBuilder::remove_line,
                pybind11::arg( "line" ),
                "Remove the line from the model with all its relationships and "
                "the identification of its vertices; the unique vertices left "
                "without any component vertex are kept "
                "(delete_isolated_vertices removes them)"
                ". The object passed, and every other Python object of this "
                "Line or of its mesh (from line(), lines(), mesh()...), refer "
                "to freed memory afterwards and must not be used: keep its "
                "uuid instead (has_line)" )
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
                "Remove the ModelBoundary and its relationships; its items are "
                "kept"
                ". The object passed, and every other Python object of this "
                "ModelBoundary (from model_boundary(), model_boundaries()...), "
                "refer to freed memory afterwards and must not be used: keep "
                "its uuid instead (has_model_boundary)" )
            .def( "remove_corner_collection",
                &WireBuilder::remove_corner_collection,
                pybind11::arg( "collection" ),
                "Remove the CornerCollection and its relationships; its items "
                "are kept"
                ". The object passed, and every other Python object of this "
                "CornerCollection (from corner_collection(), "
                "corner_collections()...), refer to freed memory afterwards "
                "and must not be used: keep its uuid instead "
                "(has_corner_collection)" )
            .def( "remove_line_collection",
                &WireBuilder::remove_line_collection,
                pybind11::arg( "collection" ),
                "Remove the LineCollection and its relationships; its items "
                "are kept"
                ". The object passed, and every other Python object of this "
                "LineCollection (from line_collection(), "
                "line_collections()...), refer to freed memory afterwards and "
                "must not be used: keep its uuid instead "
                "(has_line_collection)" )
            .def( "add_corner_line_boundary_relationship",
                &WireBuilder::add_corner_line_boundary_relationship,
                pybind11::arg( "corner" ), pybind11::arg( "line" ),
                "Make the Corner a boundary of the Line" )
            .def( "add_corner_line_internal_relationship",
                &WireBuilder::add_corner_line_internal_relationship,
                pybind11::arg( "corner" ), pybind11::arg( "line" ),
                "Make the Corner internal to the Line" )
            .def( "add_corner_in_model_boundary",
                &WireBuilder::add_corner_in_model_boundary,
                pybind11::arg( "corner" ), pybind11::arg( "boundary" ),
                "Add the Corner to the ModelBoundary" )
            .def( "add_corner_in_corner_collection",
                &WireBuilder::add_corner_in_corner_collection,
                pybind11::arg( "corner" ), pybind11::arg( "collection" ),
                "Add the Corner to the CornerCollection" )
            .def( "add_line_in_line_collection",
                &WireBuilder::add_line_in_line_collection,
                pybind11::arg( "line" ), pybind11::arg( "collection" ),
                "Add the Line to the LineCollection" );
    }
} // namespace geode
