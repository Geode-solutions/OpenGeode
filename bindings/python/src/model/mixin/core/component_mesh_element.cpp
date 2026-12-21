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

#include <geode/model/mixin/core/component_mesh_element.hpp>

namespace geode
{
    void define_component_mesh_element( pybind11::module& module )
    {
        auto element = define_string_representation(
            pybind11::class_< ComponentMeshElement >( module,
                "ComponentMeshElement",
                DOC( geode,
                    ComponentMeshElement ) ". Hashable: do not modify the "
                                           "fields of a ComponentMeshElement "
                                           "used as a dict key or in a set" ),
            []( const ComponentMeshElement& element ) {
                return python_call_repr( "ComponentMeshElement",
                    { "component_id=" + python_repr( element.component_id ),
                        "element_id=" + python_repr( element.element_id ) } );
            } );
        element
            .def( pybind11::init<>(),
                DOC( geode, ComponentMeshElement, ComponentMeshElement__ ) )
            .def( pybind11::init< ComponentID, index_t >(),
                pybind11::arg( "component_id" ), pybind11::arg( "element_id" ),
                DOC( geode, ComponentMeshElement,
                    ComponentMeshElement__component_id_in_element_id_in ) )
            .def( "mesh_element", &ComponentMeshElement::mesh_element,
                DOC( geode, ComponentMeshElement, mesh_element ) )
            .def( pybind11::self == pybind11::self, pybind11::arg( "other" ) )
            .def( pybind11::self != pybind11::self, pybind11::arg( "other" ) )
            .def( "__hash__", []( const ComponentMeshElement& value ) {
                return std::hash< ComponentMeshElement >{}( value );
            } );
        def_readwrite_named( element, "component_id",
            &ComponentMeshElement::component_id,
            DOC( geode, ComponentMeshElement, component_id ) );
        def_readwrite_named( element, "element_id",
            &ComponentMeshElement::element_id,
            DOC( geode, ComponentMeshElement, element_id ) );
    }
} // namespace geode
