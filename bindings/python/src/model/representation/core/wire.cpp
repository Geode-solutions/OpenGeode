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

#include <geode/geometry/bounding_box.hpp>

#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/corner_collection.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/line_collection.hpp>
#include <geode/model/mixin/core/model_boundary.hpp>
#include <geode/model/representation/core/wire.hpp>

namespace geode
{
    void define_wire( pybind11::module& module )
    {
        pybind11::class_< Wire, Topology, Corners1D, Lines1D, ModelBoundaries1D,
            CornerCollections1D, LineCollections1D, Identifier,
            pybind11::smart_holder >( module, "Wire",
            "A 1D model made of Corners and Lines linked by boundary "
            "relationships (a Line is bounded by Corners), internal "
            "relationships, and organized by ModelBoundaries and collections. "
            "The linearity of the chain (connected, no branching) is not "
            "enforced by the WireBuilder. A Wire is modified through "
            "WireBuilder. Besides its own methods it inherits those of the "
            "Topology and of the component containers" )
            .def( pybind11::init<>(), "Build an empty Wire" )
            .def(
                "__repr__",
                []( const Wire& model ) {
                    return identifier_repr( model, python_type_name( model ),
                        { { "nb_corners", python_repr( model.nb_corners() ) },
                            { "nb_lines", python_repr( model.nb_lines() ) } } );
                },
                "Return an unambiguous description of the model: its type, its "
                "id, its name if it has one and its numbers of components" )
            .def(
                "boundary_corners",
                []( const Wire& wire, const Line1D& line ) {
                    std::vector< const Corner1D* > components;
                    for( const auto& component : wire.boundaries( line ) )
                    {
                        components.push_back( &component );
                    }
                    return components;
                },
                pybind11::arg( "line" ),
                pybind11::return_value_policy::reference_internal,
                "Return the Corners bounding the Line (its end points)" )
            .def(
                "incident_lines",
                []( const Wire& wire, const Corner1D& corner ) {
                    std::vector< const Line1D* > components;
                    for( const auto& component : wire.incidences( corner ) )
                    {
                        components.push_back( &component );
                    }
                    return components;
                },
                pybind11::arg( "corner" ),
                pybind11::return_value_policy::reference_internal,
                "Return the Lines bounded by the Corner" )
            .def( "nb_internal_corners_of_line", &Wire::nb_internal_corners,
                pybind11::arg( "line" ),
                "Return the number of Corners internal to the Line, i.e. lying "
                "on it without being one of its boundaries" )
            .def(
                "internal_corners_of_line",
                []( const Wire& wire, const Line1D& line ) {
                    std::vector< const Corner1D* > components;
                    for( const auto& component : wire.internal_corners( line ) )
                    {
                        components.push_back( &component );
                    }
                    return components;
                },
                pybind11::arg( "line" ),
                pybind11::return_value_policy::reference_internal,
                "Return the Corners internal to the Line, i.e. lying on it "
                "without being one of its boundaries" )
            .def( "nb_embedding_lines_of_corner", &Wire::nb_embedding_lines,
                pybind11::arg( "corner" ),
                "Return the number of Lines in which the Corner is internal" )
            .def(
                "embedding_lines_of_corner",
                []( const Wire& wire, const Corner1D& corner ) {
                    std::vector< const Line1D* > components;
                    for( const auto& component :
                        wire.embedding_lines( corner ) )
                    {
                        components.push_back( &component );
                    }
                    return components;
                },
                pybind11::arg( "corner" ),
                pybind11::return_value_policy::reference_internal,
                "Return the Lines in which the Corner is internal" )
            .def(
                "model_boundary_items",
                []( const Wire& wire, const ModelBoundary1D& boundary ) {
                    std::vector< const Corner1D* > components;
                    for( const auto& component :
                        wire.model_boundary_items( boundary ) )
                    {
                        components.push_back( &component );
                    }
                    return components;
                },
                pybind11::arg( "boundary" ),
                pybind11::return_value_policy::reference_internal,
                "Return the Corners belonging to the ModelBoundary" )
            .def(
                "corner_collection_items",
                []( const Wire& wire, const CornerCollection1D& collection ) {
                    std::vector< const Corner1D* > components;
                    for( const auto& component :
                        wire.corner_collection_items( collection ) )
                    {
                        components.push_back( &component );
                    }
                    return components;
                },
                pybind11::arg( "collection" ),
                pybind11::return_value_policy::reference_internal,
                "Return the Corners belonging to the CornerCollection" )
            .def(
                "line_collection_items",
                []( const Wire& wire, const LineCollection1D& collection ) {
                    std::vector< const Line1D* > components;
                    for( const auto& component :
                        wire.line_collection_items( collection ) )
                    {
                        components.push_back( &component );
                    }
                    return components;
                },
                pybind11::arg( "collection" ),
                pybind11::return_value_policy::reference_internal,
                "Return the Lines belonging to the LineCollection" )
            .def( "is_line_boundary", &Wire::is_boundary,
                pybind11::arg( "corner" ), pybind11::arg( "line" ),
                "Return True if the Corner is a boundary of the Line" )
            .def( "is_corner_in_line_internals", &Wire::is_internal,
                pybind11::arg( "corner" ), pybind11::arg( "line" ),
                "Return True if the Corner is internal to the Line" )
            .def( "is_model_boundary_item", &Wire::is_model_boundary_item,
                pybind11::arg( "corner" ), pybind11::arg( "boundary" ),
                "Return True if the Corner belongs to the ModelBoundary" )
            .def( "is_corner_collection_item", &Wire::is_corner_collection_item,
                pybind11::arg( "corner" ), pybind11::arg( "corner_collection" ),
                "Return True if the Corner belongs to the CornerCollection" )
            .def( "is_line_collection_item", &Wire::is_line_collection_item,
                pybind11::arg( "line" ), pybind11::arg( "line_collection" ),
                "Return True if the Line belongs to the LineCollection" )
            .def( "bounding_box", &Wire::bounding_box,
                "Return the bounding box of the meshes of all the components, "
                "active or not, in their native (1D) coordinates; raise an "
                "error if the model has no vertex" )
            .def( "native_extension", &Wire::native_extension,
                "Return the extension of the native file format of the class" )
            .def( "wire_component", &Wire::component,
                pybind11::arg( "component_id" ),
                pybind11::return_value_policy::reference_internal,
                "Return the component of the Wire with the given uuid, "
                "whatever its type (an instance of its own class: Corner1D, "
                "Line1D, ...); raise an error if the Wire has none" );
    }
} // namespace geode
