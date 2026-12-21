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

#include <absl/container/fixed_array.h>

#include <geode/basic/passkey.hpp>
#include <geode/basic/pimpl.hpp>

#include <geode/mesh/common.hpp>

namespace bitsery
{
    class Access;
} // namespace bitsery

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( CoordinateSystem );
    FORWARD_DECLARATION_DIMENSION_CLASS( GridCoordinateReferenceSystem );
    FORWARD_DECLARATION_DIMENSION_CLASS(
        GridCoordinateReferenceSystemManagerBuilder );
    FORWARD_DECLARATION_DIMENSION_CLASS( LightRegularGrid );
} // namespace geode

namespace geode
{
    /*!
     * Named grid coordinate reference systems of a light regular grid, one of
     * which is active
     */
    template < index_t dimension >
    class GridCoordinateReferenceSystemManager
    {
        friend class bitsery::Access;

    public:
        PASSKEY( LightRegularGrid< dimension >, LightRegularGridKey );
        PASSKEY( GridCoordinateReferenceSystemManagerBuilder< dimension >,
            GridCRSManagerKey );

        GridCoordinateReferenceSystemManager();
        GridCoordinateReferenceSystemManager(
            GridCoordinateReferenceSystemManager&& other ) noexcept;
        GridCoordinateReferenceSystemManager& operator=(
            GridCoordinateReferenceSystemManager&& other ) noexcept;
        ~GridCoordinateReferenceSystemManager();

        /*!
         * Return the number of registered coordinate reference systems
         */
        [[nodiscard]] index_t nb_coordinate_reference_systems() const;

        /*!
         * Return the coordinate reference system with this name
         * @exception OpenGeodeException if there is none
         */
        [[nodiscard]] const GridCoordinateReferenceSystem< dimension >&
            find_coordinate_reference_system( std::string_view name ) const;

        /*!
         * Return the active coordinate reference system
         *
         * The active CRS coordinate system is always the grid coordinate
         * system.
         * @exception OpenGeodeException if none is active
         */
        [[nodiscard]] const GridCoordinateReferenceSystem< dimension >&
            active_coordinate_reference_system() const;

        /*!
         * Return the name of the active coordinate reference system, empty if
         * none is active
         */
        [[nodiscard]] std::string_view
            active_coordinate_reference_system_name() const;

        /*!
         * Return the names of the registered coordinate reference systems, in
         * no particular order
         */
        [[nodiscard]] absl::FixedArray< std::string >
            coordinate_reference_system_names() const;

        /*!
         * Return true if a coordinate reference system has this name
         */
        [[nodiscard]] bool coordinate_reference_system_exists(
            std::string_view name ) const;

    public:
        void register_coordinate_reference_system( std::string_view name,
            std::shared_ptr< GridCoordinateReferenceSystem< dimension > >&& crs,
            GridCRSManagerKey /*key*/ );

        void delete_coordinate_reference_system(
            std::string_view name, GridCRSManagerKey /*key*/ );

        void set_active_coordinate_reference_system(
            std::string_view name, GridCRSManagerKey /*key*/ );

        void set_active_coordinate_system(
            const CoordinateSystem< dimension >& coordinate_system,
            LightRegularGridKey /*key*/ );

        void copy( const GridCoordinateReferenceSystemManager< dimension >&
                       crs_manager,
            LightRegularGridKey /*key*/ );

    private:
        template < typename Archive >
        void serialize( Archive& serializer );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_2D_AND_3D( GridCoordinateReferenceSystemManager );
} // namespace geode
