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

#include <memory>
#include <string_view>

#include <bitsery/bitsery.h>
#include <bitsery/brief_syntax.h>
#include <bitsery/brief_syntax/vector.h>
#include <bitsery/ext/inheritance.h>

#include <geode/basic/algorithm.hpp>
#include <geode/basic/attribute.hpp>
#include <geode/basic/common.hpp>
#include <geode/basic/growable.hpp>
#include <geode/basic/identifier_builder.hpp>
#include <geode/basic/mapping.hpp>
#include <geode/basic/passkey.hpp>
#include <geode/basic/permutation.hpp>

namespace geode
{
    class AttributeManager;
} // namespace geode

namespace geode
{
    /*!
     * Attribute storing one value per element
     */
    template < typename T >
    class VariableAttribute : public ReadOnlyAttribute< T >
    {
        friend class bitsery::Access;

    public:
        VariableAttribute( AttributeValues< T > default_values,
            std::string_view name,
            AttributeProperties properties,
            AttributeBase::AttributeKey /*key*/ )
            : VariableAttribute(
                  std::move( default_values ), name, std::move( properties ) )
        {
        }

        [[nodiscard]] const T& value( index_t element ) const override
        {
            OpenGeodeBasicException::check_assertion( element < values_.size(),
                "[VariableAttribute::value] Invalid element ", element );
            return values_[element];
        }

        [[nodiscard]] bool has_value( index_t element ) const override
        {
            const auto& no_value = default_values_.no_value;
            if( !no_value )
            {
                return true;
            }
            if constexpr( std::is_floating_point_v< T > )
            {
                if( std::isnan( no_value.value() ) )
                {
                    return !std::isnan( value( element ) );
                }
            }
            else if constexpr( std::is_class_v< T > )
            {
                // A no_value which is not equal to itself (e.g. a vector of
                // NaN) matches any element not equal to itself
                if( no_value.value() != no_value.value() )
                {
                    const auto& element_value = value( element );
                    return !( element_value != element_value );
                }
            }
            return value( element ) != no_value.value();
        }

        void set_value( index_t element, T value )
        {
            OpenGeodeBasicException::check_assertion( element < values_.size(),
                "[VariableAttribute::set_value] Invalid element ", element );
            values_[element] = std::move( value );
        }

        /*!
         * Return the default value and the no-value marker of the attribute
         */
        [[nodiscard]] const AttributeValues< T >& default_values() const
        {
            return default_values_;
        }

        template < typename Modifier >
        void modify_value( index_t element, Modifier modifier )
        {
            modifier( values_[element] );
        }

        [[nodiscard]] index_t size() const
        {
            return values_.size();
        }

    public:
        void compute_value( index_t from_element,
            index_t to_element,
            AttributeBase::AttributeKey /*key*/ ) override
        {
            set_value( to_element, value( from_element ) );
        }

        void compute_value( const AttributeLinearInterpolation& interpolation,
            index_t to_element,
            AttributeBase::AttributeKey /*key*/ ) override
        {
            set_value( to_element, interpolation.compute_value( *this ) );
        }

    protected:
        VariableAttribute( AttributeValues< T > default_values,
            std::string_view name,
            AttributeProperties properties )
            : ReadOnlyAttribute< T >( name, std::move( properties ) ),
              default_values_( std::move( default_values ) )
        {
            values_.reserve( 10 );
        }

        VariableAttribute( std::string_view name )
            : ReadOnlyAttribute< T >( name, AttributeProperties{} ) {};

        VariableAttribute()
            : ReadOnlyAttribute< T >( "default", AttributeProperties{} ) {};

        template < typename Archive >
        static void serialize_values(
            Archive& archive, std::vector< T >& values )
        {
            if constexpr( std::is_arithmetic_v< T > )
            {
                // Same layout as per item serialization, but in bulk
                archive.template container< sizeof( T ) >(
                    values, values.max_size() );
            }
            else
            {
                archive.container( values, values.max_size(),
                    []( Archive& archive2, T& item ) {
                        archive2( item );
                    } );
            }
        }

        template < typename Archive >
        void serialize( Archive& serializer )
        {
            serializer.ext( *this,
                Growable< Archive, VariableAttribute< T > >{
                    { []( Archive& archive,
                          VariableAttribute< T >& attribute ) {
                         T old_value;
                         archive.ext(
                             attribute, bitsery::ext::BaseClass<
                                            ReadOnlyAttribute< T > >{} );
                         archive( old_value );
                         attribute.default_values_.default_value = old_value;
                         attribute.default_values_.no_value = old_value;
                         serialize_values( archive, attribute.values_ );
                     },
                        []( Archive& archive,
                            VariableAttribute< T >& attribute ) {
                            archive.ext(
                                attribute, bitsery::ext::BaseClass<
                                               ReadOnlyAttribute< T > >{} );
                            archive( attribute.default_values_ );
                            serialize_values( archive, attribute.values_ );
                        } } } );
            values_.reserve( 10 );
        }

        void resize(
            index_t size, AttributeBase::AttributeKey /*key*/ ) override
        {
            if( size > values_.capacity() )
            {
                values_.reserve(
                    std::max< size_t >( size, values_.capacity() * 2 ) );
            }
            values_.resize( size, default_values_.default_value );
        }

        void reserve(
            index_t capacity, AttributeBase::AttributeKey /*key*/ ) override
        {
            values_.reserve( capacity );
        }

        void delete_elements( const std::vector< bool >& to_delete,
            AttributeBase::AttributeKey /*key*/ ) override
        {
            delete_vector_elements( to_delete, values_ );
        }

        void permute_elements( absl::Span< const index_t > permutation,
            AttributeBase::AttributeKey /*key*/ ) override
        {
            permute( values_, permutation );
        }

        [[nodiscard]] std::shared_ptr< AttributeBase > clone(
            AttributeBase::AttributeKey /*key*/ ) const override
        {
            std::shared_ptr< VariableAttribute< T > > attribute{
                new VariableAttribute< T >{
                    default_values_, this->name().value(), this->properties() }
            };
            IdentifierBuilder builder{ *attribute };
            builder.set_id( this->id() );
            attribute->values_ = values_;
            return attribute;
        }

        void copy( const AttributeBase& attribute,
            index_t nb_elements,
            AttributeBase::AttributeKey /*key*/ ) override
        {
            const auto& typed_attribute =
                dynamic_cast< const VariableAttribute< T >& >( attribute );
            default_values_ = typed_attribute.default_values_;
            const auto nb_copied = std::min< size_t >(
                nb_elements, typed_attribute.values_.size() );
            values_.assign( typed_attribute.values_.begin(),
                typed_attribute.values_.begin() + nb_copied );
            values_.resize( nb_elements, default_values_.default_value );
        }

        [[nodiscard]] std::shared_ptr< AttributeBase > extract(
            absl::Span< const index_t > old2new,
            index_t nb_elements,
            AttributeBase::AttributeKey /*key*/ ) const override
        {
            std::shared_ptr< VariableAttribute< T > > attribute{
                new VariableAttribute< T >{
                    default_values_, this->name().value(), this->properties() }
            };
            IdentifierBuilder builder{ *attribute };
            builder.set_id( this->id() );
            attribute->values_.resize(
                nb_elements, default_values_.default_value );
            for( const auto i : Indices{ old2new } )
            {
                const auto new_index = old2new[i];
                if( new_index != NO_ID )
                {
                    OpenGeodeBasicException::check_exception(
                        new_index < nb_elements, nullptr,
                        OpenGeodeException::TYPE::data,
                        "[VariableAttribute::extract] The given mapping "
                        "contains values (",
                        new_index,
                        ") that go beyond the given number "
                        "of elements (",
                        nb_elements, ")." );
                    attribute->set_value( new_index, value( i ) );
                }
            }
            return attribute;
        }

        [[nodiscard]] std::shared_ptr< AttributeBase > extract(
            const GenericMapping< index_t >& old2new_mapping,
            index_t nb_elements,
            AttributeBase::AttributeKey /*key*/ ) const override
        {
            std::shared_ptr< VariableAttribute< T > > attribute{
                new VariableAttribute< T >{
                    default_values_, this->name().value(), this->properties() }
            };
            IdentifierBuilder builder{ *attribute };
            builder.set_id( this->id() );
            attribute->values_.resize(
                nb_elements, default_values_.default_value );
            for( const auto& [input, outputs] : old2new_mapping.in2out_map() )
            {
                for( const auto new_index : outputs )
                {
                    OpenGeodeBasicException::check_exception(
                        new_index < nb_elements, nullptr,
                        OpenGeodeException::TYPE::data,
                        "[VariableAttribute::extract] The given mapping "
                        "contains values (",
                        new_index,
                        ") that go beyond the given number of elements (",
                        nb_elements, ")." );
                    attribute->set_value( new_index, value( input ) );
                }
            }
            return attribute;
        }

        void import( const GenericMapping< index_t >& old2new_mapping,
            const std::shared_ptr< AttributeBase >& from,
            AttributeBase::AttributeKey /*key*/ ) override
        {
            import( old2new_mapping,
                dynamic_cast< const ReadOnlyAttribute< T >& >( *from ) );
        }

        void import( const GenericMapping< index_t >& old2new_mapping,
            const ReadOnlyAttribute< T >& from )
        {
            for( const auto& [in, outs] : old2new_mapping.in2out_map() )
            {
                for( const auto new_index : outs )
                {
                    OpenGeodeBasicException::check_exception(
                        new_index < values_.size(), nullptr,
                        OpenGeodeException::TYPE::data,
                        "[VariableAttribute::import] The given mapping "
                        "contains values that go beyond the number of "
                        "elements." );
                    this->set_value( new_index, from.value( in ) );
                }
            }
        }

    private:
        AttributeValues< T > default_values_;
        std::vector< T > values_{};
    };

    /*!
     * Attribute storing one value per element
     */
    // Boolean specialization: it avoids the custom storage used by the STL
    // for std::vector of bool.
    template <>
    class VariableAttribute< bool > : public ReadOnlyAttribute< bool >
    {
        friend class bitsery::Access;

    public:
        VariableAttribute( AttributeValues< bool > default_value,
            std::string_view name,
            AttributeProperties properties,
            AttributeBase::AttributeKey /*key*/ )
            : VariableAttribute( default_value, name, std::move( properties ) )
        {
        }

        [[nodiscard]] const bool& value( index_t element ) const override
        {
            return reinterpret_cast< const bool& >( values_[element] );
        }

        [[nodiscard]] bool has_value( index_t element ) const override
        {
            const auto& no_value = default_values_.no_value;
            if( !no_value )
            {
                return true;
            }
            return value( element ) != no_value.value();
        }

        void set_value( index_t element, bool value )
        {
            OpenGeodeBasicException::check_assertion( element < values_.size(),
                "[VariableAttribute::set_value] Invalid element ", element );
            values_[element] = value;
        }

        /*!
         * Return the default value and the no-value marker of the attribute
         */
        [[nodiscard]] const AttributeValues< bool >& default_values() const
        {
            return default_values_;
        }

        template < typename Modifier >
        void modify_value( index_t element, Modifier modifier )
        {
            modifier( reinterpret_cast< bool& >( values_[element] ) );
        }

        [[nodiscard]] index_t size() const
        {
            return values_.size();
        }

    public:
        void compute_value( index_t from_element,
            index_t to_element,
            AttributeBase::AttributeKey /*key*/ ) override
        {
            set_value( to_element, value( from_element ) );
        }

        void compute_value( const AttributeLinearInterpolation& interpolation,
            index_t to_element,
            AttributeBase::AttributeKey /*key*/ ) override
        {
            set_value( to_element, interpolation.compute_value( *this ) );
        }

    protected:
        VariableAttribute( AttributeValues< bool > default_values,
            std::string_view name,
            AttributeProperties properties )
            : ReadOnlyAttribute< bool >( name, std::move( properties ) ),
              default_values_( default_values )
        {
            values_.reserve( 10 );
        }

        VariableAttribute( std::string_view name )
            : ReadOnlyAttribute< bool >( name, AttributeProperties{} ) {};

        VariableAttribute()
            : ReadOnlyAttribute< bool >( "default", AttributeProperties{} )
        {
        }

        template < typename Archive >
        void serialize( Archive& serializer )
        {
            serializer.ext( *this,
                Growable< Archive, VariableAttribute< bool > >{
                    { []( Archive& archive,
                          VariableAttribute< bool >& attribute ) {
                         bool old_value;
                         archive.ext(
                             attribute, bitsery::ext::BaseClass<
                                            ReadOnlyAttribute< bool > >{} );
                         archive.value1b( old_value );
                         attribute.default_values_.default_value = old_value;
                         archive.container1b(
                             attribute.values_, attribute.values_.max_size() );
                     },
                        []( Archive& archive,
                            VariableAttribute< bool >& attribute ) {
                            archive.ext(
                                attribute, bitsery::ext::BaseClass<
                                               ReadOnlyAttribute< bool > >{} );
                            archive( attribute.default_values_ );
                            archive.container1b( attribute.values_,
                                attribute.values_.max_size() );
                        } } } );
            // Values read from a file may not be valid booleans
            for( auto& value : values_ )
            {
                value = static_cast< unsigned char >( value != 0 );
            }
            values_.reserve( 10 );
        }

        void resize(
            index_t size, AttributeBase::AttributeKey /*key*/ ) override
        {
            if( size > values_.capacity() )
            {
                values_.reserve(
                    std::max< size_t >( size, values_.capacity() * 2 ) );
            }
            values_.resize( size,
                static_cast< unsigned char >( default_values_.default_value ) );
        }

        void reserve(
            index_t capacity, AttributeBase::AttributeKey /*key*/ ) override
        {
            values_.reserve( capacity );
        }

        void delete_elements( const std::vector< bool >& to_delete,
            AttributeBase::AttributeKey /*key*/ ) override
        {
            delete_vector_elements( to_delete, values_ );
        }

        void permute_elements( absl::Span< const index_t > permutation,
            AttributeBase::AttributeKey /*key*/ ) override
        {
            permute( values_, permutation );
        }

        [[nodiscard]] std::shared_ptr< AttributeBase > clone(
            AttributeBase::AttributeKey /*key*/ ) const override
        {
            std::shared_ptr< VariableAttribute< bool > > attribute{
                new VariableAttribute< bool >{
                    default_values_, this->name().value(), this->properties() }
            };
            IdentifierBuilder builder{ *attribute };
            builder.set_id( this->id() );
            attribute->values_ = values_;
            return attribute;
        }

        void copy( const AttributeBase& attribute,
            index_t nb_elements,
            AttributeBase::AttributeKey /*key*/ ) override
        {
            const auto& typed_attribute =
                dynamic_cast< const VariableAttribute< bool >& >( attribute );
            default_values_ = typed_attribute.default_values_;
            const auto nb_copied = std::min< size_t >(
                nb_elements, typed_attribute.values_.size() );
            values_.assign( typed_attribute.values_.begin(),
                typed_attribute.values_.begin() + nb_copied );
            values_.resize( nb_elements,
                static_cast< unsigned char >( default_values_.default_value ) );
        }

        [[nodiscard]] std::shared_ptr< AttributeBase > extract(
            absl::Span< const index_t > old2new,
            index_t nb_elements,
            AttributeBase::AttributeKey /*key*/ ) const override
        {
            std::shared_ptr< VariableAttribute< bool > > attribute{
                new VariableAttribute< bool >{
                    default_values_, this->name().value(), this->properties() }
            };
            IdentifierBuilder builder{ *attribute };
            builder.set_id( this->id() );
            attribute->values_.resize( nb_elements,
                static_cast< unsigned char >( default_values_.default_value ) );
            for( const auto i : Indices{ old2new } )
            {
                const auto new_index = old2new[i];
                if( new_index != NO_ID )
                {
                    OpenGeodeBasicException::check_exception(
                        new_index < nb_elements, nullptr,
                        OpenGeodeException::TYPE::data,
                        "[VariableAttribute::extract] The given mapping "
                        "contains values (",
                        new_index,
                        ") that go beyond the given number "
                        "of elements (",
                        nb_elements, ")." );
                    attribute->set_value( new_index, value( i ) );
                }
            }
            return attribute;
        }

        [[nodiscard]] std::shared_ptr< AttributeBase > extract(
            const GenericMapping< index_t >& old2new_mapping,
            index_t nb_elements,
            AttributeBase::AttributeKey /*key*/ ) const override
        {
            std::shared_ptr< VariableAttribute< bool > > attribute{
                new VariableAttribute< bool >{
                    default_values_, this->name().value(), this->properties() }
            };
            IdentifierBuilder builder{ *attribute };
            builder.set_id( this->id() );
            attribute->values_.resize( nb_elements,
                static_cast< unsigned char >( default_values_.default_value ) );
            for( const auto& [in, outs] : old2new_mapping.in2out_map() )
            {
                for( const auto new_index : outs )
                {
                    OpenGeodeBasicException::check_exception(
                        new_index < nb_elements, nullptr,
                        OpenGeodeException::TYPE::data,
                        "[VariableAttribute::extract] The given mapping "
                        "contains values (",
                        new_index,
                        ") that go beyond the given number "
                        "of elements (",
                        nb_elements, ")." );
                    attribute->set_value( new_index, value( in ) );
                }
            }
            return attribute;
        }

        void import( const GenericMapping< index_t >& old2new_mapping,
            const std::shared_ptr< AttributeBase >& from,
            AttributeBase::AttributeKey /*key*/ ) override
        {
            import( old2new_mapping,
                dynamic_cast< const ReadOnlyAttribute< bool >& >( *from ) );
        }

        void import( const GenericMapping< index_t >& old2new_mapping,
            const ReadOnlyAttribute< bool >& from )
        {
            for( const auto& [in, outs] : old2new_mapping.in2out_map() )
            {
                for( const auto new_index : outs )
                {
                    OpenGeodeBasicException::check_exception(
                        new_index < values_.size(), nullptr,
                        OpenGeodeException::TYPE::data,
                        "[VariableAttribute::import] The given mapping "
                        "contains values that go beyond the number of "
                        "elements." );
                    this->set_value( new_index, from.value( in ) );
                }
            }
        }

    private:
        AttributeValues< bool > default_values_;
        std::vector< unsigned char > values_{};
    };
} // namespace geode
