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
#include "../doc.hpp"
#include "../docstrings.hpp"

namespace geode
{
    /*!
     * Size of a variable attribute of one of the given types, 0 for
     * another attribute of these types (constant and sparse attributes accept
     * any element), nothing for an attribute of another type
     */
    template < typename Type, typename... Others >
    std::optional< index_t > bound_attribute_size(
        const AttributeBase& attribute )
    {
        if( const auto* variable =
                dynamic_cast< const VariableAttribute< Type >* >( &attribute ) )
        {
            return variable->size();
        }
        if( dynamic_cast< const ReadOnlyAttribute< Type >* >( &attribute ) )
        {
            return NO_ID;
        }
        if constexpr( sizeof...( Others ) > 0 )
        {
            return bound_attribute_size< Others... >( attribute );
        }
        return std::nullopt;
    }

    /*!
     * Raise IndexError if the element is out of range of a variable
     * attribute. The size of an attribute of a type without binding is the
     * number of elements of the manager that find_generic_attribute stored in
     * its `_manager` attribute.
     */
    inline void check_generic_element(
        std::string_view name, const pybind11::object& self, index_t element )
    {
        const auto& attribute = self.cast< const AttributeBase& >();
        if( const auto size =
                bound_attribute_size< bool, int, unsigned int, float, double,
                    std::array< double, 2 >, std::array< double, 3 > >(
                    attribute ) )
        {
            check_index( name, "element", element, size.value() );
            return;
        }
        if( !pybind11::hasattr( self, "_manager" ) )
        {
            throw pybind11::value_error( absl::StrCat( "[", name,
                "] the element cannot be checked: the attribute does not "
                "come from AttributeManager.find_generic_attribute" ) );
        }
        const auto& manager =
            self.attr( "_manager" ).cast< const AttributeManager& >();
        if( manager.find_generic_attribute( attribute.id() ).get()
            != &attribute )
        {
            throw pybind11::value_error( absl::StrCat( "[", name,
                "] the element cannot be checked: the attribute is no longer "
                "in its attribute manager" ) );
        }
        check_index( name, "element", element, manager.nb_elements() );
    }

    void define_attributes( pybind11::module& module )
    {
        pybind11::class_< AttributeProperties > properties(
            module, "AttributeProperties", DOC( geode, AttributeProperties ) );
        properties.def( pybind11::init<>(),
            DOC( geode, AttributeProperties, AttributeProperties ) );
        def_readwrite_named( properties, "assignable",
            &AttributeProperties::assignable,
            DOC( geode, AttributeProperties, assignable ) );
        def_readwrite_named( properties, "interpolable",
            &AttributeProperties::interpolable,
            DOC( geode, AttributeProperties, interpolable ) );
        def_readwrite_named( properties, "transferable",
            &AttributeProperties::transferable,
            DOC( geode, AttributeProperties, transferable ) );
        def_readwrite_named( properties, "time", &AttributeProperties::time,
            DOC( geode, AttributeProperties, time ) );

        python_attribute_values_class< bool >( module, "Bool" );
        python_attribute_values_class< int >( module, "Int" );
        python_attribute_values_class< unsigned int >( module, "UInt" );
        python_attribute_values_class< float >( module, "Float" );
        python_attribute_values_class< double >( module, "Double" );
        python_attribute_values_class< std::array< double, 2 > >(
            module, "ArrayDouble2" );
        python_attribute_values_class< std::array< double, 3 > >(
            module, "ArrayDouble3" );

        pybind11::class_< AttributeBase, std::shared_ptr< AttributeBase > >(
            module, "AttributeBase", pybind11::dynamic_attr(),
            DOC( geode, AttributeBase ) )
            .def(
                "generic_value",
                []( const TypedObject< AttributeBase >& self,
                    index_t element ) {
                    check_generic_element( "generic_value", self, element );
                    return self.cast< const AttributeBase& >().generic_value(
                        element );
                },
                pybind11::arg( "element" ),
                "Return the value of the element converted to a float, 0 if "
                "the values cannot be converted (is_genericable() is False). "
                "Raise IndexError if the element is out of range of a "
                "variable attribute" )
            .def(
                "generic_item_value",
                []( const TypedObject< AttributeBase >& self, index_t element,
                    local_index_t item ) {
                    check_generic_element(
                        "generic_item_value", self, element );
                    const auto& attribute = self.cast< const AttributeBase& >();
                    check_index( "generic_item_value", "item", item,
                        attribute.nb_items() );
                    return attribute.generic_item_value( element, item );
                },
                pybind11::arg( "element" ), pybind11::arg( "item" ),
                "Return one component (item) of the value of the element "
                "converted to a float, 0 if the values cannot be converted "
                "(is_genericable() is False). Raise IndexError if the element "
                "is out of range of a variable attribute or the item is not in "
                "[0, nb_items)" )
            .def( "properties", &AttributeBase::properties,
                DOC( geode, AttributeBase, properties ) )
            .def( "is_genericable", &AttributeBase::is_genericable,
                DOC( geode, AttributeBase, is_genericable ) )
            .def( "nb_items", &AttributeBase::nb_items,
                DOC( geode, AttributeBase, nb_items ) )
            .def( "type", &AttributeBase::type,
                DOC( geode, AttributeBase, type ) )
            .def(
                "name", &AttributeBase::name, DOC( geode, Identifier, name ) );
        python_attribute_type_classes< bool >( module, "Bool" );
        python_attribute_type_classes< int >( module, "Int" );
        python_attribute_type_classes< unsigned int >( module, "UInt" );
        python_attribute_type_classes< float >( module, "Float" );
        python_attribute_type_classes< double >( module, "Double" );
        python_attribute_type_classes< std::array< double, 2 > >(
            module, "ArrayDouble2" );
        python_attribute_type_classes< std::array< double, 3 > >(
            module, "ArrayDouble3" );
    }
} // namespace geode
