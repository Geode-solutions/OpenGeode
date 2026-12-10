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
#include <geode/mesh/core/coordinate_reference_system.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( CoordinateReferenceSystemManager );
    class AttributeManager;
} // namespace geode

namespace geode
{
    template < index_t dimension >
    class AttributeCoordinateReferenceSystem
        : public CoordinateReferenceSystem< dimension >
    {
        friend class bitsery::Access;

    public:
        PASSKEY( CoordinateReferenceSystemManager< dimension >,
            CRSManagerKey /*key*/ );

        /*!
         * Wraps the existing attribute of the given uuid as a CRS.
         * The attribute transferable property is set to false: the attribute
         * is no longer imported or transferred with the other attributes (it
         * is not written as a plain VTK attribute for example).
         */
        explicit AttributeCoordinateReferenceSystem(
            AttributeManager& manager, const uuid& uuid );
        AttributeCoordinateReferenceSystem(
            AttributeManager& manager, std::string_view attribute_name );
        ~AttributeCoordinateReferenceSystem();

        [[nodiscard]] static CRSType type_name_static()
        {
            return CRSType{ "AttributeCoordinateReferenceSystem" };
        }

        [[nodiscard]] CRSType type_name() const override
        {
            return type_name_static();
        }

        [[nodiscard]] const Point< dimension >& point(
            index_t point_id ) const override;

        void set_point( index_t point_id, Point< dimension > point ) override;

        [[nodiscard]] std::string_view attribute_name() const;

        [[nodiscard]] index_t nb_points() const;

        [[nodiscard]] uuid attribute_id() const;

        /*!
         * Create a copy of this CRS, of the same dynamic type, storing its
         * points in the given attribute of the given manager. Points are not
         * copied. A class deriving from AttributeCoordinateReferenceSystem
         * must override it to return an instance of its own type, otherwise
         * a copied mesh gets a plain AttributeCoordinateReferenceSystem.
         * @param[in] manager The AttributeManager holding the attribute.
         * @param[in] attribute_id The id of an existing Point attribute of
         * the manager.
         */
        [[nodiscard]] virtual std::unique_ptr<
            AttributeCoordinateReferenceSystem< dimension > >
            clone( AttributeManager& manager, const uuid& attribute_id ) const;

        /*!
         * Set the interpolable property of the attribute storing the points.
         * The CoordinateReferenceSystemManager owning this CRS keeps it
         * up to date: see CoordinateReferenceSystemManager.
         */
        void set_interpolable( bool interpolable, CRSManagerKey /*key*/ );

    protected:
        AttributeCoordinateReferenceSystem();

        template < typename Archive >
        void serialize( Archive& serializer );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_1D_AND_2D_AND_3D( AttributeCoordinateReferenceSystem );
} // namespace geode
