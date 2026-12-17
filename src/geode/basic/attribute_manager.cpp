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

#include <geode/basic/attribute_manager.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

#include <absl/container/flat_hash_map.h>
#include <absl/container/flat_hash_set.h>
#include <absl/container/linked_hash_map.h>

#include <bitsery/ext/std_map.h>
#include <bitsery/traits/string.h>

#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/pimpl_impl.hpp>

namespace geode
{
    class AttributeManager::Impl
    {
        using AttributesMap =
            absl::linked_hash_map< uuid, std::shared_ptr< AttributeBase > >;
        using AttributesMapElement = std::pair< const AttributesMap::key_type,
            AttributesMap::mapped_type >;

    public:
        std::shared_ptr< AttributeBase > find_attribute_base(
            const uuid &attribute_id ) const
        {
            const auto attribute_it = attributes_.find( attribute_id );
            if( attribute_it == attributes_.end() )
            {
                return nullptr;
            }
            OpenGeodeBasicException::check_exception(
                attribute_it->second->id() == attribute_id, nullptr,
                OpenGeodeException::TYPE::internal,
                "[AttributeManager::find_attribute_base] Attribute id "
                "mismatch, key is ",
                attribute_id.string(), " but attribute id is ",
                attribute_it->second->id().string(), " (name: ",
                attribute_it->second->name().value_or( "undefined" ),
                ", type: ", attribute_it->second->type(), ")" );
            return attribute_it->second;
        }

        void register_attribute( std::shared_ptr< AttributeBase > &attribute,
            const uuid &attribute_id,
            const AttributeBase::AttributeKey &key )
        {
            OpenGeodeBasicException::check_exception(
                attribute->id() == attribute_id, nullptr,
                OpenGeodeException::TYPE::data,
                "[AttributeManager::register_attribute] Attribute id "
                "mismatch, key is ",
                attribute_id.string(), " but given attribute id is ",
                attribute->id().string(),
                " (name: ", attribute->name().value_or( "undefined" ),
                ", type: ", attribute->type(), ")" );
            attribute->resize( nb_elements_, key );
            attributes_.emplace( attribute_id, attribute );
        }

        void resize( index_t size, const AttributeBase::AttributeKey &key )
        {
            if( size == nb_elements_ )
            {
                return;
            }
            for( auto &attribute_it : attributes_ )
            {
                attribute_it.second->resize( size, key );
            }
            nb_elements_ = size;
        }

        void reserve( index_t capacity, const AttributeBase::AttributeKey &key )
        {
            if( capacity <= nb_elements_ )
            {
                return;
            }
            for( auto &attribute_it : attributes_ )
            {
                attribute_it.second->reserve( capacity, key );
            }
        }

        void assign_attribute_value( index_t from_element,
            index_t to_element,
            const AttributeBase::AttributeKey &key )
        {
            for( auto &attribute_it : attributes_ )
            {
                if( attribute_it.second->properties().assignable )
                {
                    attribute_it.second->compute_value(
                        from_element, to_element, key );
                }
            }
        }

        void copy_attribute_value( index_t from_element,
            index_t to_element,
            const AttributeBase::AttributeKey &key )
        {
            for( auto &attribute_it : attributes_ )
            {
                attribute_it.second->compute_value(
                    from_element, to_element, key );
            }
        }

        void interpolate_attribute_value(
            const AttributeLinearInterpolation &interpolation,
            index_t to_element,
            const AttributeBase::AttributeKey &key )
        {
            for( auto &attribute_it : attributes_ )
            {
                if( attribute_it.second->properties().interpolable )
                {
                    attribute_it.second->compute_value(
                        interpolation, to_element, key );
                }
            }
        }

        bool has_assignable_attributes() const
        {
            return absl::c_any_of(
                attributes_, []( const AttributesMapElement &attribute ) {
                    return attribute.second->properties().assignable;
                } );
        }

        bool has_interpolable_attributes() const
        {
            return absl::c_any_of(
                attributes_, []( const AttributesMapElement &attribute ) {
                    return attribute.second->properties().interpolable;
                } );
        }

        absl::FixedArray< uuid > attribute_ids() const
        {
            absl::FixedArray< uuid > ids( attributes_.size() );
            index_t count{ 0 };
            for( const auto &[attribute_id, _] : attributes_ )
            {
                ids[count++] = attribute_id;
            }
            return ids;
        }

        bool attribute_exists( const uuid &attribute_id ) const
        {
            return attributes_.find( attribute_id ) != attributes_.end();
        }

        void delete_attribute( const uuid &attribute_id )
        {
            absl::MutexLock lock{ mutex_ };
            const auto attribute_it = attributes_.find( attribute_id );
            if( attribute_it != attributes_.end() )
            {
                attributes_.erase( attribute_it );
            }
        }

        void copy_attribute( const uuid &attribute_id,
            const uuid &new_attribute_id,
            const AttributeBase::AttributeKey &key )
        {
            absl::MutexLock lock{ mutex_ };
            const auto attribute_it = attributes_.find( attribute_id );
            OpenGeodeBasicException::check_exception(
                attribute_it != attributes_.end(), nullptr,
                OpenGeodeException::TYPE::data,
                "[AttributeManager::copy_attribute] Could not find "
                "attribute with id: '",
                attribute_id.string(), "'." );
            OpenGeodeBasicException::check_exception(
                attributes_.find( new_attribute_id ) == attributes_.end(),
                nullptr, OpenGeodeException::TYPE::data,
                "[AttributeManager::copy_attribute] Attribute with id '",
                new_attribute_id.string(), "' already exists." );
            // A copy keeps the name, it would duplicate the step time or
            // break the time series if the time was removed
            OpenGeodeBasicException::check_exception(
                !attribute_it->second->properties().time.has_value(), nullptr,
                OpenGeodeException::TYPE::data,
                "[AttributeManager::copy_attribute] Cannot copy attribute '",
                attribute_id.string(), "': it is a step of time series '",
                attribute_it->second->name().value_or( "" ), "'." );
            auto new_attribute = attribute_it->second->clone( key );
            IdentifierBuilder builder{ *new_attribute };
            builder.set_id( new_attribute_id );
            attributes_.emplace( new_attribute_id, std::move( new_attribute ) );
        }

        std::string_view attribute_type( const uuid &attribute_id ) const
        {
            const auto attribute_it = attributes_.find( attribute_id );
            if( attribute_it == attributes_.end() )
            {
                static constexpr auto UNDEFINED = "undefined";
                return UNDEFINED;
            }
            return attribute_it->second->type();
        }

        void clear()
        {
            attributes_.clear();
            nb_elements_ = 0;
        }

        void clear_attributes( const AttributeBase::AttributeKey &key )
        {
            for( auto &attribute_it : attributes_ )
            {
                attribute_it.second->resize( 0, key );
            }
            nb_elements_ = 0;
        }

        void delete_elements( const std::vector< bool > &to_delete,
            const AttributeBase::AttributeKey &key )
        {
            for( auto &attribute_it : attributes_ )
            {
                attribute_it.second->delete_elements( to_delete, key );
            }
            nb_elements_ -=
                static_cast< index_t >( absl::c_count( to_delete, true ) );
        }

        void permute_elements( absl::Span< const index_t > permutation,
            const AttributeBase::AttributeKey &key )
        {
            for( auto &attribute_it : attributes_ )
            {
                attribute_it.second->permute_elements( permutation, key );
            }
        }

        index_t nb_elements() const
        {
            return nb_elements_;
        }

        std::optional< std::vector< uuid > > attribute_ids_matching_name(
            std::string_view name ) const
        {
            std::vector< uuid > ids;
            for( const auto &[attribute_id, attribute] : attributes_ )
            {
                if( !attribute->name().has_value() )
                {
                    continue;
                }
                if( attribute->name().value() == name )
                {
                    ids.push_back( attribute_id );
                }
            }
            if( ids.empty() )
            {
                return std::nullopt;
            }
            return ids;
        }

        void check_new_time_step(
            std::string_view name, double time, std::string_view type ) const
        {
            OpenGeodeBasicException::check_exception( std::isfinite( time ),
                nullptr, OpenGeodeException::TYPE::data,
                "[AttributeManager::create_time_step_attribute] Time of "
                "attribute '",
                name, "' should be finite, not ", time );
            for( const auto &id_attribute : attributes_ )
            {
                const auto &attribute_id = id_attribute.first;
                const auto &attribute = id_attribute.second;
                if( attribute->name() != name )
                {
                    continue;
                }
                const auto &step_time = attribute->properties().time;
                OpenGeodeBasicException::check_exception( step_time.has_value(),
                    nullptr, OpenGeodeException::TYPE::data,
                    "[AttributeManager::create_time_step_attribute] Attribute "
                    "'",
                    name, "' already exists without time (id: ",
                    attribute_id.string(), ")." );
                OpenGeodeBasicException::check_exception(
                    attribute->type() == type, nullptr,
                    OpenGeodeException::TYPE::data,
                    "[AttributeManager::create_time_step_attribute] Time "
                    "series '",
                    name, "' already holds type ", attribute->type(),
                    ", cannot add a step of type ", type, "." );
                OpenGeodeBasicException::check_exception(
                    step_time.value() != time, nullptr,
                    OpenGeodeException::TYPE::data,
                    "[AttributeManager::create_time_step_attribute] Time "
                    "series '",
                    name, "' already has a step at time ", time, "." );
            }
        }

        std::vector< AttributeTimeStep > time_steps(
            std::string_view name ) const
        {
            absl::ReaderMutexLock lock{ mutex_ };
            std::vector< AttributeTimeStep > steps;
            for( const auto &[attribute_id, attribute] : attributes_ )
            {
                const auto &time = attribute->properties().time;
                if( time && attribute->name() == name )
                {
                    steps.push_back( { time.value(), attribute_id } );
                }
            }
            absl::c_sort( steps, []( const AttributeTimeStep &lhs,
                                     const AttributeTimeStep &rhs ) {
                return lhs.time < rhs.time;
            } );
            return steps;
        }

        std::vector< std::string > time_series_names() const
        {
            absl::ReaderMutexLock lock{ mutex_ };
            std::vector< std::string > names;
            absl::flat_hash_set< std::string_view > found_names;
            for( const auto &[attribute_id, attribute] : attributes_ )
            {
                const auto &name = attribute->name();
                if( !attribute->properties().time || !name )
                {
                    continue;
                }
                if( found_names.emplace( name.value() ).second )
                {
                    names.emplace_back( name.value() );
                }
            }
            return names;
        }

        void copy( const AttributeManager::Impl &attribute_manager_from,
            const AttributeBase::AttributeKey &key )
        {
            nb_elements_ = attribute_manager_from.nb_elements_;
            for( const auto &[attribute_id_from, attribute_from] :
                attribute_manager_from.attributes_ )
            {
                if( !attribute_from->properties().transferable )
                {
                    continue;
                }
                const auto attribute_it = attributes_.find( attribute_id_from );
                if( attribute_it != attributes_.end() )
                {
                    try
                    {
                        attribute_it->second->copy(
                            *attribute_from, nb_elements_, key );
                    }
                    catch( const std::bad_cast &e )
                    {
                        Logger::error( "Attribute \"",
                            attribute_id_from.string(),
                            "\" cannot be copied: ", e.what() );
                    }
                }
                else
                {
                    attributes_.emplace(
                        attribute_id_from, attribute_from->clone( key ) );
                }
            }
            for( auto &attribute_it : attributes_ )
            {
                attribute_it.second->resize( nb_elements_, key );
            }
        }

        void import( const AttributeManager::Impl &attribute_manager,
            const GenericMapping< index_t > &old2new_mapping,
            const AttributeBase::AttributeKey &key )
        {
            for( const auto &[attribute_id, attribute_from] :
                attribute_manager.attributes_ )
            {
                if( !attribute_from->properties().transferable )
                {
                    continue;
                }
                const auto attribute_it = attributes_.find( attribute_id );
                if( attribute_it != attributes_.end() )
                {
                    if( attribute_from->type() != attribute_it->second->type() )
                    {
                        Logger::warning( "[AttributeManager::import] "
                                         "Attribute \"",
                            attribute_id.string(),
                            "\" not imported: types differ (",
                            attribute_from->type(), " vs ",
                            attribute_it->second->type(), ")" );
                        continue;
                    }
                    attribute_it->second->import(
                        old2new_mapping, attribute_from, key );
                }
                else
                {
                    attributes_.emplace(
                        attribute_id, attribute_from->extract( old2new_mapping,
                                          nb_elements_, key ) );
                }
            }
        }

        void import( const AttributeManager::Impl &attribute_manager,
            const GenericMapping< index_t > &old2new_mapping,
            geode::uuid attribute_id,
            const AttributeBase::AttributeKey &key )
        {
            auto iter = attribute_manager.attributes_.find( attribute_id );
            OpenGeodeBasicException::check_exception(
                iter != attribute_manager.attributes_.end(), nullptr,
                OpenGeodeException::TYPE::data,
                "[AttributeManager::import] Could not import attribute '",
                attribute_id.string(),
                "'. No attribute with this id exists in the source "
                "AttributeManager." );
            OpenGeodeBasicException::check_exception(
                iter->second->properties().transferable, nullptr,
                OpenGeodeException::TYPE::data,
                "[AttributeManager::import] Could not import attribute '",
                attribute_id.string(),
                "'. The attribute is not transferable." );
            if( attribute_exists( attribute_id ) )
            {
                OpenGeodeBasicException::check_exception(
                    iter->second->type()
                        == this->attributes_.at( attribute_id )->type(),
                    nullptr, OpenGeodeException::TYPE::data,
                    "[AttributeManager::import] Could not import attribute '",
                    attribute_id.string(),
                    "'. An attribute with the same id but a different type "
                    "already exists in the destination AttributeManager." );
                this->attributes_.at( attribute_id )
                    ->import( old2new_mapping, iter->second, key );
            }
            else
            {
                attributes_.emplace(
                    attribute_id, iter->second->extract(
                                      old2new_mapping, nb_elements_, key ) );
            }
        }

        void set_attribute_properties( geode::uuid attribute_id,
            const AttributeProperties &new_properties )
        {
            const auto attribute_it = attributes_.find( attribute_id );
            OpenGeodeBasicException::check_exception(
                attribute_it != attributes_.end(), nullptr,
                OpenGeodeException::TYPE::data,
                "[AttributeManager::set_attribute_properties] Attribute ",
                attribute_id.string(), " does not exist" );
            const auto &attribute = attribute_it->second;
            if( new_properties.time
                && new_properties.time != attribute->properties().time )
            {
                check_time_step_change(
                    attribute_id, *attribute, new_properties.time.value() );
            }
            attribute->set_properties( new_properties );
        }

        void check_time_step_change( const uuid &attribute_id,
            AttributeBase &attribute,
            double time ) const
        {
            OpenGeodeBasicException::check_exception( std::isfinite( time ),
                nullptr, OpenGeodeException::TYPE::data,
                "[AttributeManager::set_attribute_properties] Time should be "
                "finite, not ",
                time );
            for( const auto &[other_id, other] : attributes_ )
            {
                if( other_id == attribute_id
                    || other->name() != attribute.name() )
                {
                    continue;
                }
                const auto &other_time = other->properties().time;
                OpenGeodeBasicException::check_exception(
                    !other_time || other_time.value() != time, nullptr,
                    OpenGeodeException::TYPE::data,
                    "[AttributeManager::set_attribute_properties] Time series "
                    "already has a step at time ",
                    time );
            }
        }

        template < typename Archive >
        void serialize( Archive &serializer )
        {
            serializer.ext( *this,
                Growable< Archive, Impl >{
                    { []( Archive &local_archive, Impl &impl ) {
                         local_archive.value4b( impl.nb_elements_ );
                         absl::linked_hash_map< std::string,
                             std::shared_ptr< AttributeBase > >
                             old_map;
                         local_archive.ext( old_map,
                             bitsery::ext::StdMap{ old_map.max_size() },
                             []( Archive &local_archive2, std::string &name,
                                 std::shared_ptr< AttributeBase > &attribute ) {
                                 local_archive2.text1b(
                                     name, MAX_SERIALIZED_NAME_SIZE );
                                 try
                                 {
                                     local_archive2.ext( attribute,
                                         bitsery::ext::StdSmartPtr{} );
                                 }
                                 catch( const std::exception & )
                                 {
                                     throw OpenGeodeBasicException{ nullptr,
                                         OpenGeodeException::TYPE::internal,
                                         "[AttributeManager::serialize] Cannot "
                                         "serialize attribute ",
                                         name, " holding type ",
                                         attribute
                                             ? attribute->type()
                                             : std::string_view{ "unknown" } };
                                 }
                                 OpenGeodeBasicException::check_exception(
                                     attribute != nullptr, nullptr,
                                     OpenGeodeException::TYPE::data,
                                     "[AttributeManager::serialize] Cannot "
                                     "deserialize attribute ",
                                     name, ": file may be corrupted" );
                             } );
                         for( auto &[attribute_name, attribute] : old_map )
                         {
                             IdentifierBuilder builder{ *attribute };
                             builder.set_name( attribute_name );
                             impl.attributes_.emplace(
                                 attribute->id(), std::move( attribute ) );
                         }
                     },
                        []( Archive &local_archive, Impl &impl ) {
                            local_archive.value4b( impl.nb_elements_ );
                            local_archive.ext( impl.attributes_,
                                bitsery::ext::StdMap{
                                    impl.attributes_.max_size() },
                                []( Archive &local_archive2,
                                    geode::uuid &attribute_id,
                                    std::shared_ptr< AttributeBase >
                                        &attribute ) {
                                    local_archive2.object( attribute_id );
                                    try
                                    {
                                        local_archive2.ext( attribute,
                                            bitsery::ext::StdSmartPtr{} );
                                    }
                                    catch( const std::exception & )
                                    {
                                        throw OpenGeodeBasicException{ nullptr,
                                            OpenGeodeException::TYPE::internal,
                                            "[AttributeManager::serialize] "
                                            "Cannot "
                                            "serialize attribute with id ",
                                            attribute_id.string(),
                                            " holding type ",
                                            attribute ? attribute->type()
                                                      : std::string_view{
                                                            "unknown" } };
                                    }
                                    OpenGeodeBasicException::check_exception(
                                        attribute != nullptr, nullptr,
                                        OpenGeodeException::TYPE::data,
                                        "[AttributeManager::serialize] Cannot "
                                        "deserialize attribute with id ",
                                        attribute_id.string(),
                                        ": file may be corrupted" );
                                } );
                        } } } );
        }

        absl::Mutex &mutex() const
        {
            return mutex_;
        }

    private:
        index_t nb_elements_{ 0 };
        AttributesMap attributes_;
        mutable absl::Mutex mutex_;
    };

    AttributeManager::AttributeManager() = default;
    AttributeManager::AttributeManager(
        AttributeManager &&other ) noexcept = default;
    AttributeManager &AttributeManager::operator=(
        AttributeManager &&other ) noexcept = default;
    AttributeManager::~AttributeManager() = default;

    std::shared_ptr< AttributeBase > AttributeManager::find_attribute_base(
        const geode::uuid &attribute_id ) const
    {
        return impl_->find_attribute_base( attribute_id );
    }

    void AttributeManager::register_attribute(
        std::shared_ptr< AttributeBase > attribute,
        const geode::uuid &attribute_id )
    {
        impl_->register_attribute(
            attribute, attribute_id, AttributeBase::AttributeKey{} );
    }

    void AttributeManager::resize( index_t size )
    {
        absl::MutexLock lock{ impl_->mutex() };
        impl_->resize( size, AttributeBase::AttributeKey{} );
    }

    void AttributeManager::reserve( index_t capacity )
    {
        absl::MutexLock lock{ impl_->mutex() };
        impl_->reserve( capacity, AttributeBase::AttributeKey{} );
    }

    bool AttributeManager::has_assignable_attributes() const
    {
        return impl_->has_assignable_attributes();
    }

    bool AttributeManager::has_interpolable_attributes() const
    {
        return impl_->has_interpolable_attributes();
    }

    void AttributeManager::assign_attribute_value(
        index_t from_element, index_t to_element )
    {
        impl_->assign_attribute_value(
            from_element, to_element, AttributeBase::AttributeKey{} );
    }

    void AttributeManager::copy_attribute_value(
        index_t from_element, index_t to_element )
    {
        impl_->copy_attribute_value(
            from_element, to_element, AttributeBase::AttributeKey{} );
    }

    void AttributeManager::interpolate_attribute_value(
        const AttributeLinearInterpolation &interpolation, index_t to_element )
    {
        impl_->interpolate_attribute_value(
            interpolation, to_element, AttributeBase::AttributeKey{} );
    }

    absl::FixedArray< geode::uuid > AttributeManager::attribute_ids() const
    {
        return impl_->attribute_ids();
    }

    bool AttributeManager::attribute_exists(
        const geode::uuid &attribute_id ) const
    {
        return impl_->attribute_exists( attribute_id );
    }

    void AttributeManager::delete_attribute( const geode::uuid &attribute_id )
    {
        impl_->delete_attribute( attribute_id );
    }

    void AttributeManager::copy_attribute(
        const geode::uuid &attribute_id, const geode::uuid &new_attribute_id )
    {
        impl_->copy_attribute(
            attribute_id, new_attribute_id, AttributeBase::AttributeKey{} );
    }

    std::string_view AttributeManager::attribute_type(
        const geode::uuid &attribute_id ) const
    {
        return impl_->attribute_type( attribute_id );
    }

    void AttributeManager::clear()
    {
        absl::MutexLock lock{ impl_->mutex() };
        impl_->clear();
    }

    void AttributeManager::clear_attributes()
    {
        absl::MutexLock lock{ impl_->mutex() };
        impl_->clear_attributes( AttributeBase::AttributeKey{} );
    }

    void AttributeManager::delete_elements(
        const std::vector< bool > &to_delete )
    {
        if( absl::c_find( to_delete, true ) != to_delete.end() )
        {
            absl::MutexLock lock{ impl_->mutex() };
            OpenGeodeBasicException::check_exception(
                to_delete.size() == impl_->nb_elements(), nullptr,
                OpenGeodeException::TYPE::data,
                "[AttributeManager::delete_elements] Vector to_delete should "
                "have the same size as the number of elements" );
            impl_->delete_elements( to_delete, AttributeBase::AttributeKey{} );
        }
    }

    void AttributeManager::permute_elements(
        absl::Span< const index_t > permutation )
    {
        absl::MutexLock lock{ impl_->mutex() };
        OpenGeodeBasicException::check_exception(
            permutation.size() == impl_->nb_elements(), nullptr,
            OpenGeodeException::TYPE::data,
            "[AttributeManager::permute_elements] Permutation should have the "
            "same size as the number of elements" );
        impl_->permute_elements( permutation, AttributeBase::AttributeKey{} );
    }

    index_t AttributeManager::nb_elements() const
    {
        return impl_->nb_elements();
    }

    void AttributeManager::copy( const AttributeManager &attribute_manager )
    {
        if( &attribute_manager == this )
        {
            return;
        }
        absl::MutexLock lock{ impl_->mutex() };
        absl::ReaderMutexLock from_lock{ attribute_manager.impl_->mutex() };
        impl_->copy( *attribute_manager.impl_, AttributeBase::AttributeKey{} );
    }

    std::optional< std::vector< geode::uuid > >
        AttributeManager::attribute_ids_matching_name(
            std::string_view name ) const
    {
        return impl_->attribute_ids_matching_name( name );
    }

    void AttributeManager::check_new_time_step( std::string_view attribute_name,
        double time,
        std::string_view type ) const
    {
        impl_->check_new_time_step( attribute_name, time, type );
    }

    std::vector< AttributeTimeStep > AttributeManager::time_steps(
        std::string_view attribute_name ) const
    {
        return impl_->time_steps( attribute_name );
    }

    std::vector< std::string > AttributeManager::time_series_names() const
    {
        return impl_->time_series_names();
    }

    void AttributeManager::import( const AttributeManager &attribute_manager,
        const GenericMapping< index_t > &old2new_mapping )
    {
        absl::MutexLock lock{ impl_->mutex() };
        std::optional< absl::ReaderMutexLock > from_lock;
        if( &attribute_manager != this )
        {
            from_lock.emplace( attribute_manager.impl_->mutex() );
        }
        impl_->import( *attribute_manager.impl_, old2new_mapping,
            AttributeBase::AttributeKey{} );
    }

    void AttributeManager::import( const AttributeManager &attribute_manager,
        const GenericMapping< index_t > &old2new_mapping,
        const geode::uuid &attribute_id )
    {
        absl::MutexLock lock{ impl_->mutex() };
        std::optional< absl::ReaderMutexLock > from_lock;
        if( &attribute_manager != this )
        {
            from_lock.emplace( attribute_manager.impl_->mutex() );
        }
        impl_->import( *attribute_manager.impl_, old2new_mapping, attribute_id,
            AttributeBase::AttributeKey{} );
    }

    void AttributeManager::set_attribute_properties(
        geode::uuid attribute_id, const AttributeProperties &new_properties )
    {
        absl::MutexLock lock{ impl_->mutex() };
        impl_->set_attribute_properties( attribute_id, new_properties );
    }

    absl::Mutex &AttributeManager::mutex() const
    {
        return impl_->mutex();
    }

    template < typename Archive >
    void AttributeManager::serialize( Archive &serializer )
    {
        serializer.ext(
            *this, Growable< Archive, AttributeManager >{
                       { []( Archive &local_archive,
                             AttributeManager &attribute_manager ) {
                            local_archive.object( attribute_manager.impl_ );
                        },
                           []( Archive &local_archive,
                               AttributeManager &attribute_manager ) {
                               local_archive.object( attribute_manager.impl_ );
                           } } } );
    }

    SERIALIZE_BITSERY_ARCHIVE( opengeode_basic_api, AttributeManager );

    void AttributeManager::import( const AttributeManager &attribute_manager,
        absl::Span< const index_t > old2new )
    {
        absl::MutexLock lock{ impl_->mutex() };
        std::optional< absl::ReaderMutexLock > from_lock;
        if( &attribute_manager != this )
        {
            from_lock.emplace( attribute_manager.impl_->mutex() );
        }
        std::optional< GenericMapping< index_t > > old2new_mapping;
        for( const auto &attribute_id :
            attribute_manager.impl_->attribute_ids() )
        {
            const auto attribute_from =
                attribute_manager.impl_->find_attribute_base( attribute_id );
            if( !attribute_from->properties().transferable )
            {
                continue;
            }
            if( !impl_->attribute_exists( attribute_id ) )
            {
                auto attribute = attribute_from->extract( old2new,
                    impl_->nb_elements(), AttributeBase::AttributeKey{} );
                impl_->register_attribute(
                    attribute, attribute_id, AttributeBase::AttributeKey{} );
                continue;
            }
            if( attribute_from->type()
                != impl_->attribute_type( attribute_id ) )
            {
                Logger::warning( "[AttributeManager::import] Attribute \"",
                    attribute_id.string(), "\" not imported: types differ (",
                    attribute_from->type(), " vs ",
                    impl_->attribute_type( attribute_id ), ")" );
                continue;
            }
            if( !old2new_mapping )
            {
                old2new_mapping.emplace();
                for( const auto old_element : Indices{ old2new } )
                {
                    if( old2new[old_element] != NO_ID )
                    {
                        old2new_mapping->map(
                            old_element, old2new[old_element] );
                    }
                }
            }
            impl_->import( *attribute_manager.impl_, old2new_mapping.value(),
                attribute_id, AttributeBase::AttributeKey{} );
        }
    }
} // namespace geode
