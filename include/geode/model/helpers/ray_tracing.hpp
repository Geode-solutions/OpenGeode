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

#include <absl/container/flat_hash_map.h>

#include <geode/basic/pimpl.hpp>

#include <geode/mesh/helpers/ray_tracing.hpp>

#include <geode/model/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Block );
    FORWARD_DECLARATION_DIMENSION_CLASS( Surface );
    FORWARD_DECLARATION_DIMENSION_CLASS( AABBTree );
    ALIAS_3D( Block );
    ALIAS_3D( AABBTree );
    ALIAS_2D( Surface );
    class BRep;
    class Section;
    struct uuid;
} // namespace geode

namespace geode
{
    /*!
     * Result of a point-in-block query: its position is outside, inside or
     * on_border; the result converts to true only when the position is inside
     */
    struct RayTracingResult
    {
        /*!
         * Position of a point relative to a block: outside, inside or on_border
         * (on one of its boundary surfaces)
         */
        enum struct POSITION
        {
            outside,
            inside,
            on_border
        };

        operator bool() const
        {
            return position == POSITION::inside;
        }

        /*!
         * Position of the point relative to the block: outside, inside or
         * on_border
         */
        POSITION position{ POSITION::outside };
    };

    class opengeode_model_api SectionRayTracing
    {
        OPENGEODE_DISABLE_COPY_AND_MOVE( SectionRayTracing );

    public:
        SectionRayTracing( const Section& section );
        ~SectionRayTracing();

        void prepare( const Surface2D& surface );

        [[nodiscard]] RayTracingResult is_point_inside_surface(
            const Point2D& point, const Surface2D& surface );

        [[nodiscard]] std::optional< uuid > surface_containing_point(
            const Point2D& point );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };

    /*!
     * Locate points in the Blocks of a BRep by casting rays against the
     * boundary Surfaces; the acceleration structures of the Surfaces are built
     * on first use and kept, so create a new object after modifying the BRep
     */
    class opengeode_model_api BRepRayTracing
    {
        OPENGEODE_DISABLE_COPY_AND_MOVE( BRepRayTracing );

    public:
        using BoundarySurfaceIntersections = absl::flat_hash_map< uuid,
            std::vector< RayTracing3D::PolygonDistance > >;

        /*!
         * Build a ray tracing of the BRep
         */
        BRepRayTracing( const BRep& brep );
        ~BRepRayTracing();

        /*!
         * Build the internal caches (one AABB tree per boundary surface) used
         * by the queries on the given block.
         * Once a block is prepared, is_point_inside_block on this block only
         * reads these caches: it may be called concurrently from several
         * threads, as long as no other member function is called at the same
         * time and the BRep is not modified.
         */
        void prepare( const Block3D& block );

        [[nodiscard]] BoundarySurfaceIntersections
            find_intersections_with_boundaries(
                const InfiniteLine3D& infinite_line, const Block3D& block );

        /*!
         * Return the RayTracingResult of the point in the Block, deduced from
         * the number of intersections of rays with its boundary Surfaces (they
         * must enclose the Block); the result is true only for 'inside', not
         * for 'on_border'
         * @exception OpenGeodeException if the position remains ambiguous
         * (internal error)
         */
        [[nodiscard]] RayTracingResult is_point_inside_block(
            const Point3D& point, const Block3D& block );

        /*!
         * Return the uuid of the first Block of the BRep that strictly contains
         * the point (not on its border), or std::nullopt if there is none
         */
        [[nodiscard]] std::optional< uuid > block_containing_point(
            const Point3D& point );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };

    [[nodiscard]] RayTracingResult opengeode_model_api
        is_point_inside_closed_surface( const Point3D& point,
            const SurfaceMesh3D& surface,
            const AABBTree3D& surface_aabb );
} // namespace geode