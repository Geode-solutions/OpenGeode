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

#include "attribute.hpp"

#include <typeinfo>

namespace geode
{
    void define_attribute_manager( pybind11::module& module )
    {
        pybind11::class_< AttributeTimeStep >( module, "AttributeTimeStep",
            "Step of a time series: a time and the attribute holding its "
            "values" )
            .def_readonly(
                "time", &AttributeTimeStep::time, "Time of the step" )
            .def_readonly( "attribute_id", &AttributeTimeStep::attribute_id,
                "Uuid of the attribute holding the values of the step" );
        pybind11::class_< AttributeManager > manager( module,
            "AttributeManager",
            "Container of the attributes of a set of elements (vertices, "
            "polygons...). All the attributes have one value per element" );
        manager
            .def( pybind11::init<>(),
                "Build a manager without attributes nor elements" )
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
                "Return the ids of all the attributes" )
            .def( "attribute_type", &AttributeManager::attribute_type,
                pybind11::arg( "attribute_id" ),
                "Return the C++ type id name of the values of the attribute "
                "(for example \"i\" for int), or \"undefined\" if there is no "
                "such attribute" )
            .def( "attribute_exists", &AttributeManager::attribute_exists,
                pybind11::arg( "attribute_id" ),
                "Return True if an attribute has the given id" )
            .def( "nb_elements", &AttributeManager::nb_elements,
                "Return the number of elements of the attributes" )
            .def( "reserve", &AttributeManager::reserve,
                pybind11::arg( "capacity" ),
                "Reserve memory for capacity elements" )
            .def( "resize", &AttributeManager::resize, pybind11::arg( "size" ),
                "Set the number of elements of all the attributes" )
            .def( "clear", &AttributeManager::clear,
                "Delete all the attributes and set the number of elements to "
                "0" )
            .def( "clear_attributes", &AttributeManager::clear_attributes,
                "Remove all the elements of all the attributes, which are "
                "kept, and set the number of elements to 0" )
            .def( "delete_attribute", &AttributeManager::delete_attribute,
                pybind11::arg( "attribute_id" ),
                "Delete the attribute with the given id, if it exists" )
            .def( "copy_attribute", &AttributeManager::copy_attribute,
                pybind11::arg( "attribute_id" ),
                pybind11::arg( "new_attribute_id" ),
                "Create the attribute new_attribute_id as a copy of the "
                "attribute attribute_id. Raise an error if attribute_id does "
                "not exist, new_attribute_id already exists or attribute_id is "
                "a step of a time series" )
            .def( "set_attribute_properties",
                &AttributeManager::set_attribute_properties,
                pybind11::arg( "attribute_id" ),
                pybind11::arg( "new_properties" ),
                "Replace all the properties of the attribute, time included. "
                "Raise an error if the attribute does not exist or if the time "
                "is already used by another step of the same time series" )
            .def( "delete_elements", &AttributeManager::delete_elements,
                pybind11::arg( "to_delete" ),
                "Delete the elements e for which to_delete[e] is True and "
                "shift the following ones. to_delete must have nb_elements() "
                "items" )
            .def( "attribute_ids_matching_name",
                &AttributeManager::attribute_ids_matching_name,
                pybind11::arg( "name" ),
                "Return the ids of the attributes called name, or None if "
                "there is none" )
            .def( "time_steps", &AttributeManager::time_steps,
                pybind11::arg( "attribute_name" ),
                "Return the steps (time and attribute id) of the time series "
                "called attribute_name, ordered by increasing time" )
            .def( "time_series_names", &AttributeManager::time_series_names,
                "Return the names of all the time series" );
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
