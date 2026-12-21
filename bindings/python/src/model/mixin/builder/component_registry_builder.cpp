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

#include <geode/model/mixin/builder/component_registry_builder.hpp>
#include <geode/model/mixin/core/component_registry.hpp>

namespace geode
{
    void define_component_registry_builder( pybind11::module& module )
    {
        pybind11::class_< ComponentRegistryBuilder >( module,
            "ComponentRegistryBuilder", DOC( geode, ComponentRegistryBuilder ) )
            .def( pybind11::init< ComponentRegistry& >(),
                pybind11::arg( "component_registry" ),
                pybind11::keep_alive< 1, 2 >(),
                DOC( geode, ComponentRegistryBuilder,
                    ComponentRegistryBuilder ) ", kept alive by the builder" )
            .def( "add_mesh_component",
                &ComponentRegistryBuilder::add_mesh_component,
                pybind11::arg( "type" ), pybind11::arg( "id" ),
                DOC( geode, ComponentRegistryBuilder, add_mesh_component ) )
            .def( "add_collection_component",
                &ComponentRegistryBuilder::add_collection_component,
                pybind11::arg( "type" ), pybind11::arg( "id" ),
                DOC( geode, ComponentRegistryBuilder,
                    add_collection_component ) )
            .def( "remove_mesh_component",
                &ComponentRegistryBuilder::remove_mesh_component,
                pybind11::arg( "type" ), pybind11::arg( "id" ),
                DOC( geode, ComponentRegistryBuilder, remove_mesh_component ) )
            .def( "remove_collection_component",
                &ComponentRegistryBuilder::remove_collection_component,
                pybind11::arg( "type" ), pybind11::arg( "id" ),
                DOC( geode, ComponentRegistryBuilder,
                    remove_collection_component ) );
    }
} // namespace geode
