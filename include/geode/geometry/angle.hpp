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

#include <geode/geometry/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Vector );
    ALIAS_3D( Vector );
} // namespace geode

namespace geode
{
    /*!
     * Angle stored in radians
     */
    class opengeode_geometry_api Angle
    {
    public:
        Angle() = default;

        /*!
         * Build an angle from a value in radians
         */
        [[nodiscard]] static Angle create_from_radians( double radians );
        /*!
         * Build an angle from a value in degrees
         */
        [[nodiscard]] static Angle create_from_degrees( double degrees );
        [[nodiscard]] static Angle create_from_vectors(
            const Vector3D& vector1, const Vector3D& vector2 );

        /*!
         * Return the angle in radians
         */
        [[nodiscard]] double radians() const;
        /*!
         * Return the angle in degrees
         */
        [[nodiscard]] double degrees() const;

        /*!
         * Return the sine of the angle
         */
        [[nodiscard]] double sin() const;
        /*!
         * Return the cosine of the angle
         */
        [[nodiscard]] double cos() const;
        /*!
         * Return the tangent of the angle
         */
        [[nodiscard]] double tan() const;

        /*!
         * Return true if the two angles are equal up to the global angular
         * epsilon
         */
        [[nodiscard]] bool inexact_equal( const Angle& other ) const;
        [[nodiscard]] bool operator==( const Angle& other ) const;
        [[nodiscard]] bool operator<( const Angle& other ) const;
        [[nodiscard]] bool operator>( const Angle& other ) const;
        [[nodiscard]] Angle operator+( const Angle& other ) const;
        [[nodiscard]] Angle operator-( const Angle& other ) const;
        [[nodiscard]] Angle operator*( double scalar ) const;
        [[nodiscard]] Angle operator/( double scalar ) const;

        // 2pi excluded
        /*!
         * Return the equivalent angle in [0, 2 pi[
         */
        [[nodiscard]] Angle normalized_between_0_and_2pi() const;
        // minus pi excluded
        /*!
         * Return the equivalent angle in ]-pi, pi]
         */
        [[nodiscard]] Angle normalized_between_minuspi_and_pi() const;
        // pi excluded
        /*!
         * Return the equivalent angle in [0, pi[ (the angle modulo pi)
         */
        [[nodiscard]] Angle normalized_between_0_and_pi() const;

    private:
        explicit Angle( double radians );

    private:
        double radians_{ 0. };
    };

} // namespace geode
