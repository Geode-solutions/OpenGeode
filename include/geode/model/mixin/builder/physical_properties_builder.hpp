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

#include <string_view>

#include <geode/model/common.hpp>
#include <geode/model/mixin/core/physical_properties.hpp>

namespace geode
{
    struct uuid;

    namespace detail
    {
        class InputFiles;
    } // namespace detail
} // namespace geode

namespace geode
{
    /*!
     * Builder modifying the PhysicalProperties of a model
     */
    class opengeode_model_api PhysicalPropertiesBuilder
    {
    public:
        /*!
         * Build a builder of the given PhysicalProperties
         */
        explicit PhysicalPropertiesBuilder(
            PhysicalProperties& physical_properties );

        /*!
         * Associate the physical property to the attribute attribute_id stored
         * in the meshes of the components of the given type; replace the
         * previous association of this property
         * @param[in] name Name of the physical property.
         * @param[in] component_type Type of the component carrying the
         * physical property values.
         * @param[in] attribute_id Uuid of the attribute storing the
         * physical property values inside the component meshes.
         */
        void set_physical_property( PHYSICAL_PROPERTY_NAME name,
            ComponentType component_type,
            uuid attribute_id );

        /*!
         * Replace all the physical properties by the ones of other
         */
        void copy_physical_properties( const PhysicalProperties& other );

        void load_physical_properties( std::string_view directory );

        void load_physical_properties( const detail::InputFiles& files );

    private:
        PhysicalProperties& physical_properties_;
    };
} // namespace geode
