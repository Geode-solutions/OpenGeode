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

#include "../doc.hpp"
#include "../docstrings.hpp"
#include "attribute.hpp"

#include <typeinfo>

namespace geode
{
    void define_attribute_manager( pybind11::module& module )
    {
        pybind11::class_< AttributeTimeStep >(
            module, "AttributeTimeStep", DOC( geode, AttributeTimeStep ) )
            .def_readonly( "time", &AttributeTimeStep::time,
                DOC( geode, AttributeTimeStep, time ) )
            .def_readonly( "attribute_id", &AttributeTimeStep::attribute_id,
                DOC( geode, AttributeTimeStep, attribute_id ) );
        pybind11::class_< AttributeManager > manager(
            module, "AttributeManager", DOC( geode, AttributeManager ) );
        manager
            .def( pybind11::init<>(),
                DOC( geode, AttributeManager, AttributeManager ) )
            .def(
                "find_generic_attribute",
                // std::optional makes the generated stub return
                // `AttributeBase | None`: a null shared_ptr becomes None
                []( const TypedObject< AttributeManager >& self,
                    const uuid& attribute_id )
                    -> std::optional< TypedObject< AttributeBase > > {
                    auto attribute =
                        self.cast< const AttributeManager& >()
                            .find_generic_attribute( attribute_id );
                    if( !attribute )
                    {
                        return std::nullopt;
                    }
                    auto result = pybind11::reinterpret_steal<
                        TypedObject< AttributeBase > >(
                        pybind11::cast( std::move( attribute ) ).release() );
                    // Gives the number of elements of an attribute whose type
                    // has no binding, see AttributeBase.generic_value
                    result.attr( "_manager" ) = self;
                    return result;
                },
                pybind11::arg( "attribute_id" ),
                "Return the attribute with the given id whatever its type, "
                "or None if there is none" )
            .def( "attribute_ids", &AttributeManager::attribute_ids,
                DOC( geode, AttributeManager, attribute_ids ) )
            .def( "attribute_type", &AttributeManager::attribute_type,
                pybind11::arg( "attribute_id" ),
                DOC( geode, AttributeManager, attribute_type ) )
            .def( "attribute_exists", &AttributeManager::attribute_exists,
                pybind11::arg( "attribute_id" ),
                DOC( geode, AttributeManager, attribute_exists ) )
            .def( "nb_elements", &AttributeManager::nb_elements,
                DOC( geode, AttributeManager, nb_elements ) )
            .def( "reserve", &AttributeManager::reserve,
                pybind11::arg( "capacity" ),
                DOC( geode, AttributeManager, reserve ) )
            .def( "resize", &AttributeManager::resize, pybind11::arg( "size" ),
                DOC( geode, AttributeManager, resize ) )
            .def( "clear", &AttributeManager::clear,
                DOC( geode, AttributeManager, clear ) )
            .def( "clear_attributes", &AttributeManager::clear_attributes,
                DOC( geode, AttributeManager, clear_attributes ) )
            .def( "delete_attribute", &AttributeManager::delete_attribute,
                pybind11::arg( "attribute_id" ),
                DOC( geode, AttributeManager, delete_attribute ) )
            .def( "copy_attribute", &AttributeManager::copy_attribute,
                pybind11::arg( "attribute_id" ),
                pybind11::arg( "new_attribute_id" ),
                DOC( geode, AttributeManager, copy_attribute ) )
            .def( "set_attribute_properties",
                &AttributeManager::set_attribute_properties,
                pybind11::arg( "attribute_id" ),
                pybind11::arg( "new_properties" ),
                DOC( geode, AttributeManager, set_attribute_properties ) )
            .def( "delete_elements", &AttributeManager::delete_elements,
                pybind11::arg( "to_delete" ),
                DOC( geode, AttributeManager, delete_elements ) )
            .def( "attribute_ids_matching_name",
                &AttributeManager::attribute_ids_matching_name,
                pybind11::arg( "name" ),
                DOC( geode, AttributeManager, attribute_ids_matching_name ) )
            .def( "time_steps", &AttributeManager::time_steps,
                pybind11::arg( "attribute_name" ),
                DOC( geode, AttributeManager, time_steps ) )
            .def( "time_series_names", &AttributeManager::time_series_names,
                DOC( geode, AttributeManager, time_series_names ) );
        python_attribute_manager_type< bool >( manager, "bool" );
        python_attribute_manager_type< int >( manager, "int" );
        python_attribute_manager_type< unsigned int >( manager, "uint" );
        python_attribute_manager_type< float >( manager, "float" );
        python_attribute_manager_type< double >( manager, "double" );
        python_attribute_manager_type< std::array< double, 2 > >(
            manager, "arraydouble2" );
        python_attribute_manager_type< std::array< double, 3 > >(
            manager, "arraydouble3" );
        python_attribute_time_series_class< bool >( module, "Bool" );
        python_attribute_time_series_class< int >( module, "Int" );
        python_attribute_time_series_class< unsigned int >( module, "UInt" );
        python_attribute_time_series_class< float >( module, "Float" );
        python_attribute_time_series_class< double >( module, "Double" );
        python_attribute_time_series_class< std::array< double, 2 > >(
            module, "ArrayDouble2" );
        python_attribute_time_series_class< std::array< double, 3 > >(
            module, "ArrayDouble3" );
    }
} // namespace geode
