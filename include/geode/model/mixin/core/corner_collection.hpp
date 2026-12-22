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

#include <geode/model/common.hpp>
#include <geode/model/mixin/core/component.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( CornerCollections );
    FORWARD_DECLARATION_DIMENSION_CLASS( CornerCollectionsBuilder );
} // namespace geode

namespace geode
{
    /*!
     * Collection component grouping Corners; its items are given by
     * corner_collection_items()
     */
    template < index_t dimension >
    class CornerCollection : public Component< dimension >
    {
        OPENGEODE_DISABLE_COPY( CornerCollection );
        friend class bitsery::Access;

    public:
        PASSKEY( CornerCollections< dimension >, CornerCollectionsKey /*key*/ );
        PASSKEY( CornerCollectionsBuilder< dimension >,
            CornerCollectionsBuilderKey /*key*/ );
        CornerCollection( CornerCollection&& other ) noexcept = default;
        ~CornerCollection() = default;

        /*!
         * Return the ComponentType of all the CornerCollections, without
         * needing an instance
         */
        [[nodiscard]] static ComponentType component_type_static()
        {
            return ComponentType{ "CornerCollection" };
        }

        [[nodiscard]] ComponentType component_type() const override
        {
            return component_type_static();
        }

    public:
        CornerCollection( CornerCollectionsKey /*key*/ ) : CornerCollection() {}

        void set_corner_collection_name(
            std::string_view name, CornerCollectionsBuilderKey /*key*/ )
        {
            this->set_name( name );
        }

        void set_corner_collection_active(
            bool active, CornerCollectionsBuilderKey /*key*/ )
        {
            this->set_active( active );
        }

    private:
        CornerCollection() = default;

        template < typename Archive >
        void serialize( Archive& serializer );
    };
    ALIAS_1D_AND_2D_AND_3D( CornerCollection );
} // namespace geode
