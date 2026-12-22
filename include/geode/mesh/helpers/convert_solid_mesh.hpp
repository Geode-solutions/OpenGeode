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
    FORWARD_DECLARATION_DIMENSION_CLASS( SolidMesh );
    FORWARD_DECLARATION_DIMENSION_CLASS( Grid );
    FORWARD_DECLARATION_DIMENSION_CLASS( Octree );
    FORWARD_DECLARATION_DIMENSION_CLASS( TetrahedralSolid );
    FORWARD_DECLARATION_DIMENSION_CLASS( HybridSolid );
    ALIAS_3D( SolidMesh );
    ALIAS_3D( Grid );
    ALIAS_3D( Octree );
    ALIAS_3D( TetrahedralSolid );
    ALIAS_3D( HybridSolid );
} // namespace geode

namespace geode
{
    /*!
     * Return the solid converted into a tetrahedral solid, or std::nullopt if
     * some polyhedron is not a tetrahedron; a regular grid is converted by
     * splitting its cells into tetrahedra
     */
    [[nodiscard]] std::optional< std::unique_ptr< TetrahedralSolid3D > >
        opengeode_mesh_api convert_solid_mesh_into_tetrahedral_solid(
            const SolidMesh3D& solid );

    /*
     * Coordinate reference systems (CRSs) of the grid conversions below: the
     * CRSs of a RegularGrid are copied like those of any mesh. Each grid CRS
     * of a LightRegularGrid (a coordinate system) gives a CRS of the same
     * name in the main CRS manager of the output mesh, whose values are the
     * vertex points in this coordinate system. The values of the vertices
     * created by densification are interpolated.
     */
    /*!
     * Return a tetrahedral solid obtained by splitting every cell of the 3D
     * grid into tetrahedra
     */
    [[nodiscard]] std::unique_ptr< TetrahedralSolid3D > opengeode_mesh_api
        convert_grid_into_tetrahedral_solid( const Grid3D& grid );

    [[nodiscard]] std::unique_ptr< HybridSolid3D >
        opengeode_mesh_api convert_grid_into_hybrid_solid( const Grid3D& grid );

    /*!
     * Return a hybrid solid with one hexahedron per leaf of the 3D octree (in
     * the order of the leaves() of the octree), vertices shared between leaves
     * at the same lattice position, and the cell attributes of the leaves
     * transferred to the polyhedra
     *
     * The vertices are the leaf corners.
     * @warning The mesh is non-conforming at level jumps: hanging vertices are
     * not inserted in the coarser cells, so adjacencies across level jumps
     * are missing. It is meant for visualization and export.
     */
    [[nodiscard]] std::unique_ptr< HybridSolid3D > opengeode_mesh_api
        convert_octree_into_hybrid_solid( const Octree3D& octree );

    [[nodiscard]] std::unique_ptr< TetrahedralSolid3D > opengeode_mesh_api
        convert_grid_into_densified_tetrahedral_solid( const Grid3D& grid,
            absl::Span< const geode::index_t > cells_to_densify );

    [[nodiscard]] std::optional< std::unique_ptr< HybridSolid3D > >
        opengeode_mesh_api convert_solid_mesh_into_hybrid_solid(
            const SolidMesh3D& solid );
} // namespace geode