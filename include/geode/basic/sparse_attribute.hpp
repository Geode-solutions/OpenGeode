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
#include <typeinfo>

#include <absl/container/flat_hash_map.h>

#include <bitsery/bitsery.h>
#include <bitsery/brief_syntax.h>
#include <bitsery/brief_syntax/vector.h>
#include <bitsery/ext/inheritance.h>
#include <bitsery/ext/std_map.h>

#include <geode/basic/algorithm.hpp>
#include <geode/basic/attribute.hpp>
#include <geode/basic/attribute_utils.hpp>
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
     * Attribute storing a value only for the elements that were set or
     * modified, the other ones having the default value
     */
    template < typename T >
    class SparseAttribute : public ReadOnlyAttribute< T >
    {
        friend class bitsery::Access;

    public:
        SparseAttribute( AttributeValues< T > default_values,
            std::string_view name,
            AttributeProperties properties,
            AttributeBase::AttributeKey /*key*/ )
            : SparseAttribute(
                  std::move( default_values ), name, std::move( properties ) )
        {
        }

        [[nodiscard]] const T& value( index_t element ) const override
        {
            const auto value_it = values_.find( element );
            if( value_it != values_.end() )
            {
                return value_it->second;
            }
            return default_values_.default_value;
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

        /*!
         * Set the value of the element at the given index
         */
        void set_value( index_t element, T value )
        {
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
            auto [value_it, _] =
                values_.emplace( element, default_values_.default_value );
            modifier( value_it->second );
        }

    public:
        void compute_value( index_t from_element,
            index_t to_element,
            AttributeBase::AttributeKey /*key*/ ) override
        {
            set_value_or_erase( to_element, value( from_element ) );
        }

        void compute_value( const AttributeLinearInterpolation& interpolation,
            index_t to_element,
            AttributeBase::AttributeKey /*key*/ ) override
        {
            set_value_or_erase(
                to_element, interpolation.compute_value( *this ) );
        }

    private:
        SparseAttribute( AttributeValues< T > default_values,
            std::string_view name,
            AttributeProperties properties )
            : ReadOnlyAttribute< T >( name, std::move( properties ) ),
              default_values_( std::move( default_values ) )
        {
            values_.reserve( 10 );
        }

        SparseAttribute( std::string_view name )
            : ReadOnlyAttribute< T >( name, AttributeProperties{} )
        {
        }

        SparseAttribute()
            : ReadOnlyAttribute< T >( "default", AttributeProperties{} )
        {
        }

        template < typename Archive >
        void serialize( Archive& serializer )
        {
            serializer.ext( *this,
                Growable< Archive, SparseAttribute< T > >{
                    { []( Archive& archive, SparseAttribute< T >& attribute ) {
                         archive.ext(
                             attribute, bitsery::ext::BaseClass<
                                            ReadOnlyAttribute< T > >{} );
                         T old_default_value;
                         archive( old_default_value );
                         attribute.default_values_.default_value =
                             old_default_value;
                         attribute.default_values_.no_value = old_default_value;
                         archive.ext( attribute.values_,
                             bitsery::ext::StdMap{
                                 attribute.values_.max_size() },
                             []( Archive& archive2, index_t& i, T& item ) {
                                 archive2.value4b( i );
                                 archive2( item );
                             } );
                     },
                        []( Archive& archive,
                            SparseAttribute< T >& attribute ) {
                            archive.ext(
                                attribute, bitsery::ext::BaseClass<
                                               ReadOnlyAttribute< T > >{} );
                            archive( attribute.default_values_ );
                            archive.ext( attribute.values_,
                                bitsery::ext::StdMap{
                                    attribute.values_.max_size() },
                                []( Archive& archive2, index_t& i, T& item ) {
                                    archive2.value4b( i );
                                    archive2( item );
                                } );
                        } } } );
            values_.reserve( 10 );
        }

        void resize(
            index_t size, AttributeBase::AttributeKey /*key*/ ) override
        {
            absl::erase_if( values_, [size]( const auto& value ) {
                return value.first >= size;
            } );
        }

        void reserve(
            index_t /*unused*/, AttributeBase::AttributeKey /*key*/ ) override
        {
            // Only non default values are stored, the number of elements
            // does not tell how many will be needed.
        }

        void delete_elements( const std::vector< bool >& to_delete,
            AttributeBase::AttributeKey /*key*/ ) override
        {
            std::vector< index_t > kept_elements;
            kept_elements.reserve( values_.size() );
            for( const auto& [element, value] : values_ )
            {
                if( element < to_delete.size() && !to_delete[element]
                    && value != default_values_.default_value )
                {
                    kept_elements.push_back( element );
                }
            }
            absl::c_sort( kept_elements );
            auto old_values = std::move( values_ );
            values_ = decltype( values_ )();
            values_.reserve( kept_elements.size() );
            index_t nb_deleted{ 0 };
            index_t current{ 0 };
            for( const auto element : kept_elements )
            {
                for( ; current < element; current++ )
                {
                    if( to_delete[current] )
                    {
                        nb_deleted++;
                    }
                }
                values_.emplace( element - nb_deleted,
                    std::move( old_values.at( element ) ) );
            }
        }

        void permute_elements( absl::Span< const index_t > permutation,
            AttributeBase::AttributeKey /*key*/ ) override
        {
            const auto old2new = old2new_permutation( permutation );
            auto old_values = std::move( values_ );
            values_ = decltype( values_ )();
            values_.reserve( old_values.size() );
            for( auto& [index, value] : old_values )
            {
                if( index < old2new.size() )
                {
                    values_.emplace( old2new[index], std::move( value ) );
                }
            }
        }

        [[nodiscard]] std::shared_ptr< AttributeBase > clone(
            AttributeBase::AttributeKey /*key*/ ) const override
        {
            std::shared_ptr< SparseAttribute< T > > attribute{
                new SparseAttribute< T >{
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
                dynamic_cast< const SparseAttribute< T >& >( attribute );
            default_values_ = typed_attribute.default_values_;
            values_.clear();
            for( const auto& [element, value] : typed_attribute.values_ )
            {
                if( element < nb_elements
                    && value != default_values_.default_value )
                {
                    values_.emplace( element, value );
                }
            }
        }

        [[nodiscard]] std::shared_ptr< AttributeBase > extract(
            absl::Span< const index_t > old2new,
            index_t nb_elements,
            AttributeBase::AttributeKey /*key*/ ) const override
        {
            std::shared_ptr< SparseAttribute< T > > attribute{
                new SparseAttribute< T >{
                    default_values_, this->name().value(), this->properties() }
            };
            IdentifierBuilder builder{ *attribute };
            builder.set_id( this->id() );
            for( const auto& [element, value] : values_ )
            {
                if( element >= old2new.size()
                    || value == default_values_.default_value )
                {
                    continue;
                }
                const auto new_index = old2new[element];
                if( new_index == NO_ID )
                {
                    continue;
                }
                OpenGeodeBasicException::check_exception(
                    new_index < nb_elements, nullptr,
                    OpenGeodeException::TYPE::data,
                    "[SparseAttribute::extract] The given mapping "
                    "contains values that go beyond the given number of "
                    "elements." );
                attribute->values_.emplace( new_index, value );
            }
            return attribute;
        }

        [[nodiscard]] std::shared_ptr< AttributeBase > extract(
            const GenericMapping< index_t >& old2new_mapping,
            index_t nb_elements,
            AttributeBase::AttributeKey /*key*/ ) const override
        {
            std::shared_ptr< SparseAttribute< T > > attribute{
                new SparseAttribute< T >{
                    default_values_, this->name().value(), this->properties() }
            };
            IdentifierBuilder builder{ *attribute };
            builder.set_id( this->id() );
            for( const auto& [element, value] : values_ )
            {
                if( value == default_values_.default_value
                    || !old2new_mapping.has_mapping_input( element ) )
                {
                    continue;
                }
                for( const auto new_index : old2new_mapping.in2out( element ) )
                {
                    OpenGeodeBasicException::check_exception(
                        new_index < nb_elements, nullptr,
                        OpenGeodeException::TYPE::data,
                        "[SparseAttribute::extract] The given mapping "
                        "contains values that go beyond the given number "
                        "of elements." );
                    attribute->values_.emplace( new_index, value );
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
                const auto& value = from.value( in );
                for( const auto new_index : outs )
                {
                    set_value_or_erase( new_index, value );
                }
            }
        }

    private:
        void set_value_or_erase( index_t element, T value )
        {
            if( value == default_values_.default_value )
            {
                values_.erase( element );
            }
            else
            {
                values_[element] = std::move( value );
            }
        }

    private:
        AttributeValues< T > default_values_;
        absl::flat_hash_map< index_t, T > values_{};
    };
} // namespace geode
