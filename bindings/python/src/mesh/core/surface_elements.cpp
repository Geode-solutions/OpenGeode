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

#include <geode/mesh/core/surface_mesh.hpp>

namespace geode
{
    void define_surface_elements( pybind11::module& module )
    {
        auto vertex = define_string_representation(
            pybind11::class_< PolygonVertex >(
                module, "PolygonVertex", DOC( geode, PolygonVertex ) ),
            []( const PolygonVertex& value ) {
                return python_call_repr( "PolygonVertex",
                    { "polygon_id=" + python_repr( value.polygon_id ),
                        "vertex_id=" + python_repr( value.vertex_id ) } );
            } );
        auto edge = define_string_representation(
            pybind11::class_< PolygonEdge >(
                module, "PolygonEdge", DOC( geode, PolygonEdge ) ),
            []( const PolygonEdge& value ) {
                return python_call_repr( "PolygonEdge",
                    { "polygon_id=" + python_repr( value.polygon_id ),
                        "edge_id=" + python_repr( value.edge_id ) } );
            } );
        vertex
            .def( pybind11::init<>(),
                DOC( geode, PolygonVertex, PolygonVertex__ ) )
            .def( pybind11::init< index_t, index_t >(),
                pybind11::arg( "polygon_id" ), pybind11::arg( "vertex_id" ),
                DOC( geode, PolygonVertex,
                    PolygonVertex__polygon_id_in_vertex_id_in ) )
            .def( pybind11::init< PolygonEdge >(),
                pybind11::arg( "polygon_edge" ),
                DOC( geode, PolygonVertex, PolygonVertex__polygon_edge ) )
            .def( pybind11::self == pybind11::self, pybind11::arg( "other" ) )
            .def( pybind11::self != pybind11::self, pybind11::arg( "other" ) )
            .def( "__hash__", []( const PolygonVertex& value ) {
                return absl::HashOf( value.polygon_id, value.vertex_id );
            } );
        def_readwrite_named( vertex, "polygon_id", &PolygonVertex::polygon_id,
            DOC( geode, PolygonVertex, polygon_id ) );
        def_readwrite_named( vertex, "vertex_id", &PolygonVertex::vertex_id,
            DOC( geode, PolygonVertex, vertex_id ) );
        edge.def( pybind11::init<>(), DOC( geode, PolygonEdge, PolygonEdge__ ) )
            .def( pybind11::init< index_t, index_t >(),
                pybind11::arg( "polygon_id" ), pybind11::arg( "edge_id" ),
                DOC( geode, PolygonEdge,
                    PolygonEdge__polygon_id_in_edge_id_in ) )
            .def( pybind11::init< PolygonVertex >(),
                pybind11::arg( "polygon_vertex" ),
                DOC( geode, PolygonEdge, PolygonEdge__polygon_vertex ) )
            .def( pybind11::self == pybind11::self, pybind11::arg( "other" ) )
            .def( pybind11::self != pybind11::self, pybind11::arg( "other" ) )
            .def( "__hash__", []( const PolygonEdge& value ) {
                return absl::HashOf( value.polygon_id, value.edge_id );
            } );
        def_readwrite_named( edge, "polygon_id", &PolygonEdge::polygon_id,
            DOC( geode, PolygonEdge, polygon_id ) );
        def_readwrite_named( edge, "edge_id", &PolygonEdge::edge_id,
            DOC( geode, PolygonEdge, edge_id ) );
    }
} // namespace geode
