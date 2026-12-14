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

#pragma once

#include "../common.hpp"
#include "../numpy_access.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include <geode/basic/attribute.hpp>
#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/attribute_time_series.hpp>
#include <geode/basic/constant_attribute.hpp>
#include <geode/basic/range.hpp>
#include <geode/basic/sparse_attribute.hpp>
#include <geode/basic/variable_attribute.hpp>

namespace geode
{
    /*!
     * Layout of the values of an attribute in a numpy array: the scalar
     * type of the array and the number of items of a value (0 for a scalar
     * value, the array has then one dimension, and k for a std::array of k
     * values, the array has then shape (n, k)).
     */
    template < typename Type >
    struct AttributeArrayTraits
    {
        using Scalar = Type;
        static constexpr size_t nb_items = 0;
        static Scalar item( const Type& value, size_t /*unused*/ )
        {
            return value;
        }
        static void set_item( Type& value, size_t /*unused*/, Scalar item )
        {
            value = item;
        }
    };

    template < size_t size >
    struct AttributeArrayTraits< std::array< double, size > >
    {
        using Scalar = double;
        static constexpr size_t nb_items = size;
        static Scalar item( const std::array< double, size >& value, size_t i )
        {
            return value[i];
        }
        static void set_item(
            std::array< double, size >& value, size_t i, Scalar item )
        {
            value[i] = item;
        }
    };

    template < typename Type >
    std::vector< typename AttributeArrayTraits< Type >::Scalar >
        copy_attribute_values( const ArrayLike& values )
    {
        using Scalar = typename AttributeArrayTraits< Type >::Scalar;
        constexpr auto context = "set_values_array";
        if( values.size() == 0 )
        {
            return {};
        }
        if constexpr( std::is_same_v< Scalar, bool > )
        {
            const auto copy = copy_booleans( context, "values", values );
            return { copy.begin(), copy.end() };
        }
        else if constexpr( std::is_integral_v< Scalar > )
        {
            return copy_integers< Scalar >( context, "values", values );
        }
        else if constexpr( std::is_same_v< Scalar, float > )
        {
            // Finite values that are too large for a float would become
            // infinite: reject them instead
            const auto doubles =
                copy_reals< double >( context, "values", values );
            std::vector< float > result( doubles.size() );
            for( size_t i = 0; i < doubles.size(); ++i )
            {
                result[i] = static_cast< float >( doubles[i] );
                if( std::isfinite( doubles[i] ) && !std::isfinite( result[i] ) )
                {
                    throw pybind11::value_error( absl::StrCat( "[", context,
                        "] value ", doubles[i], " at position ", i,
                        " of values is too large for a float attribute" ) );
                }
            }
            return result;
        }
        else
        {
            return copy_reals< Scalar >( context, "values", values );
        }
    }

    template < typename Type >
    pybind11::array_t< typename AttributeArrayTraits< Type >::Scalar >
        attribute_values_array( const VariableAttribute< Type >& attribute )
    {
        using Traits = AttributeArrayTraits< Type >;
        const auto nb_elements = attribute.size();
        std::vector< pybind11::ssize_t > shape{
            static_cast< pybind11::ssize_t >( nb_elements )
        };
        constexpr auto nb_items = std::max< size_t >( Traits::nb_items, 1 );
        if constexpr( Traits::nb_items != 0 )
        {
            shape.push_back( static_cast< pybind11::ssize_t >( nb_items ) );
        }
        return make_array< typename Traits::Scalar >(
            std::move( shape ), [&]( typename Traits::Scalar* data ) {
                for( const auto i : Range{ nb_elements } )
                {
                    const auto& value = attribute.value( i );
                    for( const auto k : LRange{ nb_items } )
                    {
                        data[static_cast< size_t >( i ) * nb_items + k] =
                            Traits::item( value, k );
                    }
                }
            } );
    }

    template < typename Type >
    void attribute_set_values_array(
        VariableAttribute< Type >& attribute, const ArrayLike& values )
    {
        using Traits = AttributeArrayTraits< Type >;
        const auto nb_elements = attribute.size();
        if( nb_elements == 0 && is_empty_input( values ) )
        {
            // Nothing to set, whatever the dtype and shape (e.g. [])
            return;
        }
        if constexpr( Traits::nb_items == 0 )
        {
            check_array_shape( "set_values_array", "values", values,
                { static_cast< pybind11::ssize_t >( nb_elements ) } );
        }
        else
        {
            check_array_shape( "set_values_array", "values", values,
                { static_cast< pybind11::ssize_t >( nb_elements ),
                    static_cast< pybind11::ssize_t >( Traits::nb_items ) } );
        }
        const auto copy = copy_attribute_values< Type >( values );
        constexpr auto nb_items = std::max< size_t >( Traits::nb_items, 1 );
        pybind11::gil_scoped_release release;
        for( const auto i : Range{ nb_elements } )
        {
            Type value{};
            for( const auto k : LRange{ nb_items } )
            {
                Traits::set_item(
                    value, k, copy[static_cast< size_t >( i ) * nb_items + k] );
            }
            attribute.set_value( i, std::move( value ) );
        }
    }

    template < typename type >
    void python_attribute_type_classes(
        pybind11::module& module, const std::string& typestr )
    {
        const auto read_name = absl::StrCat( "ReadOnlyAttribute", typestr );
        pybind11::class_< ReadOnlyAttribute< type >, AttributeBase,
            std::shared_ptr< ReadOnlyAttribute< type > > >( module,
            read_name.c_str(), "Attribute whose values can only be read" )
            .def(
                "value",
                []( const ReadOnlyAttribute< type >& attribute,
                    index_t element ) -> const type& {
                    // Only the variable attributes have a size: constant
                    // attributes have the same value for all elements and
                    // sparse attributes return their default value.
                    if( const auto* variable =
                            dynamic_cast< const VariableAttribute< type >* >(
                                &attribute ) )
                    {
                        check_index(
                            "value", "element", element, variable->size() );
                    }
                    return attribute.value( element );
                },
                pybind11::arg( "element" ),
                "Return the value of the element at the given index. Raise "
                "IndexError if a variable attribute has no such element. To "
                "read every element, call values_array() on a variable "
                "attribute: one numpy call instead of a Python loop" );
        const auto constant_name = absl::StrCat( "ConstantAttribute", typestr );
        pybind11::class_< ConstantAttribute< type >, ReadOnlyAttribute< type >,
            std::shared_ptr< ConstantAttribute< type > > >( module,
            constant_name.c_str(),
            "Attribute with the same value for all the elements" )
            .def( "constant_value",
                static_cast< const type& (ConstantAttribute< type >::*) ()
                        const >( &ConstantAttribute< type >::value ),
                "Return the value shared by all the elements" )
            .def( "set_value", &ConstantAttribute< type >::set_value,
                pybind11::arg( "value" ),
                "Set the value shared by all the elements" )
            .def( "default_value", &ConstantAttribute< type >::default_value,
                "Return the value shared by all the elements (same as "
                "constant_value)" );
        const auto variable_name = absl::StrCat( "VariableAttribute", typestr );
        pybind11::class_< VariableAttribute< type >, ReadOnlyAttribute< type >,
            std::shared_ptr< VariableAttribute< type > > >( module,
            variable_name.c_str(), "Attribute storing one value per element" )
            .def(
                "set_value",
                []( VariableAttribute< type >& attribute, index_t element,
                    type value ) {
                    check_index(
                        "set_value", "element", element, attribute.size() );
                    attribute.set_value( element, std::move( value ) );
                },
                pybind11::arg( "element" ), pybind11::arg( "value" ),
                "Set the value of the element at the given index. Raise "
                "IndexError if there is no such element. To set every "
                "element, call set_values_array(values) once instead of "
                "looping" )
            .def( "default_values", &VariableAttribute< type >::default_values,
                "Return the default value and the no-value marker of the "
                "attribute" )
            .def( "values_array", &attribute_values_array< type >,
                "Return the values of all the elements as a new numpy array: "
                "shape (n,) for a value that is a number or a boolean "
                "(dtype bool, int32, uint32, float32 or float64 as the type "
                "of the attribute) and shape (n, k) of float64 for an "
                "attribute whose values are arrays or vectors of k floats. "
                "The array is a copy: later changes of the attribute do not "
                "modify it. Prefer it to value(i) in a Python loop" )
            .def( "set_values_array", &attribute_set_values_array< type >,
                pybind11::arg( "values" ),
                "Set the values of all the elements from a numpy array of "
                "the same layout as values_array (n is the number of "
                "elements of the attribute): booleans for a boolean "
                "attribute, integers of any dtype that fit the type of the "
                "attribute for an integer one and floats or integers of any "
                "dtype for a float one or one whose values are arrays or "
                "vectors of k floats. Values are converted to the type of the "
                "attribute: they are rounded to the nearest float32 for a "
                "float attribute (integers above 2**24 lose precision, a "
                "finite value too large for a float32 is rejected, infinities "
                "and NaN are kept) and integers above 2**53 lose precision "
                "in a double, array or vector attribute. An empty array, "
                "whatever its dtype and shape (for example []), is accepted if "
                "the attribute has no element. Raise ValueError if the array "
                "has another shape or dtype, or a value that does not fit the "
                "type, in which case the attribute is not modified. Prefer it "
                "to set_value(i, v) in a Python loop" );
        const auto sparse_name = absl::StrCat( "SparseAttribute", typestr );
        pybind11::class_< SparseAttribute< type >, ReadOnlyAttribute< type >,
            std::shared_ptr< SparseAttribute< type > > >( module,
            sparse_name.c_str(),
            "Attribute storing only the values different from the default "
            "one" )
            .def( "set_value", &SparseAttribute< type >::set_value,
                pybind11::arg( "element" ), pybind11::arg( "value" ),
                "Set the value of the element at the given index" )
            .def( "default_values", &SparseAttribute< type >::default_values,
                "Return the default value and the no-value marker of the "
                "attribute" );
    }

    template < typename type >
    void python_attribute_values_class(
        pybind11::module& module, const std::string& typestr )
    {
        const auto values_name = absl::StrCat( "AttributeValues", typestr );
        pybind11::class_< AttributeValues< type > > values( module,
            values_name.c_str(),
            "Default value and no-value marker of an attribute" );
        values.def( pybind11::init<>(),
            "Build values with the default value of the type and no no-value" );
        def_readwrite_named( values, "default_value",
            &AttributeValues< type >::default_value,
            "Value given to the elements which are not explicitly set" );
        def_readwrite_named( values, "no_value",
            &AttributeValues< type >::no_value,
            "Value meaning that an element has no value" );
    }

    template < template < typename > class Attribute, typename type >
    void python_attribute_creation_from_default_value(
        pybind11::class_< AttributeManager >& manager, const std::string& name )
    {
        manager.def(
            name.c_str(),
            []( AttributeManager& attribute_manager,
                std::string_view attribute_name, type default_value,
                AttributeProperties properties ) {
                AttributeValues< type > values;
                values.default_value = std::move( default_value );
                return attribute_manager.create_attribute< Attribute, type >(
                    attribute_name, std::move( values ), properties );
            },
            pybind11::arg( "attribute_name" ), pybind11::arg( "default_value" ),
            pybind11::arg_v(
                "properties", AttributeProperties{}, "AttributeProperties()" ),
            "Create an attribute from its name and default value and return "
            "its uuid" );
    }

    template < template < typename > class Attribute, typename type >
    void python_attribute_kind( pybind11::class_< AttributeManager >& manager,
        const std::string& kind,
        const std::string& suffix )
    {
        const auto create_suffix =
            absl::StrCat( "create_attribute_", kind, "_", suffix );
        manager.def( create_suffix.c_str(),
            static_cast< geode::uuid ( AttributeManager::* )( std::string_view,
                AttributeValues< type >, AttributeProperties ) >(
                &AttributeManager::create_attribute< Attribute, type > ),
            pybind11::arg( "attribute_name" ),
            pybind11::arg( "default_values" ), pybind11::arg( "properties" ),
            "Create an attribute from its name, default values and "
            "properties and return its uuid" );
        manager.def( create_suffix.c_str(),
            static_cast< void ( AttributeManager::* )( std::string_view,
                const uuid&, AttributeValues< type >, AttributeProperties ) >(
                &AttributeManager::create_attribute< Attribute, type > ),
            pybind11::arg( "attribute_name" ), pybind11::arg( "attribute_id" ),
            pybind11::arg( "default_values" ), pybind11::arg( "properties" ),
            "Create an attribute with the given uuid from its name, default "
            "values and properties" );
        python_attribute_creation_from_default_value< Attribute, type >(
            manager, create_suffix );
        const auto find_suffix =
            absl::StrCat( "find_attribute_", kind, "_", suffix );
        manager.def( find_suffix.c_str(),
            static_cast< std::shared_ptr< Attribute< type > > (
                AttributeManager::* )( const geode::uuid& ) >(
                &AttributeManager::find_attribute< Attribute, type > ),
            pybind11::arg( "attribute_id" ),
            "Return the attribute with the given id. Raise an error if it "
            "does not exist or is not of this kind and type" );
        const auto time_step_suffix =
            absl::StrCat( "create_time_step_attribute_", kind, "_", suffix );
        manager.def( time_step_suffix.c_str(),
            &AttributeManager::create_time_step_attribute< Attribute, type >,
            pybind11::arg( "attribute_name" ), pybind11::arg( "time" ),
            pybind11::arg( "default_values" ), pybind11::arg( "properties" ),
            "Create an attribute which is the step at the given time of the "
            "time series called attribute_name and return its uuid" );
    }

    template < typename type >
    void python_attribute_manager_type(
        pybind11::class_< AttributeManager >& manager,
        const std::string& suffix )
    {
        const auto read_suffix =
            absl::StrCat( "find_read_only_attribute_", suffix );
        manager.def( read_suffix.c_str(),
            &AttributeManager::find_read_only_attribute< type >,
            pybind11::arg( "attribute_id" ),
            "Return the attribute with the given id as a read-only "
            "attribute. Raise an error if it does not exist or has another "
            "type" );
        python_attribute_kind< ConstantAttribute, type >(
            manager, "constant", suffix );
        python_attribute_kind< VariableAttribute, type >(
            manager, "variable", suffix );
        python_attribute_kind< SparseAttribute, type >(
            manager, "sparse", suffix );
    }

    /*!
     * Raise IndexError if the element is out of range of a variable attribute.
     * Only the variable attributes have a size: constant attributes have the
     * same value for all elements and sparse attributes return their default
     * value.
     */
    template < typename type >
    void check_variable_attribute_element( std::string_view name,
        const ReadOnlyAttribute< type >& attribute,
        index_t element )
    {
        if( const auto* variable =
                dynamic_cast< const VariableAttribute< type >* >( &attribute ) )
        {
            check_index( name, "element", element, variable->size() );
        }
    }

    template < typename type >
    void python_attribute_time_series_class(
        pybind11::module& module, const std::string& typestr )
    {
        const auto name = absl::StrCat( "AttributeTimeSeries", typestr );
        pybind11::class_< AttributeTimeSeries< type > >( module, name.c_str(),
            "Values of the attributes of a time series, ordered by time" )
            .def( pybind11::init< const AttributeManager&, std::string_view >(),
                pybind11::arg( "manager" ), pybind11::arg( "name" ),
                "Gather the steps of the time series called name in manager" )
            .def( "nb_time_steps", &AttributeTimeSeries< type >::nb_time_steps,
                "Return the number of time steps" )
            .def(
                "time",
                []( const AttributeTimeSeries< type >& series, index_t step ) {
                    check_index( "time", "step", step, series.nb_time_steps() );
                    return series.time( step );
                },
                pybind11::arg( "step" ),
                "Return the time of the step (steps are ordered by time). "
                "Raise IndexError if the step is not in [0, nb_time_steps)" )
            .def(
                "step_attribute",
                []( const AttributeTimeSeries< type >& series,
                    index_t step ) -> const ReadOnlyAttribute< type >& {
                    check_index( "step_attribute", "step", step,
                        series.nb_time_steps() );
                    return series.step_attribute( step );
                },
                pybind11::return_value_policy::reference_internal,
                pybind11::arg( "step" ),
                "Return the attribute of the step. Raise IndexError if the "
                "step is not in [0, nb_time_steps)" )
            .def(
                "value",
                []( const AttributeTimeSeries< type >& series, index_t step,
                    index_t element ) -> const type& {
                    check_index(
                        "value", "step", step, series.nb_time_steps() );
                    check_variable_attribute_element(
                        "value", series.step_attribute( step ), element );
                    return series.value( step, element );
                },
                pybind11::arg( "step" ), pybind11::arg( "element" ),
                "Return the value of the element at the step. Raise "
                "IndexError if the step is not in [0, nb_time_steps) or the "
                "element is out of range of a variable step attribute. To "
                "read every element of a variable step, call "
                "step_attribute(step).values_array() instead of a Python "
                "loop" )
            .def(
                "element_values",
                []( const AttributeTimeSeries< type >& series,
                    index_t element ) {
                    for( const auto step : Range{ series.nb_time_steps() } )
                    {
                        check_variable_attribute_element( "element_values",
                            series.step_attribute( step ), element );
                    }
                    return series.element_values( element );
                },
                pybind11::arg( "element" ),
                "Return the values of the element at all the steps. Raise "
                "IndexError if the element is out of range of a variable "
                "step attribute. To read every element at every step, call "
                "step_attribute(step).values_array() for each variable step "
                "instead of a Python loop over the elements" );
    }
} // namespace geode
