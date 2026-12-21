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

#include <geode/model/mixin/core/block.hpp>
#include <geode/model/mixin/core/block_collection.hpp>
#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/corner_collection.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/line_collection.hpp>
#include <geode/model/mixin/core/model_boundary.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/mixin/core/surface_collection.hpp>
#include <geode/model/representation/builder/brep_builder.hpp>
#include <geode/model/representation/core/brep.hpp>

namespace geode
{
    void define_brep_builder( pybind11::module& module )
    {
        pybind11::class_< BRepBuilder, TopologyBuilder, CornersBuilder3D,
            LinesBuilder3D, SurfacesBuilder3D, BlocksBuilder3D,
            ModelBoundariesBuilder3D, CornerCollectionsBuilder3D,
            LineCollectionsBuilder3D, SurfaceCollectionsBuilder3D,
            BlockCollectionsBuilder3D, PhysicalPropertiesBuilder,
            IdentifierBuilder >( module, "BRepBuilder",
            pybind11::dynamic_attr(), DOC( geode, BRepBuilder ) )
            .def( pybind11::init< BRep& >(), pybind11::arg( "brep" ),
                pybind11::keep_alive< 1, 2 >(), remember_model(),
                DOC( geode, BRepBuilder,
                    BRepBuilder ) ", which is kept alive by the builder" )
            .def( "copy", &BRepBuilder::copy, pybind11::arg( "brep" ),
                DOC( geode, BRepBuilder, copy ) )
            .def( "add_corner",
                static_cast< const uuid& (BRepBuilder::*) () >(
                    &BRepBuilder::add_corner ),
                DOC( geode, BRepBuilder, add_corner__ ) )
            .def( "add_line",
                static_cast< const uuid& (BRepBuilder::*) () >(
                    &BRepBuilder::add_line ),
                DOC( geode, BRepBuilder, add_line__ ) )
            .def( "add_surface",
                static_cast< const uuid& (BRepBuilder::*) () >(
                    &BRepBuilder::add_surface ),
                DOC( geode, BRepBuilder, add_surface__ ) )
            .def( "add_block",
                static_cast< const uuid& (BRepBuilder::*) () >(
                    &BRepBuilder::add_block ),
                DOC( geode, BRepBuilder, add_block__ ) )
            .def( "add_corner",
                static_cast< const uuid& (BRepBuilder::*) ( const MeshImpl& ) >(
                    &BRepBuilder::add_corner ),
                pybind11::arg( "impl" ),
                DOC( geode, BRepBuilder, add_corner__impl ) )
            .def( "add_line",
                static_cast< const uuid& (BRepBuilder::*) ( const MeshImpl& ) >(
                    &BRepBuilder::add_line ),
                pybind11::arg( "impl" ),
                DOC( geode, BRepBuilder, add_line__impl ) )
            .def( "add_surface",
                static_cast< const uuid& (BRepBuilder::*) ( const MeshImpl& ) >(
                    &BRepBuilder::add_surface ),
                pybind11::arg( "impl" ),
                DOC( geode, BRepBuilder, add_surface__impl ) )
            .def( "add_block",
                static_cast< const uuid& (BRepBuilder::*) ( const MeshImpl& ) >(
                    &BRepBuilder::add_block ),
                pybind11::arg( "impl" ),
                DOC( geode, BRepBuilder, add_block__impl ) )
            .def( "add_model_boundary",
                static_cast< const uuid& (BRepBuilder::*) () >(
                    &BRepBuilder::add_model_boundary ),
                DOC( geode, BRepBuilder, add_model_boundary ) )
            .def( "add_corner_collection",
                static_cast< const uuid& (BRepBuilder::*) () >(
                    &BRepBuilder::add_corner_collection ),
                DOC( geode, BRepBuilder, add_corner_collection ) )
            .def( "add_line_collection",
                static_cast< const uuid& (BRepBuilder::*) () >(
                    &BRepBuilder::add_line_collection ),
                DOC( geode, BRepBuilder, add_line_collection ) )
            .def( "add_surface_collection",
                static_cast< const uuid& (BRepBuilder::*) () >(
                    &BRepBuilder::add_surface_collection ),
                DOC( geode, BRepBuilder, add_surface_collection ) )
            .def( "add_block_collection",
                static_cast< const uuid& (BRepBuilder::*) () >(
                    &BRepBuilder::add_block_collection ),
                DOC( geode, BRepBuilder, add_block_collection ) )
            .def( "remove_corner", &BRepBuilder::remove_corner,
                pybind11::arg( "corner" ),
                DOC( geode, BRepBuilder,
                    remove_corner ) ". The object passed, and every other "
                                    "Python object of this Corner or of its "
                                    "mesh (from corner(), corners(), "
                                    "mesh()...), refer to freed memory "
                                    "afterwards and must not be used: keep its "
                                    "uuid instead (has_corner)" )
            .def( "remove_line", &BRepBuilder::remove_line,
                pybind11::arg( "line" ),
                DOC( geode, BRepBuilder,
                    remove_line ) ". The object passed, and every other Python "
                                  "object of this Line or of its mesh (from "
                                  "line(), lines(), mesh()...), refer to freed "
                                  "memory afterwards and must not be used: "
                                  "keep its uuid instead (has_line)" )
            .def( "remove_surface", &BRepBuilder::remove_surface,
                pybind11::arg( "surface" ),
                DOC( geode, BRepBuilder,
                    remove_surface ) ". The object passed, and every other "
                                     "Python object of this Surface or of its "
                                     "mesh (from surface(), surfaces(), "
                                     "mesh()...), refer to freed memory "
                                     "afterwards and must not be used: keep "
                                     "its uuid instead (has_surface)" )
            .def( "remove_block", &BRepBuilder::remove_block,
                pybind11::arg( "block" ),
                DOC( geode, BRepBuilder,
                    remove_block ) ". The object passed, and every other "
                                   "Python object of this Block or of its mesh "
                                   "(from block(), blocks(), mesh()...), refer "
                                   "to freed memory afterwards and must not be "
                                   "used: keep its uuid instead (has_block)" )
            .def(
                "remove_corners",
                []( BRepBuilder& builder, const std::vector< uuid >& ids ) {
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
                []( BRepBuilder& builder, const std::vector< uuid >& ids ) {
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
            .def(
                "remove_surfaces",
                []( BRepBuilder& builder, const std::vector< uuid >& ids ) {
                    builder.remove_surfaces( ids );
                },
                pybind11::arg( "ids" ),
                "Remove the Surfaces of the given uuids, as remove_surface "
                "does for "
                "each one, without needing their Python objects (a repeated "
                "uuid is removed once). Raise an error, before removing "
                "anything, if the model has no Surface with one of the uuids"
                ". The Python objects of the removed Surfaces and of their "
                "meshes (from surface(), surfaces(), mesh()...) refer to freed "
                "memory afterwards and must not be used" )
            .def(
                "remove_blocks",
                []( BRepBuilder& builder, const std::vector< uuid >& ids ) {
                    builder.remove_blocks( ids );
                },
                pybind11::arg( "ids" ),
                "Remove the Blocks of the given uuids, as remove_block does "
                "for "
                "each one, without needing their Python objects (a repeated "
                "uuid is removed once). Raise an error, before removing "
                "anything, if the model has no Block with one of the uuids"
                ". The Python objects of the removed Blocks and of their "
                "meshes (from block(), blocks(), mesh()...) refer to freed "
                "memory afterwards and must not be used" )
            .def( "remove_model_boundary", &BRepBuilder::remove_model_boundary,
                pybind11::arg( "boundary" ),
                DOC( geode, BRepBuilder,
                    remove_model_boundary ) ". The object passed, and every "
                                            "other Python object of this "
                                            "ModelBoundary (from "
                                            "model_boundary(), "
                                            "model_boundaries()...), refer to "
                                            "freed memory afterwards and must "
                                            "not be used: keep its uuid "
                                            "instead (has_model_boundary)" )
            .def( "remove_corner_collection",
                &BRepBuilder::remove_corner_collection,
                pybind11::arg( "collection" ),
                DOC( geode, BRepBuilder,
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
                &BRepBuilder::remove_line_collection,
                pybind11::arg( "collection" ),
                DOC( geode, BRepBuilder,
                    remove_line_collection ) ". The object passed, and every "
                                             "other Python object of this "
                                             "LineCollection (from "
                                             "line_collection(), "
                                             "line_collections()...), refer to "
                                             "freed memory afterwards and must "
                                             "not be used: keep its uuid "
                                             "instead (has_line_collection)" )
            .def( "remove_surface_collection",
                &BRepBuilder::remove_surface_collection,
                pybind11::arg( "collection" ),
                DOC( geode, BRepBuilder,
                    remove_surface_collection ) ". The object passed, and "
                                                "every other Python object of "
                                                "this SurfaceCollection (from "
                                                "surface_collection(), "
                                                "surface_collections()...), "
                                                "refer to freed memory "
                                                "afterwards and must not be "
                                                "used: keep its uuid instead "
                                                "(has_surface_collection)" )
            .def( "remove_block_collection",
                &BRepBuilder::remove_block_collection,
                pybind11::arg( "collection" ),
                DOC( geode, BRepBuilder,
                    remove_block_collection ) ". The object passed, and every "
                                              "other Python object of this "
                                              "BlockCollection (from "
                                              "block_collection(), "
                                              "block_collections()...), refer "
                                              "to freed memory afterwards and "
                                              "must not be used: keep its uuid "
                                              "instead (has_block_collection)" )
            .def( "add_corner_line_boundary_relationship",
                &BRepBuilder::add_corner_line_boundary_relationship,
                pybind11::arg( "corner" ), pybind11::arg( "line" ),
                DOC( geode, BRepBuilder,
                    add_corner_line_boundary_relationship ) )
            .def( "add_line_surface_boundary_relationship",
                &BRepBuilder::add_line_surface_boundary_relationship,
                pybind11::arg( "line" ), pybind11::arg( "surface" ),
                DOC( geode, BRepBuilder,
                    add_line_surface_boundary_relationship ) )
            .def( "add_surface_block_boundary_relationship",
                &BRepBuilder::add_surface_block_boundary_relationship,
                pybind11::arg( "surface" ), pybind11::arg( "block" ),
                DOC( geode, BRepBuilder,
                    add_surface_block_boundary_relationship ) )
            .def( "add_corner_line_internal_relationship",
                &BRepBuilder::add_corner_line_internal_relationship,
                pybind11::arg( "corner" ), pybind11::arg( "line" ),
                DOC( geode, BRepBuilder,
                    add_corner_line_internal_relationship ) )
            .def( "add_corner_surface_internal_relationship",
                &BRepBuilder::add_corner_surface_internal_relationship,
                pybind11::arg( "corner" ), pybind11::arg( "surface" ),
                DOC( geode, BRepBuilder,
                    add_corner_surface_internal_relationship ) )
            .def( "add_line_surface_internal_relationship",
                &BRepBuilder::add_line_surface_internal_relationship,
                pybind11::arg( "line" ), pybind11::arg( "surface" ),
                DOC( geode, BRepBuilder,
                    add_line_surface_internal_relationship ) )
            .def( "add_corner_block_internal_relationship",
                &BRepBuilder::add_corner_block_internal_relationship,
                pybind11::arg( "corner" ), pybind11::arg( "block" ),
                DOC( geode, BRepBuilder,
                    add_corner_block_internal_relationship ) )
            .def( "add_line_block_internal_relationship",
                &BRepBuilder::add_line_block_internal_relationship,
                pybind11::arg( "line" ), pybind11::arg( "block" ),
                DOC(
                    geode, BRepBuilder, add_line_block_internal_relationship ) )
            .def( "add_surface_block_internal_relationship",
                &BRepBuilder::add_surface_block_internal_relationship,
                pybind11::arg( "surface" ), pybind11::arg( "block" ),
                DOC( geode, BRepBuilder,
                    add_surface_block_internal_relationship ) )
            .def( "add_surface_in_model_boundary",
                &BRepBuilder::add_surface_in_model_boundary,
                pybind11::arg( "surface" ), pybind11::arg( "boundary" ),
                DOC( geode, BRepBuilder, add_surface_in_model_boundary ) )
            .def( "add_corner_in_corner_collection",
                &BRepBuilder::add_corner_in_corner_collection,
                pybind11::arg( "corner" ), pybind11::arg( "collection" ),
                DOC( geode, BRepBuilder, add_corner_in_corner_collection ) )
            .def( "add_line_in_line_collection",
                &BRepBuilder::add_line_in_line_collection,
                pybind11::arg( "line" ), pybind11::arg( "collection" ),
                DOC( geode, BRepBuilder, add_line_in_line_collection ) )
            .def( "add_surface_in_surface_collection",
                &BRepBuilder::add_surface_in_surface_collection,
                pybind11::arg( "surface" ), pybind11::arg( "collection" ),
                DOC( geode, BRepBuilder, add_surface_in_surface_collection ) )
            .def( "add_block_in_block_collection",
                &BRepBuilder::add_block_in_block_collection,
                pybind11::arg( "block" ), pybind11::arg( "collection" ),
                DOC( geode, BRepBuilder, add_block_in_block_collection ) )
            .def(
                "set_point",
                []( const TypedObject< BRepBuilder >& self,
                    index_t unique_vertex_id, const Point3D& point ) {
                    if( pybind11::hasattr( self, "_model" ) )
                    {
                        check_model_unique_vertex( "set_point",
                            self.attr( "_model" ), unique_vertex_id );
                    }
                    self.cast< BRepBuilder& >().set_point(
                        unique_vertex_id, point );
                },
                pybind11::arg( "unique_vertex_id" ), pybind11::arg( "point" ),
                "Move every component mesh vertex of the unique vertex to the "
                "point (nothing to move if the unique vertex has no component "
                "mesh vertex); raise an IndexError if the unique vertex does "
                "not exist (not checked for a builder of a derived class "
                "that is not built by the BRepBuilder constructor)" );
    }
} // namespace geode
