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
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/mixin/core/surface_collection.hpp>
#include <geode/model/representation/builder/section_builder.hpp>
#include <geode/model/representation/core/section.hpp>

namespace geode
{
    void define_section_builder( pybind11::module& module )
    {
        pybind11::class_< SectionBuilder, TopologyBuilder, CornersBuilder2D,
            LinesBuilder2D, SurfacesBuilder2D, ModelBoundariesBuilder2D,
            CornerCollectionsBuilder2D, LineCollectionsBuilder2D,
            SurfaceCollectionsBuilder2D, IdentifierBuilder >( module,
            "SectionBuilder", pybind11::dynamic_attr(),
            DOC( geode, SectionBuilder ) )
            .def( pybind11::init< Section& >(), pybind11::arg( "section" ),
                pybind11::keep_alive< 1, 2 >(), remember_model(),
                DOC( geode, SectionBuilder,
                    SectionBuilder ) ", which is kept alive by the builder" )
            .def( "copy", &SectionBuilder::copy, pybind11::arg( "section" ),
                DOC( geode, SectionBuilder, copy ) )
            .def( "add_corner",
                static_cast< const uuid& (SectionBuilder::*) () >(
                    &SectionBuilder::add_corner ),
                DOC( geode, SectionBuilder, add_corner__ ) )
            .def( "add_line",
                static_cast< const uuid& (SectionBuilder::*) () >(
                    &SectionBuilder::add_line ),
                DOC( geode, SectionBuilder, add_line__ ) )
            .def( "add_surface",
                static_cast< const uuid& (SectionBuilder::*) () >(
                    &SectionBuilder::add_surface ),
                DOC( geode, SectionBuilder, add_surface__ ) )
            .def( "add_corner",
                static_cast< const uuid& (
                    SectionBuilder::*) ( const MeshImpl& ) >(
                    &SectionBuilder::add_corner ),
                pybind11::arg( "impl" ),
                DOC( geode, SectionBuilder, add_corner__impl ) )
            .def( "add_line",
                static_cast< const uuid& (
                    SectionBuilder::*) ( const MeshImpl& ) >(
                    &SectionBuilder::add_line ),
                pybind11::arg( "impl" ),
                DOC( geode, SectionBuilder, add_line__impl ) )
            .def( "add_surface",
                static_cast< const uuid& (
                    SectionBuilder::*) ( const MeshImpl& ) >(
                    &SectionBuilder::add_surface ),
                pybind11::arg( "impl" ),
                DOC( geode, SectionBuilder, add_surface__impl ) )
            .def( "add_model_boundary",
                static_cast< const uuid& (SectionBuilder::*) () >(
                    &SectionBuilder::add_model_boundary ),
                DOC( geode, SectionBuilder, add_model_boundary ) )
            .def( "add_corner_collection",
                static_cast< const uuid& (SectionBuilder::*) () >(
                    &SectionBuilder::add_corner_collection ),
                DOC( geode, SectionBuilder, add_corner_collection ) )
            .def( "add_line_collection",
                static_cast< const uuid& (SectionBuilder::*) () >(
                    &SectionBuilder::add_line_collection ),
                DOC( geode, SectionBuilder, add_line_collection ) )
            .def( "add_surface_collection",
                static_cast< const uuid& (SectionBuilder::*) () >(
                    &SectionBuilder::add_surface_collection ),
                DOC( geode, SectionBuilder, add_surface_collection ) )
            .def( "remove_corner", &SectionBuilder::remove_corner,
                pybind11::arg( "corner" ),
                DOC( geode, SectionBuilder,
                    remove_corner ) ". The object passed, and every other "
                                    "Python object of this Corner or of its "
                                    "mesh (from corner(), corners(), "
                                    "mesh()...), refer to freed memory "
                                    "afterwards and must not be used: keep its "
                                    "uuid instead (has_corner)" )
            .def( "remove_line", &SectionBuilder::remove_line,
                pybind11::arg( "line" ),
                DOC( geode, SectionBuilder,
                    remove_line ) ". The object passed, and every other Python "
                                  "object of this Line or of its mesh (from "
                                  "line(), lines(), mesh()...), refer to freed "
                                  "memory afterwards and must not be used: "
                                  "keep its uuid instead (has_line)" )
            .def( "remove_surface", &SectionBuilder::remove_surface,
                pybind11::arg( "surface" ),
                DOC( geode, SectionBuilder,
                    remove_surface ) ". The object passed, and every other "
                                     "Python object of this Surface or of its "
                                     "mesh (from surface(), surfaces(), "
                                     "mesh()...), refer to freed memory "
                                     "afterwards and must not be used: keep "
                                     "its uuid instead (has_surface)" )
            .def(
                "remove_corners",
                []( SectionBuilder& builder, const std::vector< uuid >& ids ) {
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
                []( SectionBuilder& builder, const std::vector< uuid >& ids ) {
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
                []( SectionBuilder& builder, const std::vector< uuid >& ids ) {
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
            .def( "remove_model_boundary",
                &SectionBuilder::remove_model_boundary,
                pybind11::arg( "boundary" ),
                DOC( geode, SectionBuilder,
                    remove_model_boundary ) ". The object passed, and every "
                                            "other Python object of this "
                                            "ModelBoundary (from "
                                            "model_boundary(), "
                                            "model_boundaries()...), refer to "
                                            "freed memory afterwards and must "
                                            "not be used: keep its uuid "
                                            "instead (has_model_boundary)" )
            .def( "remove_corner_collection",
                &SectionBuilder::remove_corner_collection,
                pybind11::arg( "collection" ),
                DOC( geode, SectionBuilder,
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
                &SectionBuilder::remove_line_collection,
                pybind11::arg( "collection" ),
                DOC( geode, SectionBuilder,
                    remove_line_collection ) ". The object passed, and every "
                                             "other Python object of this "
                                             "LineCollection (from "
                                             "line_collection(), "
                                             "line_collections()...), refer to "
                                             "freed memory afterwards and must "
                                             "not be used: keep its uuid "
                                             "instead (has_line_collection)" )
            .def( "remove_surface_collection",
                &SectionBuilder::remove_surface_collection,
                pybind11::arg( "collection" ),
                DOC( geode, SectionBuilder,
                    remove_surface_collection ) ". The object passed, and "
                                                "every other Python object of "
                                                "this SurfaceCollection (from "
                                                "surface_collection(), "
                                                "surface_collections()...), "
                                                "refer to freed memory "
                                                "afterwards and must not be "
                                                "used: keep its uuid instead "
                                                "(has_surface_collection)" )
            .def( "add_corner_line_boundary_relationship",
                &SectionBuilder::add_corner_line_boundary_relationship,
                pybind11::arg( "corner" ), pybind11::arg( "line" ),
                DOC( geode, SectionBuilder,
                    add_corner_line_boundary_relationship ) )
            .def( "add_line_surface_boundary_relationship",
                &SectionBuilder::add_line_surface_boundary_relationship,
                pybind11::arg( "line" ), pybind11::arg( "surface" ),
                DOC( geode, SectionBuilder,
                    add_line_surface_boundary_relationship ) )
            .def( "add_corner_line_internal_relationship",
                &SectionBuilder::add_corner_line_internal_relationship,
                pybind11::arg( "corner" ), pybind11::arg( "line" ),
                DOC( geode, SectionBuilder,
                    add_corner_line_internal_relationship ) )
            .def( "add_corner_surface_internal_relationship",
                &SectionBuilder::add_corner_surface_internal_relationship,
                pybind11::arg( "corner" ), pybind11::arg( "surface" ),
                DOC( geode, SectionBuilder,
                    add_corner_surface_internal_relationship ) )
            .def( "add_line_surface_internal_relationship",
                &SectionBuilder::add_line_surface_internal_relationship,
                pybind11::arg( "line" ), pybind11::arg( "surface" ),
                DOC( geode, SectionBuilder,
                    add_line_surface_internal_relationship ) )
            .def( "add_line_in_model_boundary",
                &SectionBuilder::add_line_in_model_boundary,
                pybind11::arg( "line" ), pybind11::arg( "boundary" ),
                DOC( geode, SectionBuilder, add_line_in_model_boundary ) )
            .def( "add_corner_in_corner_collection",
                &SectionBuilder::add_corner_in_corner_collection,
                pybind11::arg( "corner" ), pybind11::arg( "collection" ),
                DOC( geode, SectionBuilder, add_corner_in_corner_collection ) )
            .def( "add_line_in_line_collection",
                &SectionBuilder::add_line_in_line_collection,
                pybind11::arg( "line" ), pybind11::arg( "collection" ),
                DOC( geode, SectionBuilder, add_line_in_line_collection ) )
            .def( "add_surface_in_surface_collection",
                &SectionBuilder::add_surface_in_surface_collection,
                pybind11::arg( "surface" ), pybind11::arg( "collection" ),
                DOC(
                    geode, SectionBuilder, add_surface_in_surface_collection ) )
            .def(
                "set_point",
                []( const TypedObject< SectionBuilder >& self,
                    index_t unique_vertex_id, const Point2D& point ) {
                    if( pybind11::hasattr( self, "_model" ) )
                    {
                        check_model_unique_vertex( "set_point",
                            self.attr( "_model" ), unique_vertex_id );
                    }
                    self.cast< SectionBuilder& >().set_point(
                        unique_vertex_id, point );
                },
                pybind11::arg( "unique_vertex_id" ), pybind11::arg( "point" ),
                "Move every component mesh vertex of the unique vertex to the "
                "point (nothing to move if the unique vertex has no component "
                "mesh vertex); raise an IndexError if the unique vertex does "
                "not exist (not checked for a builder of a derived class "
                "that is not built by the SectionBuilder constructor)" );
    }
} // namespace geode
