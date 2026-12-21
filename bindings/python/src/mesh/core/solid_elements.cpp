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

#include <geode/mesh/core/solid_mesh.hpp>

namespace geode
{
    void define_solid_elements( pybind11::module& module )
    {
        auto vertex = define_string_representation(
            pybind11::class_< PolyhedronVertex >(
                module, "PolyhedronVertex", DOC( geode, PolyhedronVertex ) ),
            []( const PolyhedronVertex& value ) {
                return python_call_repr( "PolyhedronVertex",
                    { "polyhedron_id=" + python_repr( value.polyhedron_id ),
                        "vertex_id=" + python_repr( value.vertex_id ) } );
            } );
        auto facet = define_string_representation(
            pybind11::class_< PolyhedronFacet >(
                module, "PolyhedronFacet", DOC( geode, PolyhedronFacet ) ),
            []( const PolyhedronFacet& value ) {
                return python_call_repr( "PolyhedronFacet",
                    { "polyhedron_id=" + python_repr( value.polyhedron_id ),
                        "facet_id=" + python_repr( value.facet_id ) } );
            } );
        auto facet_vertex = define_string_representation(
            pybind11::class_< PolyhedronFacetVertex >( module,
                "PolyhedronFacetVertex", DOC( geode, PolyhedronFacetVertex ) ),
            []( const PolyhedronFacetVertex& value ) {
                return python_call_repr( "PolyhedronFacetVertex",
                    { "facet=" + python_repr( value.polyhedron_facet ),
                        "vertex_id=" + python_repr( value.vertex_id ) } );
            } );
        auto facet_edge = define_string_representation(
            pybind11::class_< PolyhedronFacetEdge >( module,
                "PolyhedronFacetEdge", DOC( geode, PolyhedronFacetEdge ) ),
            []( const PolyhedronFacetEdge& value ) {
                return python_call_repr( "PolyhedronFacetEdge",
                    { "facet=" + python_repr( value.polyhedron_facet ),
                        "edge_id=" + python_repr( value.edge_id ) } );
            } );
        vertex
            .def( pybind11::init<>(),
                DOC( geode, PolyhedronVertex, PolyhedronVertex__ ) )
            .def( pybind11::init< index_t, index_t >(),
                pybind11::arg( "polyhedron_id" ), pybind11::arg( "vertex_id" ),
                DOC( geode, PolyhedronVertex,
                    PolyhedronVertex__polyhedron_id_in_vertex_id_in ) )
            .def( pybind11::self == pybind11::self, pybind11::arg( "other" ) )
            .def( pybind11::self != pybind11::self, pybind11::arg( "other" ) )
            .def( "__hash__", []( const PolyhedronVertex& value ) {
                return absl::HashOf( value.polyhedron_id, value.vertex_id );
            } );
        def_readwrite_named( vertex, "polyhedron_id",
            &PolyhedronVertex::polyhedron_id,
            DOC( geode, PolyhedronVertex, polyhedron_id ) );
        def_readwrite_named( vertex, "vertex_id", &PolyhedronVertex::vertex_id,
            DOC( geode, PolyhedronVertex, vertex_id ) );
        facet
            .def( pybind11::init<>(),
                DOC( geode, PolyhedronFacet, PolyhedronFacet__ ) )
            .def( pybind11::init< index_t, index_t >(),
                pybind11::arg( "polyhedron_id" ), pybind11::arg( "facet_id" ),
                DOC( geode, PolyhedronFacet,
                    PolyhedronFacet__polyhedron_id_in_facet_id_in ) )
            .def( pybind11::self == pybind11::self, pybind11::arg( "other" ) )
            .def( pybind11::self != pybind11::self, pybind11::arg( "other" ) )
            .def( "__hash__", []( const PolyhedronFacet& value ) {
                return absl::HashOf( value.polyhedron_id, value.facet_id );
            } );
        def_readwrite_named( facet, "polyhedron_id",
            &PolyhedronFacet::polyhedron_id,
            DOC( geode, PolyhedronFacet, polyhedron_id ) );
        def_readwrite_named( facet, "facet_id", &PolyhedronFacet::facet_id,
            DOC( geode, PolyhedronFacet, facet_id ) );
        facet_vertex
            .def( pybind11::init<>(),
                DOC( geode, PolyhedronFacetVertex, PolyhedronFacetVertex__ ) )
            .def( pybind11::init< PolyhedronFacet, index_t >(),
                pybind11::arg( "facet" ), pybind11::arg( "vertex_id" ),
                DOC( geode, PolyhedronFacetVertex,
                    PolyhedronFacetVertex__facet_vertex_id_in ) )
            .def( pybind11::self == pybind11::self, pybind11::arg( "other" ) )
            .def( pybind11::self != pybind11::self, pybind11::arg( "other" ) )
            .def( "__hash__", []( const PolyhedronFacetVertex& value ) {
                return absl::HashOf( value.polyhedron_facet.polyhedron_id,
                    value.polyhedron_facet.facet_id, value.vertex_id );
            } );
        def_readwrite_named( facet_vertex, "polyhedron_facet",
            &PolyhedronFacetVertex::polyhedron_facet,
            DOC( geode, PolyhedronFacetVertex, polyhedron_facet ) );
        def_readwrite_named( facet_vertex, "vertex_id",
            &PolyhedronFacetVertex::vertex_id,
            DOC( geode, PolyhedronFacetVertex, vertex_id ) );
        facet_edge
            .def( pybind11::init<>(),
                DOC( geode, PolyhedronFacetEdge, PolyhedronFacetEdge__ ) )
            .def( pybind11::init< PolyhedronFacet, local_index_t >(),
                pybind11::arg( "facet" ), pybind11::arg( "edge_id" ),
                DOC( geode, PolyhedronFacetEdge,
                    PolyhedronFacetEdge__facet_edge_id_in ) )
            .def( pybind11::self == pybind11::self, pybind11::arg( "other" ) )
            .def( pybind11::self != pybind11::self, pybind11::arg( "other" ) )
            .def( "__hash__", []( const PolyhedronFacetEdge& value ) {
                return absl::HashOf( value.polyhedron_facet.polyhedron_id,
                    value.polyhedron_facet.facet_id, value.edge_id );
            } );
        def_readwrite_named( facet_edge, "polyhedron_facet",
            &PolyhedronFacetEdge::polyhedron_facet,
            DOC( geode, PolyhedronFacetEdge, polyhedron_facet ) );
        def_readwrite_named( facet_edge, "edge_id",
            &PolyhedronFacetEdge::edge_id,
            DOC( geode, PolyhedronFacetEdge, edge_id ) );
    }
} // namespace geode
