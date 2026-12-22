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

#include <geode/basic/identifier.hpp>
#include <geode/basic/pimpl.hpp>

#include <geode/model/common.hpp>
#include <geode/model/mixin/core/component_type.hpp>

namespace geode
{
    struct uuid;
} // namespace geode

namespace geode
{
    /*!
     * Base class of the components of a model (Corner, Line, Surface, Block,
     * ModelBoundary and the collections): it has a uuid, an optional name, a
     * component type and an active flag
     */
    template < index_t dimension >
    class Component : public Identifier
    {
        OPENGEODE_DISABLE_COPY( Component );
        OPENGEODE_TEMPLATE_ASSERT_1D_OR_2D_OR_3D( dimension );
        friend class bitsery::Access;

    public:
        Component( Component&& other ) noexcept;
        virtual ~Component();

        /*!
         * Return the type of the component, for instance 'Surface'
         */
        [[nodiscard]] virtual ComponentType component_type() const = 0;

        /*!
         * Return the ComponentID (type and uuid) of the component
         */
        [[nodiscard]] ComponentID component_id() const;

        /*!
         * Return true if the component is active, which is the case by default
         */
        [[nodiscard]] bool is_active() const;

    protected:
        Component();

        void set_active( bool active );

    private:
        template < typename Archive >
        void serialize( Archive& serializer );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_1D_AND_2D_AND_3D( Component );
} // namespace geode
