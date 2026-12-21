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
#include <string>
#include <string_view>

#include <absl/container/fixed_array.h>
#include <absl/strings/str_cat.h>
#include <absl/synchronization/mutex.h>
#include <absl/types/span.h>

#include <geode/basic/attribute.hpp>
#include <geode/basic/common.hpp>
#include <geode/basic/identifier_builder.hpp>
#include <geode/basic/pimpl.hpp>
#include <geode/basic/uuid.hpp>

namespace geode
{
    /*!
     * Step of a time series: a time and the attribute holding its values
     */
    struct AttributeTimeStep
    {
        /*!
         * Time of the step
         */
        double time;
        /*!
         * Uuid of the attribute holding the values of the step
         */
        uuid attribute_id;
    };

    /*!
     * Container of the attributes of a set of elements (vertices, polygons...).
     * All the attributes have one value per element
     *
     * Each attribute is registered with an id and a name: it is retrieved by
     * its id, and attribute_ids_matching_name gives the ids of a name.
     */
    class opengeode_basic_api AttributeManager
    {
        OPENGEODE_DISABLE_COPY( AttributeManager );

    public:
        /*!
         * Build a manager without attributes nor elements
         */
        AttributeManager();
        AttributeManager( AttributeManager&& other ) noexcept;
        AttributeManager& operator=( AttributeManager&& other ) noexcept;
        ~AttributeManager();

        /*!
         * Recover the non-typed/generic Attribute from the attribute
         * id. This can be used when attribute type is not known in a
         * context.
         * @param[in] attribute_id The associated attribute id to look for.
         * @return nullptr if no attribute matches the given id.
         */
        [[nodiscard]] std::shared_ptr< AttributeBase > find_generic_attribute(
            const geode::uuid& attribute_id ) const
        {
            absl::ReaderMutexLock lock{ mutex() };
            return find_attribute_base( attribute_id );
        }

        /*!
         * Return the attribute with the given id as a read-only attribute
         * @param[in] attribute_id The id of the attribute to look for
         * @tparam T The type of the ReadOnlyAttribute element
         * @exception OpenGeodeException if no attribute has this id or if it
         * has another type
         */
        template < typename T >
        [[nodiscard]] std::shared_ptr< ReadOnlyAttribute< T > >
            find_read_only_attribute( const geode::uuid& attribute_id ) const
        {
            absl::ReaderMutexLock lock{ mutex() };
            auto attribute =
                std::dynamic_pointer_cast< ReadOnlyAttribute< T > >(
                    find_attribute_base( attribute_id ) );
            OpenGeodeBasicException::check_exception( attribute.get(), nullptr,
                OpenGeodeException::TYPE::data,
                "[AttributeManager::find_read_only_attribute] Could not find "
                "attribute "
                "with id :'",
                attribute_id.string(),
                "'. You have to create an attribute before using it. See "
                "create_attribute method and derived classes of "
                "ReadOnlyAttribute." );
            return attribute;
        }

        /*!
         * Return the attribute with the given id.
         * @exception OpenGeodeException if no attribute has this id or if it
         * is not of kind Attribute and type T (data error)
         */
        template < template < typename > class Attribute, typename T >
        [[nodiscard]] std::shared_ptr< Attribute< T > > find_attribute(
            const geode::uuid& attribute_id )
        {
            absl::ReaderMutexLock lock{ mutex() };
            auto attribute = std::dynamic_pointer_cast< Attribute< T > >(
                find_attribute_base( attribute_id ) );
            OpenGeodeBasicException::check_exception( attribute.get(), nullptr,
                OpenGeodeException::TYPE::data,
                "[AttributeManager::find_attribute] Could not find attribute "
                "with id :  '",
                attribute_id.string(),
                "'. You have to create an attribute before using it. See "
                "create_attribute method and derived classes of "
                "ReadOnlyAttribute." );
            return attribute;
        }

        /*!
         * Create an attribute with the given uuid from its name, default values
         * and properties
         */
        template < template < typename > class Attribute, typename T >
        void create_attribute( std::string_view attribute_name,
            const geode::uuid& attribute_id,
            AttributeValues< T > default_values,
            AttributeProperties properties )
        {
            absl::MutexLock lock{ mutex() };
            create_attribute_unlocked< Attribute, T >( attribute_name,
                attribute_id, std::move( default_values ),
                std::move( properties ) );
        }

        /*!
         * Create an attribute from its name, default values and properties and
         * return its uuid
         */
        template < template < typename > class Attribute, typename T >
        [[nodiscard]] geode::uuid create_attribute(
            std::string_view attribute_name,
            AttributeValues< T > default_values,
            AttributeProperties properties )
        {
            geode::uuid attribute_id;
            create_attribute< Attribute, T >( attribute_name, attribute_id,
                std::move( default_values ), std::move( properties ) );
            return attribute_id;
        }

        /*!
         * Create an attribute which is the step at the given time of the time
         * series called attribute_name and return its uuid
         *
         * A time series is the set of attributes sharing a name and having a
         * time in their AttributeProperties.
         * @param[in] attribute_name The name of the series.
         * @param[in] time The time of this step, stored in properties.time.
         * @exception OpenGeodeException if time is not finite, if an
         * attribute with this name has no time, a different type or the same
         * time.
         */
        template < template < typename > class Attribute, typename T >
        [[nodiscard]] geode::uuid create_time_step_attribute(
            std::string_view attribute_name,
            double time,
            AttributeValues< T > default_values,
            AttributeProperties properties )
        {
            geode::uuid attribute_id;
            absl::MutexLock lock{ mutex() };
            check_new_time_step( attribute_name, time, typeid( T ).name() );
            properties.time = time;
            create_attribute_unlocked< Attribute, T >( attribute_name,
                attribute_id, std::move( default_values ),
                std::move( properties ) );
            return attribute_id;
        }

        /*!
         * Return the steps (time and attribute id) of the time series called
         * attribute_name, ordered by increasing time
         *
         * Empty if no attribute with this name has a time.
         */
        [[nodiscard]] std::vector< AttributeTimeStep > time_steps(
            std::string_view attribute_name ) const;

        /*!
         * Return the names of all the time series
         *
         * These are the distinct names of the attributes having a time.
         */
        [[nodiscard]] std::vector< std::string > time_series_names() const;

        /*!
         * Set the number of elements of all the attributes
         * @param[in] size The new attribute size
         */
        void resize( index_t size );

        /*!
         * Reserve memory for capacity elements
         * @param[in] capacity The new attribute capacity
         */
        void reserve( index_t capacity );

        /*!
         * Assign attribute value from other value in the same attribute
         * @param[in] from_element Attribute value to assign
         * @param[in] to_element Where the value is assign
         * @warning Only affect Attributes created with its AttributeProperties
         * assignable flag set to true
         */
        void assign_attribute_value( index_t from_element, index_t to_element );

        /*!
         * Copy attribute value from other value in the same attribute
         * @param[in] from_element Attribute value to assign
         * @param[in] to_element Where the value is assigned
         */
        void copy_attribute_value( index_t from_element, index_t to_element );

        /*!
         * Interpolate attribute value from other values in the same attribute
         * @param[in] interpolation Attribute interpolator
         * @param[in] to_element Where the value is assign
         * @warning Only affect Attributes created with its AttributeProperties
         * interpolable flag set to true
         */
        void interpolate_attribute_value(
            const AttributeLinearInterpolation& interpolation,
            index_t to_element );

        [[nodiscard]] bool has_assignable_attributes() const;

        [[nodiscard]] bool has_interpolable_attributes() const;

        /*!
         * Return the ids of all the attributes
         */
        [[nodiscard]] absl::FixedArray< geode::uuid > attribute_ids() const;

        /*!
         * Return true if an attribute has the given id
         */
        [[nodiscard]] bool attribute_exists( const geode::uuid& ) const;

        /*!
         * Delete the attribute with the given id, if it exists
         */
        void delete_attribute( const geode::uuid& );

        /*!
         * Create the attribute new_attribute_id as a copy of the attribute
         * attribute_id
         * @param[in] attribute_id The id of the attribute to copy.
         * @param[in] new_attribute_id The id to give to the new attribute.
         * @exception OpenGeodeException if attribute_id does not exist,
         * new_attribute_id already exists or attribute_id is a step of a time
         * series.
         */
        void copy_attribute( const geode::uuid& attribute_id,
            const geode::uuid& new_attribute_id );

        /*!
         * Return the C++ type id name of the values of the attribute (for
         * example "i" for int), or "undefined" if there is no such attribute
         */
        [[nodiscard]] std::string_view attribute_type(
            const geode::uuid& ) const;

        /*!
         * Replace all the properties of the attribute, time included
         * @warning The time is replaced too: passing properties with an empty
         * time removes the attribute from its time series.
         * @exception OpenGeodeException if the attribute does not exist, or if
         * the new time is not finite or is already used by another step of the
         * same time series.
         */
        void set_attribute_properties( geode::uuid attribute_id,
            const AttributeProperties& new_properties );

        /*!
         * Delete all the attributes and set the number of elements to 0
         */
        void clear();

        /*!
         * Remove all the elements of all the attributes, which are kept, and
         * set the number of elements to 0
         */
        void clear_attributes();

        /*!
         * Delete the elements e for which to_delete[e] is true and shift the
         * following ones. to_delete must have nb_elements() items
         * @param[in] to_delete a vector of size nb_elements().
         * If to_delete[e] is true, then the element e will be destroyed.
         */
        void delete_elements( const std::vector< bool >& to_delete );

        /*!
         * Permute attribute elements.
         * @param[in] permutation Vector of size @function nb_elements().
         * permutation[new_index] is the old index of the element moved to
         * new_index.
         */
        void permute_elements( absl::Span< const index_t > permutation );

        /*!
         * Return the number of elements of the attributes
         */
        [[nodiscard]] index_t nb_elements() const;

        /*!
         * Return the ids of the attributes called name, or std::nullopt if
         * there is none
         */
        [[nodiscard]] std::optional< std::vector< uuid > >
            attribute_ids_matching_name( std::string_view name ) const;

        void copy( const AttributeManager& attribute_manager );

        void import( const AttributeManager& attribute_manager,
            const GenericMapping< index_t >& old2new_mapping );

        void import( const AttributeManager& attribute_manager,
            const GenericMapping< index_t >& old2new_mapping,
            const uuid& attribute_id );

        /*!
         * Import the transferable attributes of another AttributeManager
         * using an old2new array (old2new[old_element] is the new element or
         * NO_ID). Same behavior as the GenericMapping import, without
         * building a GenericMapping for one-to-one mappings.
         */
        void import( const AttributeManager& attribute_manager,
            absl::Span< const index_t > old2new );

    private:
        template < template < typename > class Attribute, typename T >
        void create_attribute_unlocked( std::string_view attribute_name,
            const geode::uuid& attribute_id,
            AttributeValues< T > default_values,
            AttributeProperties properties )
        {
            OpenGeodeBasicException::check_exception(
                find_attribute_base( attribute_id ) == nullptr, nullptr,
                OpenGeodeException::TYPE::data,
                "[AttributeManager::create_attribute] Attribute with id '",
                attribute_id.string(), "' already exists." );
            std::shared_ptr< Attribute< T > > typed_attribute =
                std::make_unique< Attribute< T > >( std::move( default_values ),
                    attribute_name, std::move( properties ),
                    AttributeBase::AttributeKey{} );
            IdentifierBuilder builder{ *typed_attribute };
            builder.set_id( attribute_id );
            register_attribute( typed_attribute, attribute_id );
        }

        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& serializer );

        [[nodiscard]] absl::Mutex& mutex() const;

        /*!
         * Find the Attribute associated with the given id
         * regardless the content type
         * @param[in] id The attribute id to search for
         * @return The associated store. If the id was not found,
         * the shared pointer is empty.
         */
        [[nodiscard]] std::shared_ptr< AttributeBase > find_attribute_base(
            const geode::uuid& ) const;

        /*!
         * Register an Attribute to the given id.
         * The given id should not already exist in the manager.
         * @param[in] attribute The attribute to register
         * @param[in] id The associated id to the store
         */
        void register_attribute(
            std::shared_ptr< AttributeBase > attribute, const geode::uuid& );

        /*!
         * Check that a new step can be added to the time series.
         */
        void check_new_time_step( std::string_view attribute_name,
            double time,
            std::string_view type ) const;

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
} // namespace geode
