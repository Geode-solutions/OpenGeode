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
    FORWARD_DECLARATION_DIMENSION_CLASS( Corner );
    FORWARD_DECLARATION_DIMENSION_CLASS( CornersBuilder );

    struct uuid;

    namespace detail
    {
        class InputFiles;
    } // namespace detail
} // namespace geode

namespace geode
{
    /*!
     * Storage of the Corner components of a model, read through the model class
     *
     * It provides ranges iterating on the Corners.
     */
    template < index_t dimension >
    class opengeode_model_api Corners
    {
        OPENGEODE_DISABLE_COPY( Corners );

    public:
        PASSKEY( CornersBuilder< dimension >, CornersBuilderKey /*key*/ );
        using Builder = CornersBuilder< dimension >;
        using Type = Corner< dimension >;

        /*!
         * Base class for range-based iteration on Corners
         */
        class opengeode_model_api CornerRangeBase
        {
        public:
            ~CornerRangeBase();

            [[nodiscard]] bool operator!=(
                const CornerRangeBase& /*unused*/ ) const;

            void operator++();

            void set_active_only();

        protected:
            CornerRangeBase( const Corners& corners );
            CornerRangeBase( CornerRangeBase&& other ) noexcept;
            CornerRangeBase( const CornerRangeBase& other );

        protected:
            detail::ComponentRangeIterator< Corner< dimension > > impl_;
        };

        /*!
         * Class for range-based iteration on unmodifiable Corners
         */
        class opengeode_model_api CornerRange : public CornerRangeBase
        {
        public:
            CornerRange( const Corners& corners );
            CornerRange( const CornerRange& range );
            ~CornerRange();

            [[nodiscard]] const CornerRange& begin() const;

            [[nodiscard]] const CornerRange& end() const;

            [[nodiscard]] const Corner< dimension >& operator*() const;
        };

    public:
        ~Corners();

        /*!
         * Return the number of Corner components of the model
         */
        [[nodiscard]] index_t nb_corners() const;

        [[nodiscard]] index_t nb_active_corners() const;

        /*!
         * Return true if the model has a Corner with the given uuid (false once
         * it is removed)
         */
        [[nodiscard]] bool has_corner( const uuid& id ) const;

        /*!
         * Return the Corner with the given uuid
         * @exception OpenGeodeException if the model has no Corner with this
         * uuid (data error)
         */
        [[nodiscard]] const Corner< dimension >& corner( const uuid& id ) const;

        [[nodiscard]] CornerRange corners() const;

        [[nodiscard]] CornerRange active_corners() const;

        [[nodiscard]] CornerRange components() const
        {
            return corners();
        }

        [[nodiscard]] bool has_component( const uuid& id ) const
        {
            return has_corner( id );
        }

        [[nodiscard]] const Corner< dimension >& component(
            const uuid& id ) const
        {
            return corner( id );
        }

        /*!
         * Save each Corner in a file located in the specified directory
         */
        void save_corners( std::string_view directory ) const;

    protected:
        Corners();
        Corners( Corners&& other ) noexcept;

        Corners& operator=( Corners&& other ) noexcept;

    private:
        class ModifiableCornerRange : public CornerRangeBase
        {
        public:
            ModifiableCornerRange( const Corners& corners );
            ModifiableCornerRange( const ModifiableCornerRange& range );
            ~ModifiableCornerRange();

            [[nodiscard]] const ModifiableCornerRange& begin() const;

            [[nodiscard]] const ModifiableCornerRange& end() const;

            [[nodiscard]] Corner< dimension >& operator*() const;
        };

    public:
        [[nodiscard]] const uuid& create_corner( CornersBuilderKey key );

        [[nodiscard]] const uuid& create_corner(
            const MeshImpl& impl, CornersBuilderKey key );

        void create_corner( uuid corner_id, CornersBuilderKey key );

        void create_corner(
            uuid corner_id, const MeshImpl& impl, CornersBuilderKey key );

        void delete_corner(
            const Corner< dimension >& corner, CornersBuilderKey key );

        void load_corners(
            const detail::InputFiles& files, CornersBuilderKey key );

        [[nodiscard]] ModifiableCornerRange modifiable_corners(
            CornersBuilderKey key );

        [[nodiscard]] Corner< dimension >& modifiable_corner(
            const uuid& id, CornersBuilderKey key );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_1D_AND_2D_AND_3D( Corners );
} // namespace geode
