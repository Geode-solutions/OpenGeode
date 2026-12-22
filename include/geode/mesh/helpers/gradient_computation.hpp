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

#include <absl/types/span.h>

#include <geode/mesh/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( SurfaceMesh );
    FORWARD_DECLARATION_DIMENSION_CLASS( SolidMesh );
    ALIAS_2D_AND_3D( SurfaceMesh );
    ALIAS_3D( SolidMesh );
    struct uuid;
} // namespace geode

namespace geode
{
    /*!
     * Compute the gradient of a scalar vertex attribute and store it in a new
     * vertex attribute named <attribute name>_gradient, whose id is returned;
     * vertices where the gradient cannot be computed (a NaN scalar value on the
     * vertex or on a neighbor, or no usable neighbor) hold the no_value of the
     * attribute, a vector of NaN, and has_value() is false for them
     * @exception OpenGeodeException if no vertex attribute has this id or if
     * it does not store double values
     */
    template < index_t dimension >
    [[nodiscard]] uuid compute_surface_scalar_function_gradient(
        const SurfaceMesh< dimension >& mesh, const uuid& scalar_function_id );

    /*!
     * Compute the gradient of a scalar vertex attribute and store it in a new
     * vertex attribute named <attribute name>_gradient, whose id is returned;
     * vertices where the gradient cannot be computed (a NaN scalar value on the
     * vertex or on a neighbor, or no usable neighbor) hold the no_value of the
     * attribute, a vector of NaN, and has_value() is false for them
     * @exception OpenGeodeException if no vertex attribute has this id or if
     * it does not store double values
     */
    [[nodiscard]] uuid opengeode_mesh_api
        compute_solid_scalar_function_gradient(
            const SolidMesh3D& mesh, const uuid& scalar_function_id );

    namespace internal
    {
        template < index_t dimension >
        [[nodiscard]] std::tuple< uuid, std::vector< index_t > >
            compute_surface_scalar_function_gradient(
                const SurfaceMesh< dimension >& mesh,
                const uuid& scalar_function_id,
                absl::Span< const index_t > no_value_vertices );

        [[nodiscard]] std::tuple< uuid, std::vector< index_t > >
            opengeode_mesh_api compute_solid_scalar_function_gradient(
                const SolidMesh3D& mesh,
                const uuid& scalar_function_id,
                absl::Span< const index_t > no_value_vertices );
    } // namespace internal
} // namespace geode