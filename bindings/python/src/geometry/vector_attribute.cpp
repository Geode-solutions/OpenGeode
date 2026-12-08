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

#include "vector_attribute.hpp"

namespace geode
{
    template < index_t dimension >
    void define_vector_attribute( pybind11::module& module )
    {
        using Type = Vector< dimension >;
        const auto typestr = absl::StrCat( "Vector", dimension, "D" );
        python_attribute_values_class< Type >( module, typestr );
        python_attribute_type_classes< Type >( module, typestr );
        auto read_only = pybind11::reinterpret_borrow<
            pybind11::class_< ReadOnlyAttribute< Type > > >( module.attr(
            absl::StrCat( "ReadOnlyAttribute", typestr ).c_str() ) );
        read_only
            .def(
                "generic_value",
                []( const ReadOnlyAttribute< Type >& attribute,
                    index_t element ) {
                    check_variable_attribute_element(
                        "generic_value", attribute, element );
                    return attribute.generic_value( element );
                },
                pybind11::arg( "element" ),
                "Return the value of the element converted to a float, 0 if "
                "the values cannot be converted (is_genericable() is False). "
                "Raise IndexError if the element is out of range of a "
                "variable attribute" )
            .def(
                "generic_item_value",
                []( const ReadOnlyAttribute< Type >& attribute, index_t element,
                    local_index_t item ) {
                    check_variable_attribute_element(
                        "generic_item_value", attribute, element );
                    check_index( "generic_item_value", "item", item,
                        attribute.nb_items() );
                    return attribute.generic_item_value( element, item );
                },
                pybind11::arg( "element" ), pybind11::arg( "item" ),
                "Return one component (item) of the value of the element "
                "converted to a float, 0 if the values cannot be converted "
                "(is_genericable() is False). Raise IndexError if the element "
                "is out of range of a variable attribute or the item is not in "
                "[0, nb_items)" );
        // AttributeManager is bound in opengeode_py_basic
        auto manager = pybind11::reinterpret_borrow<
            pybind11::class_< AttributeManager > >(
            pybind11::type::of< AttributeManager >() );
        python_attribute_manager_type< Type >(
            manager, absl::StrCat( "vector", dimension, "D" ) );
        python_attribute_time_series_class< Type >( module, typestr );
    }

    void define_vector_attributes( pybind11::module& module )
    {
        define_vector_attribute< 2 >( module );
        define_vector_attribute< 3 >( module );
    }
} // namespace geode
