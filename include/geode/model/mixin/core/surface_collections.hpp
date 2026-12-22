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
    FORWARD_DECLARATION_DIMENSION_CLASS( SurfaceCollection );
    FORWARD_DECLARATION_DIMENSION_CLASS( SurfaceCollectionsBuilder );

    struct uuid;

    namespace detail
    {
        class InputFiles;
    } // namespace detail
} // namespace geode

namespace geode
{
    /*!
     * Storage of the SurfaceCollection components of a model, read through the
     * model class
     */
    template < index_t dimension >
    class SurfaceCollections
    {
        OPENGEODE_DISABLE_COPY( SurfaceCollections );

    public:
        PASSKEY( SurfaceCollectionsBuilder< dimension >,
            SurfaceCollectionsBuilderKey /*key*/ );
        using Builder = SurfaceCollectionsBuilder< dimension >;
        using Type = SurfaceCollection< dimension >;

        class opengeode_model_api SurfaceCollectionRangeBase
        {
        public:
            ~SurfaceCollectionRangeBase();

            [[nodiscard]] bool operator!=(
                const SurfaceCollectionRangeBase& /*unused*/ ) const;

            void operator++();

            void set_active_only();

        protected:
            SurfaceCollectionRangeBase( const SurfaceCollections& collections );
            SurfaceCollectionRangeBase(
                SurfaceCollectionRangeBase&& other ) noexcept;
            SurfaceCollectionRangeBase(
                const SurfaceCollectionRangeBase& other );

        protected:
            detail::ComponentRangeIterator< SurfaceCollection< dimension > >
                impl_;
        };

        class opengeode_model_api SurfaceCollectionRange
            : public SurfaceCollectionRangeBase
        {
        public:
            SurfaceCollectionRange( const SurfaceCollections& boundaries );
            SurfaceCollectionRange( const SurfaceCollectionRange& range );
            ~SurfaceCollectionRange();

            [[nodiscard]] const SurfaceCollectionRange& begin() const;

            [[nodiscard]] const SurfaceCollectionRange& end() const;

            [[nodiscard]] const SurfaceCollection< dimension >&
                operator*() const;
        };

    public:
        ~SurfaceCollections();

        /*!
         * Return the number of SurfaceCollection components of the model
         */
        [[nodiscard]] index_t nb_surface_collections() const;

        [[nodiscard]] index_t nb_active_surface_collections() const;

        /*!
         * Return the SurfaceCollection with the given uuid
         * @exception OpenGeodeException if the model has no SurfaceCollection
         * with this uuid (data error)
         */
        [[nodiscard]] const SurfaceCollection< dimension >& surface_collection(
            const uuid& id ) const;

        /*!
         * Return true if the model has a SurfaceCollection with the given uuid
         * (false once it is removed)
         */
        [[nodiscard]] bool has_surface_collection( const uuid& id ) const;

        [[nodiscard]] SurfaceCollectionRange surface_collections() const;

        [[nodiscard]] SurfaceCollectionRange active_surface_collections() const;

        [[nodiscard]] SurfaceCollectionRange components() const
        {
            return surface_collections();
        }

        [[nodiscard]] bool has_component( const uuid& id ) const
        {
            return has_surface_collection( id );
        }

        [[nodiscard]] const SurfaceCollection< dimension >& component(
            const uuid& id ) const
        {
            return surface_collection( id );
        }

        void save_surface_collections( std::string_view directory ) const;

    protected:
        SurfaceCollections();
        SurfaceCollections( SurfaceCollections&& other ) noexcept;
        SurfaceCollections& operator=( SurfaceCollections&& other ) noexcept;

    private:
        class ModifiableSurfaceCollectionRange
            : public SurfaceCollectionRangeBase
        {
        public:
            ModifiableSurfaceCollectionRange(
                const SurfaceCollections& boundaries );
            ModifiableSurfaceCollectionRange(
                const ModifiableSurfaceCollectionRange& range );
            ~ModifiableSurfaceCollectionRange();

            [[nodiscard]] const ModifiableSurfaceCollectionRange& begin() const;

            [[nodiscard]] const ModifiableSurfaceCollectionRange& end() const;

            [[nodiscard]] SurfaceCollection< dimension >& operator*() const;
        };

    public:
        [[nodiscard]] const uuid& create_surface_collection(
            SurfaceCollectionsBuilderKey key );

        void create_surface_collection(
            uuid surface_collection_id, SurfaceCollectionsBuilderKey key );

        void delete_surface_collection(
            const SurfaceCollection< dimension >& boundary,
            SurfaceCollectionsBuilderKey key );

        void load_surface_collections(
            const detail::InputFiles& files, SurfaceCollectionsBuilderKey key );

        [[nodiscard]] ModifiableSurfaceCollectionRange
            modifiable_surface_collections( SurfaceCollectionsBuilderKey key );

        [[nodiscard]] SurfaceCollection< dimension >&
            modifiable_surface_collection(
                const uuid& id, SurfaceCollectionsBuilderKey key );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_2D_AND_3D( SurfaceCollections );
} // namespace geode
