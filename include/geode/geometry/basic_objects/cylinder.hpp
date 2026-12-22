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

#include <geode/geometry/basic_objects/segment.hpp>
#include <geode/geometry/common.hpp>

namespace geode
{
    /*!
     * Cylinder defined by its axis (a segment) and radius
     */
    class opengeode_geometry_api Cylinder
    {
    public:
        static constexpr auto dim = 3;

        /*!
         * Build a cylinder from its axis and its radius.
         */
        Cylinder( Segment3D axis, double radius );

        Cylinder( const Cylinder& other );
        Cylinder& operator=( const Cylinder& other );
        Cylinder( Cylinder&& other ) noexcept;
        Cylinder& operator=( Cylinder&& other ) noexcept;

        /*!
         * Return the axis (a segment) of the cylinder
         */
        [[nodiscard]] const Segment3D& axis() const;
        /*!
         * Return the radius of the cylinder
         */
        [[nodiscard]] double radius() const;

    private:
        Segment3D axis_;
        double radius_{ 0 };
    };
} // namespace geode
