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

#include <geode/basic/mapping.hpp>

#include <geode/mesh/core/mesh_element.hpp>

#include <geode/model/common.hpp>

#include <memory>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( EdgedCurve );
    FORWARD_DECLARATION_DIMENSION_CLASS( SurfaceMesh );
    FORWARD_DECLARATION_DIMENSION_CLASS( SolidMesh );
    FORWARD_DECLARATION_DIMENSION_CLASS( TriangulatedSurface );
    FORWARD_DECLARATION_DIMENSION_CLASS( Block );
    ALIAS_2D_AND_3D( EdgedCurve );
    ALIAS_2D_AND_3D( SurfaceMesh );
    ALIAS_3D( SolidMesh );
    ALIAS_3D( TriangulatedSurface );
    ALIAS_3D( Block );
    class BRep;
    class Section;
    struct uuid;
} // namespace geode

namespace geode
{
    /*!
     * Mappings between model elements and output mesh elements.
     * Model elements which are not part of the output mesh are not mapped
     * (e.g. Corners not on any Line in the curve conversion, Lines not on
     * any Surface edge in the surface conversion).
     */
    struct ModelToMeshMappings
    {
        using MeshElementToIndexMapping =
            BijectiveMapping< MeshElement, index_t >;

        MeshElementToIndexMapping corner_vertices_mapping;
        MeshElementToIndexMapping line_edges_mapping;
        MeshElementToIndexMapping surface_polygons_mapping;
        MeshElementToIndexMapping solid_polyhedra_mapping;
        BijectiveMapping< index_t > unique_vertices_mapping;
    };

    /*
     * Coordinate reference systems (CRSs) of the conversions below: the
     * output mesh keeps the CRSs common to every contributing component mesh
     * (same name, same dimension), e.g. every Line mesh for a curve. An
     * output vertex takes the CRS values of its first component mesh vertex.
     * The active CRS of the output main CRS manager holds the converted
     * points.
     */

    [[nodiscard]] std::tuple< std::unique_ptr< EdgedCurve2D >,
        ModelToMeshMappings > opengeode_model_api
        convert_section_into_curve( const Section& section );

    [[nodiscard]] std::tuple< std::unique_ptr< SurfaceMesh2D >,
        ModelToMeshMappings > opengeode_model_api
        convert_section_into_surface( const Section& section );

    [[nodiscard]] std::tuple< std::unique_ptr< EdgedCurve3D >,
        ModelToMeshMappings >
        opengeode_model_api convert_brep_into_curve( const BRep& brep );

    [[nodiscard]] std::tuple< std::unique_ptr< SurfaceMesh3D >,
        ModelToMeshMappings >
        opengeode_model_api convert_brep_into_surface( const BRep& brep );

    [[nodiscard]] std::tuple< std::unique_ptr< SolidMesh3D >,
        ModelToMeshMappings >
        opengeode_model_api convert_brep_into_solid( const BRep& brep );

    /*!
     * Builds the triangulated surface bounding a Block: the triangles of all
     * its boundary Surfaces, vertices being shared according to the unique
     * vertices, with polygon orientations made consistent across the
     * Surfaces (not necessarily pointing outward).
     * The mappings filled are surface_polygons_mapping (all the boundary
     * polygons) and unique_vertices_mapping; the others are empty.
     * @exception OpenGeodeException (data) if a boundary Surface polygon is
     * not a triangle, or if the orientations cannot be made consistent.
     */
    [[nodiscard]] std::tuple< std::unique_ptr< TriangulatedSurface3D >,
        ModelToMeshMappings >
        opengeode_model_api convert_block_boundaries_into_surface(
            const BRep& brep, const Block3D& block );
} // namespace geode