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

#include <cstdint>
#include <string_view>

#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/passkey.hpp>
#include <geode/basic/pimpl.hpp>
#include <geode/basic/uuid.hpp>

#include <geode/model/common.hpp>
#include <geode/model/mixin/core/component_type.hpp>

namespace geode
{
    class PhysicalPropertiesBuilder;

    namespace detail
    {
        class InputFiles;
    } // namespace detail
} // namespace geode

namespace geode
{
    // New values need a file name in PROPERTY_FILE_NAMES
    // (physical_properties.cpp)
    /*!
     * Names of the physical properties that can be associated to the components
     * of a model (porosity, permeability, boundary conditions, mechanical
     * parameters...)
     */
    enum struct PHYSICAL_PROPERTY_NAME
    {
        porosity,
        permeability,
        bulk_modulus,
        shear_modulus,
        // Bulk density, used without flow
        density,
        // Coupled to flow: Biot coefficient (0 < b <= 1), density of the
        // grains and drained linear thermal expansion coefficient
        biot_coefficient,
        grain_density,
        thermal_expansion_coefficient,
        // std::array< double, 3 > (xx, yy, zz), the simulation problem gives
        // the sign convention
        initial_stress,
        // std::array< double, 3 > (yz, xz, xy), same sign as initial_stress
        initial_shear_stress,
        boundary_pressure,
        boundary_temperature,
        boundary_oil_fraction,
        boundary_gas_fraction,
        boundary_water_fraction,
        // std::array< double, 3 > uniform on each Surface, NaN components are
        // free
        boundary_displacement,
        // std::array< double, 3 >
        boundary_traction,
        // Along the Surface normal, same sign as initial_stress
        boundary_normal_traction
    };

    /*!
     * Association between physical property names and the attributes of the
     * model component meshes holding their values
     */
    class opengeode_model_api PhysicalProperties
    {
    public:
        PASSKEY( PhysicalPropertiesBuilder, BuilderKey );

        /*!
         * Where the values of a physical property are stored: the type of the
         * components carrying them and the uuid of the attribute holding the
         * values inside the component meshes
         */
        struct Info
        {
            /*!
             * Build the description of a physical property stored in the
             * attribute attribute_id of the meshes of the components of the
             * given type
             */
            Info( ComponentType component_type_in, uuid attribute_id_in )
                : component_type( std::move( component_type_in ) ),
                  attribute_id( std::move( attribute_id_in ) )
            {
            }

            /*!
             * Type of the components carrying the physical property values
             */
            ComponentType component_type;
            /*!
             * Uuid of the attribute storing the physical property values inside
             * the component meshes
             */
            uuid attribute_id;

        private:
            friend class bitsery::Access;
            Info();
            template < typename Archive >
            void serialize( Archive& archive );
        };

        PhysicalProperties();
        ~PhysicalProperties();

        /*!
         * Return true if the physical property has been set
         */
        [[nodiscard]] bool has_physical_property(
            PHYSICAL_PROPERTY_NAME name ) const;

        /*!
         * Return the Info of the physical property
         * @exception OpenGeodeException if the physical property has not been
         * set, which has_physical_property tells (data error)
         */
        [[nodiscard]] const Info& physical_property_info(
            PHYSICAL_PROPERTY_NAME name ) const;

        void save_physical_properties( std::string_view directory ) const;

    public:
        void set_physical_property( PHYSICAL_PROPERTY_NAME name,
            ComponentType component_type,
            uuid attribute_id,
            BuilderKey /*key*/ );

        void copy_physical_properties(
            const PhysicalProperties& other, BuilderKey /*key*/ );

        void load_physical_properties(
            const detail::InputFiles& files, BuilderKey /*key*/ );

    protected:
        PhysicalProperties( PhysicalProperties&& other ) noexcept;
        PhysicalProperties& operator=( PhysicalProperties&& other ) noexcept;

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
} // namespace geode
