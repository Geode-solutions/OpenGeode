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
    FORWARD_DECLARATION_DIMENSION_CLASS( CoordinateReferenceSystem );
    FORWARD_DECLARATION_DIMENSION_CLASS(
        CoordinateReferenceSystemManagerBuilder );
    FORWARD_DECLARATION_DIMENSION_CLASS( CoordinateReferenceSystemManagers );
} // namespace geode

namespace geode
{
    /*!
     * Named storage of the CRSs of one dimension.
     *
     * The interpolable property of each AttributeCoordinateReferenceSystem
     * follows the active CRS: in the main manager of a
     * CoordinateReferenceSystemManagers (the one of the mesh dimension), the
     * active CRS is not interpolable and every other CRS is interpolable; in
     * any other manager, every CRS is interpolable. A vertex created with
     * its point set in the main active CRS and then interpolated through the
     * vertex AttributeManager gets a value in every other CRS while keeping
     * its point.
     *
     * Hook: this manager re-applies the rule itself each time a CRS is
     * registered or deleted, when the active CRS changes and each time it is
     * serialized (on save as well as on load), whatever the caller (e.g. a
     * CoordinateReferenceSystemManagerBuilder built on this manager). The
     * owning CoordinateReferenceSystemManagers tells its main manager that
     * it is main, at construction and each time it is serialized (on save
     * and on load; this role is not stored in the file). Other CRS types are
     * left untouched.
     *
     * The flag is a property of the vertex attribute storing the CRS, not of
     * the manager: a CRS object (or two CRSs sharing one attribute)
     * registered in two managers gets the flag of the manager that applied
     * the rule last (last writer wins).
     */
    template < index_t dimension >
    class CoordinateReferenceSystemManager
    {
        friend class bitsery::Access;

    public:
        PASSKEY( CoordinateReferenceSystemManagerBuilder< dimension >,
            CRSManagerKey /*key*/ );
        PASSKEY( CoordinateReferenceSystemManagers< dimension >,
            CRSManagersKey /*key*/ );
        CoordinateReferenceSystemManager();
        CoordinateReferenceSystemManager(
            CoordinateReferenceSystemManager&& other ) noexcept;
        ~CoordinateReferenceSystemManager();

        [[nodiscard]] index_t nb_coordinate_reference_systems() const;

        [[nodiscard]] const CoordinateReferenceSystem< dimension >&
            find_coordinate_reference_system( std::string_view name ) const;

        [[nodiscard]] const CoordinateReferenceSystem< dimension >&
            active_coordinate_reference_system() const;

        [[nodiscard]] std::string_view
            active_coordinate_reference_system_name() const;

        [[nodiscard]] absl::FixedArray< std::string >
            coordinate_reference_system_names() const;

        [[nodiscard]] bool coordinate_reference_system_exists(
            std::string_view name ) const;

    public:
        void register_coordinate_reference_system( std::string_view name,
            std::shared_ptr< CoordinateReferenceSystem< dimension > >&& crs,
            CRSManagerKey /*key*/ );

        void delete_coordinate_reference_system(
            std::string_view name, CRSManagerKey /*key*/ );

        void set_active_coordinate_reference_system(
            std::string_view name, CRSManagerKey /*key*/ );

        [[nodiscard]] CoordinateReferenceSystem< dimension >&
            modifiable_active_coordinate_reference_system(
                CRSManagerKey /*key*/ );

        [[nodiscard]] CoordinateReferenceSystem< dimension >&
            modifiable_coordinate_reference_system(
                std::string_view name, CRSManagerKey /*key*/ );

        /*!
         * Mark this manager as the main manager of its
         * CoordinateReferenceSystemManagers and update the interpolable
         * properties of its CRSs accordingly.
         */
        void set_main_coordinate_reference_system_manager(
            CRSManagersKey /*key*/ );

    private:
        template < typename Archive >
        void serialize( Archive& serializer );

        void update_interpolable_properties();

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_1D_AND_2D_AND_3D( CoordinateReferenceSystemManager );
} // namespace geode
