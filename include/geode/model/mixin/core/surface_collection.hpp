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
    FORWARD_DECLARATION_DIMENSION_CLASS( SurfaceCollections );
    FORWARD_DECLARATION_DIMENSION_CLASS( SurfaceCollectionsBuilder );
} // namespace geode

namespace geode
{
    /*!
     * Collection component grouping Surfaces; its items are given by
     * surface_collection_items()
     */
    template < index_t dimension >
    class SurfaceCollection : public Component< dimension >
    {
        OPENGEODE_DISABLE_COPY( SurfaceCollection );
        friend class bitsery::Access;

    public:
        PASSKEY(
            SurfaceCollections< dimension >, SurfaceCollectionsKey /*key*/ );
        PASSKEY( SurfaceCollectionsBuilder< dimension >,
            SurfaceCollectionsBuilderKey /*key*/ );
        SurfaceCollection( SurfaceCollection&& other ) noexcept = default;
        ~SurfaceCollection() = default;

        /*!
         * Return the ComponentType of all the SurfaceCollections, without
         * needing an instance
         */
        [[nodiscard]] static ComponentType component_type_static()
        {
            return ComponentType{ "SurfaceCollection" };
        }

        [[nodiscard]] ComponentType component_type() const override
        {
            return component_type_static();
        }

    public:
        SurfaceCollection( SurfaceCollectionsKey /*key*/ ) : SurfaceCollection()
        {
        }

        void set_surface_collection_name(
            std::string_view name, SurfaceCollectionsBuilderKey /*key*/ )
        {
            this->set_name( name );
        }

        void set_surface_collection_active(
            bool active, SurfaceCollectionsBuilderKey /*key*/ )
        {
            this->set_active( active );
        }

    private:
        SurfaceCollection() = default;

        template < typename Archive >
        void serialize( Archive& serializer );
    };
    ALIAS_2D_AND_3D( SurfaceCollection );
} // namespace geode
