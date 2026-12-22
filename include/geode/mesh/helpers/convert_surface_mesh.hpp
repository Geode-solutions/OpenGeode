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

#include <optional>

#include <absl/types/span.h>

#include <geode/mesh/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Grid );
    FORWARD_DECLARATION_DIMENSION_CLASS( Octree );
    FORWARD_DECLARATION_DIMENSION_CLASS( PolygonalSurface );
    FORWARD_DECLARATION_DIMENSION_CLASS( SurfaceMesh );
    FORWARD_DECLARATION_DIMENSION_CLASS( SurfaceMeshBuilder );
    FORWARD_DECLARATION_DIMENSION_CLASS( TriangulatedSurface );
    ALIAS_2D_AND_3D( Grid );
    ALIAS_2D_AND_3D( Octree );
    ALIAS_2D_AND_3D( PolygonalSurface );
    ALIAS_2D_AND_3D( SurfaceMesh );
    ALIAS_2D_AND_3D( TriangulatedSurface );
} // namespace geode

namespace geode
{
    template < index_t dimension >
    [[nodiscard]] std::unique_ptr< PolygonalSurface< dimension > >
        convert_surface_mesh_into_polygonal_surface(
            const SurfaceMesh< dimension >& surface );

    /*!
     * Return the surface mesh converted into a triangulated surface, or
     * std::nullopt if some polygon is not a triangle; a regular grid is
     * converted by splitting its cells into triangles
     */
    template < index_t dimension >
    [[nodiscard]] std::optional<
        std::unique_ptr< TriangulatedSurface< dimension > > >
        convert_surface_mesh_into_triangulated_surface(
            const SurfaceMesh< dimension >& surface );

    /*
     * Coordinate reference systems (CRSs) of the grid conversions below: the
     * CRSs of a RegularGrid are copied like those of any mesh. Each grid CRS
     * of a LightRegularGrid (a coordinate system) gives a CRS of the same
     * name in the main CRS manager of the output mesh, whose values are the
     * vertex points in this coordinate system. The values of the vertices
     * created by densification are interpolated.
     */
    /*!
     * Return a triangulated surface obtained by splitting every cell of the 2D
     * grid into triangles
     */
    [[nodiscard]] std::unique_ptr< TriangulatedSurface2D > opengeode_mesh_api
        convert_grid_into_triangulated_surface( const Grid2D& grid );

    [[nodiscard]] std::unique_ptr< PolygonalSurface2D > opengeode_mesh_api
        convert_grid_into_polygonal_surface( const Grid2D& grid );

    /*!
     * Return a polygonal surface with one quadrangle per leaf of the 2D octree
     * (in the order of the leaves() of the octree), vertices shared between
     * leaves at the same lattice position, and the cell attributes of the
     * leaves transferred to the polygons
     *
     * The vertices are the leaf corners.
     * @warning The mesh is non-conforming at level jumps: hanging vertices are
     * not inserted in the coarser cells, so adjacencies across level jumps
     * are missing. It is meant for visualization and export.
     */
    [[nodiscard]] std::unique_ptr< PolygonalSurface2D > opengeode_mesh_api
        convert_octree_into_polygonal_surface( const Octree2D& octree );

    [[nodiscard]] std::unique_ptr< TriangulatedSurface2D > opengeode_mesh_api
        convert_grid_into_densified_triangulated_surface( const Grid2D& grid,
            absl::Span< const geode::index_t > cells_to_densify );

    /*!
     * Replace, in place, every polygon with more than three vertices by
     * triangles
     */
    template < index_t dimension >
    void triangulate_surface_mesh( SurfaceMesh< dimension >& surface );

    template < index_t dimension >
    void triangulate_surface_mesh( const SurfaceMesh< dimension >& surface,
        SurfaceMeshBuilder< dimension >& builder );

    /*!
     * Return a 3D surface mesh built from the 2D one by inserting a coordinate
     * along the axis axis_to_add, set to axis_coordinate
     */
    [[nodiscard]] std::unique_ptr< SurfaceMesh3D > opengeode_mesh_api
        convert_surface_mesh2d_into_3d( const SurfaceMesh2D& surface2d,
            local_index_t axis_to_add,
            double axis_coordinate );

    /*!
     * Return a 2D surface mesh built from the 3D one by removing the coordinate
     * along the axis axis_to_remove
     */
    [[nodiscard]] std::unique_ptr< SurfaceMesh2D >
        opengeode_mesh_api convert_surface_mesh3d_into_2d(
            const SurfaceMesh3D& surface3d, local_index_t axis_to_remove );

    /*!
     * Return a 3D polygonal surface built from the 2D one by inserting a
     * coordinate along the axis axis_to_add, set to axis_coordinate
     */
    [[nodiscard]] std::unique_ptr< PolygonalSurface3D >
        opengeode_mesh_api convert_polygonal_surface2d_into_3d(
            const PolygonalSurface2D& surface2d,
            local_index_t axis_to_add,
            double axis_coordinate );

    /*!
     * Return a 2D polygonal surface built from the 3D one by removing the
     * coordinate along the axis axis_to_remove
     */
    [[nodiscard]] std::unique_ptr< PolygonalSurface2D >
        opengeode_mesh_api convert_polygonal_surface3d_into_2d(
            const PolygonalSurface3D& surface3d, local_index_t axis_to_remove );

    /*!
     * Return a 3D triangulated surface built from the 2D one by inserting a
     * coordinate along the axis axis_to_add, set to axis_coordinate
     */
    [[nodiscard]] std::unique_ptr< TriangulatedSurface3D >
        opengeode_mesh_api convert_triangulated_surface2d_into_3d(
            const TriangulatedSurface2D& surface2d,
            local_index_t axis_to_add,
            double axis_coordinate );

    /*!
     * Return a 2D triangulated surface built from the 3D one by removing the
     * coordinate along the axis axis_to_remove
     */
    [[nodiscard]] std::unique_ptr< TriangulatedSurface2D >
        opengeode_mesh_api convert_triangulated_surface3d_into_2d(
            const TriangulatedSurface3D& surface3d,
            local_index_t axis_to_remove );
} // namespace geode