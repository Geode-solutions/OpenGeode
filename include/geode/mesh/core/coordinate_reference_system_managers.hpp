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

#include <geode/mesh/common.hpp>

namespace bitsery
{
    class Access;
} // namespace bitsery

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( CoordinateReferenceSystemManager );
    FORWARD_DECLARATION_DIMENSION_CLASS(
        CoordinateReferenceSystemManagersBuilder );
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    ALIAS_1D_AND_2D_AND_3D( CoordinateReferenceSystemManager );
} // namespace geode

namespace geode
{
    /*!
     * Coordinate reference system managers of a mesh, one per dimension (1D,
     * 2D, 3D): the main one has the dimension of the mesh
     */
    template < index_t dimension >
    class CoordinateReferenceSystemManagers
    {
        friend class bitsery::Access;

    public:
        PASSKEY( CoordinateReferenceSystemManagersBuilder< dimension >,
            CRSManagersKey /*key*/ );

        ~CoordinateReferenceSystemManagers();

        /*!
         * Return the 1D coordinate reference system manager
         */
        [[nodiscard]] const CoordinateReferenceSystemManager1D&
            coordinate_reference_system_manager1D() const;

        /*!
         * Return the 2D coordinate reference system manager
         */
        [[nodiscard]] const CoordinateReferenceSystemManager2D&
            coordinate_reference_system_manager2D() const;

        /*!
         * Return the 3D coordinate reference system manager
         */
        [[nodiscard]] const CoordinateReferenceSystemManager3D&
            coordinate_reference_system_manager3D() const;

        /*!
         * Return the coordinate reference system manager with the dimension of
         * the mesh
         */
        [[nodiscard]] const CoordinateReferenceSystemManager< dimension >&
            main_coordinate_reference_system_manager() const;

        /*!
         * Return the coordinates of a vertex in the active coordinate reference
         * system
         */
        [[nodiscard]] const Point< dimension >& point( index_t vertex ) const;

    public:
        [[nodiscard]] CoordinateReferenceSystemManager1D&
            coordinate_reference_system_manager1D( CRSManagersKey /*key*/ );

        [[nodiscard]] CoordinateReferenceSystemManager2D&
            coordinate_reference_system_manager2D( CRSManagersKey /*key*/ );

        [[nodiscard]] CoordinateReferenceSystemManager3D&
            coordinate_reference_system_manager3D( CRSManagersKey /*key*/ );

        [[nodiscard]] CoordinateReferenceSystemManager< dimension >&
            main_coordinate_reference_system_manager( CRSManagersKey /*key*/ );

        void set_point(
            index_t vertex, Point< dimension > point, CRSManagersKey /*key*/ );

    protected:
        CoordinateReferenceSystemManagers();
        CoordinateReferenceSystemManagers(
            CoordinateReferenceSystemManagers&& other ) noexcept;
        CoordinateReferenceSystemManagers& operator=(
            CoordinateReferenceSystemManagers&& other ) noexcept;

    private:
        template < typename Archive >
        void serialize( Archive& serializer );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_1D_AND_2D_AND_3D( CoordinateReferenceSystemManagers );
} // namespace geode