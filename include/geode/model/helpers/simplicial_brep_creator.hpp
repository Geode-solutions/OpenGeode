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

#include <geode/basic/pimpl.hpp>

#include <geode/model/common.hpp>
#include <geode/model/helpers/simplicial_creator_definitions.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    FORWARD_DECLARATION_DIMENSION_CLASS( BoundingBox );
    ALIAS_3D( Point );
    ALIAS_3D( BoundingBox );
    class BRep;
    struct uuid;
} // namespace geode

namespace geode
{
    /*!
     * Create the components of a BRep from a list of unique points. The
     * created component meshes only have their points (the active
     * coordinate reference system (CRS) of their main CRS manager): no other
     * CRS is defined.
     */
    class opengeode_model_api SimplicialBRepCreator
    {
    public:
        SimplicialBRepCreator(
            BRep& brep, std::vector< Point3D > unique_points );

        ~SimplicialBRepCreator();

        std::vector< uuid > create_corners(
            absl::Span< const CornerDefinition > definitions );

        std::vector< uuid > create_lines( absl::Span< const uuid > corners,
            absl::Span< const LineDefinition > definitions );

        std::vector< uuid > create_surfaces( absl::Span< const uuid > lines,
            absl::Span< const SurfaceDefinition > definitions );

        std::vector< uuid > create_surfaces( absl::Span< const uuid > corners,
            absl::Span< const uuid > lines,
            absl::Span< const SurfaceDefinition > definitions );

        std::vector< uuid > create_blocks( absl::Span< const uuid > surfaces,
            absl::Span< const BlockDefinition > definitions );

        std::vector< uuid > create_blocks( absl::Span< const uuid > corners,
            absl::Span< const uuid > lines,
            absl::Span< const uuid > surfaces,
            absl::Span< const BlockDefinition > definitions );

        std::vector< uuid > create_model_boundaries(
            absl::Span< const uuid > surfaces,
            absl::Span< const BoundaryDefinition > definitions );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };

    /*!
     * Return a BRep describing the box: 8 Corners, 12 Lines, 6 Surfaces and 1
     * Block bounded by the 6 Surfaces, with one unique vertex per box corner.
     * The Surface meshes are triangulated and the Block mesh is a
     * TetrahedralSolid without polyhedron (its volume comes from its boundary
     * Surfaces)
     *
     * The component meshes only have their points.
     */
    BRep opengeode_model_api create_model_from_bounding_box(
        const BoundingBox3D& box );
} // namespace geode