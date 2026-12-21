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

#include <geode/basic/passkey.hpp>
#include <geode/basic/pimpl.hpp>

#include <geode/mesh/core/mesh_id.hpp>

#include <geode/model/common.hpp>
#include <geode/model/mixin/core/detail/component_range_iterator.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( CornerCollection );
    FORWARD_DECLARATION_DIMENSION_CLASS( CornerCollectionsBuilder );

    struct uuid;

    namespace detail
    {
        class InputFiles;
    } // namespace detail
} // namespace geode

namespace geode
{
    /*!
     * Storage of the CornerCollection components of a model, read through the
     * model class
     */
    template < index_t dimension >
    class CornerCollections
    {
        OPENGEODE_DISABLE_COPY( CornerCollections );

    public:
        PASSKEY( CornerCollectionsBuilder< dimension >,
            CornerCollectionsBuilderKey /*key*/ );
        using Builder = CornerCollectionsBuilder< dimension >;
        using Type = CornerCollection< dimension >;

        class opengeode_model_api CornerCollectionRangeBase
        {
        public:
            ~CornerCollectionRangeBase();

            [[nodiscard]] bool operator!=(
                const CornerCollectionRangeBase& /*unused*/ ) const;

            void operator++();

            void set_active_only();

        protected:
            CornerCollectionRangeBase( const CornerCollections& collections );
            CornerCollectionRangeBase(
                CornerCollectionRangeBase&& other ) noexcept;
            CornerCollectionRangeBase( const CornerCollectionRangeBase& other );

        protected:
            detail::ComponentRangeIterator< CornerCollection< dimension > >
                impl_;
        };

        class opengeode_model_api CornerCollectionRange
            : public CornerCollectionRangeBase
        {
        public:
            CornerCollectionRange( const CornerCollections& boundaries );
            CornerCollectionRange( const CornerCollectionRange& range );
            ~CornerCollectionRange();

            [[nodiscard]] const CornerCollectionRange& begin() const;

            [[nodiscard]] const CornerCollectionRange& end() const;

            [[nodiscard]] const CornerCollection< dimension >&
                operator*() const;
        };

    public:
        ~CornerCollections();

        /*!
         * Return the number of CornerCollection components of the model
         */
        [[nodiscard]] index_t nb_corner_collections() const;

        [[nodiscard]] index_t nb_active_corner_collections() const;

        /*!
         * Return the CornerCollection with the given uuid
         * @exception OpenGeodeException if the model has no CornerCollection
         * with this uuid (data error)
         */
        [[nodiscard]] const CornerCollection< dimension >& corner_collection(
            const uuid& id ) const;

        /*!
         * Return true if the model has a CornerCollection with the given uuid
         * (false once it is removed)
         */
        [[nodiscard]] bool has_corner_collection( const uuid& id ) const;

        [[nodiscard]] CornerCollectionRange corner_collections() const;

        [[nodiscard]] CornerCollectionRange active_corner_collections() const;

        [[nodiscard]] CornerCollectionRange components() const
        {
            return corner_collections();
        }

        [[nodiscard]] bool has_component( const uuid& id ) const
        {
            return has_corner_collection( id );
        }

        [[nodiscard]] const CornerCollection< dimension >& component(
            const uuid& id ) const
        {
            return corner_collection( id );
        }

        void save_corner_collections( std::string_view directory ) const;

    protected:
        CornerCollections();
        CornerCollections( CornerCollections&& other ) noexcept;
        CornerCollections& operator=( CornerCollections&& other ) noexcept;

    private:
        class ModifiableCornerCollectionRange : public CornerCollectionRangeBase
        {
        public:
            ModifiableCornerCollectionRange(
                const CornerCollections& boundaries );
            ModifiableCornerCollectionRange(
                const ModifiableCornerCollectionRange& range );
            ~ModifiableCornerCollectionRange();

            [[nodiscard]] const ModifiableCornerCollectionRange& begin() const;

            [[nodiscard]] const ModifiableCornerCollectionRange& end() const;

            [[nodiscard]] CornerCollection< dimension >& operator*() const;
        };

    public:
        [[nodiscard]] const uuid& create_corner_collection(
            CornerCollectionsBuilderKey key );

        void create_corner_collection(
            uuid corner_collection_id, CornerCollectionsBuilderKey key );

        void delete_corner_collection(
            const CornerCollection< dimension >& boundary,
            CornerCollectionsBuilderKey key );

        void load_corner_collections(
            const detail::InputFiles& files, CornerCollectionsBuilderKey key );

        [[nodiscard]] ModifiableCornerCollectionRange
            modifiable_corner_collections( CornerCollectionsBuilderKey key );

        [[nodiscard]] CornerCollection< dimension >&
            modifiable_corner_collection(
                const uuid& id, CornerCollectionsBuilderKey key );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_1D_AND_2D_AND_3D( CornerCollections );
} // namespace geode
