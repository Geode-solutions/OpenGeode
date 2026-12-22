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
     * Mappings between model elements and output mesh elements, filled by the
     * convert_xxx_into_curve, _surface and _solid functions (each says which
     * ones it fills). Model elements which are not part of the output mesh are
     * not mapped; the unfilled mappings are empty
     *
     * For instance, Corners not on any Line are not mapped in the curve
     * conversion, nor Lines not on any Surface edge in the surface conversion.
     */
    struct ModelToMeshMappings
    {
        using MeshElementToIndexMapping =
            BijectiveMapping< MeshElement, index_t >;

        /*!
         * Mapping from (Corner uuid, 0), its single vertex, to the output mesh
         * vertex; only the Corners whose vertex is in the output mesh are
         * mapped
         */
        MeshElementToIndexMapping corner_vertices_mapping;
        /*!
         * Mapping from (Line uuid, edge index) to the output mesh edge; only
         * the Line edges which are edges of the output mesh are mapped
         */
        MeshElementToIndexMapping line_edges_mapping;
        /*!
         * Mapping from (Surface uuid, polygon index) to the output mesh
         * polygon, or, in the solid conversion, to the output solid facet
         * coincident with the polygon (mesh facets are enabled by the
         * conversion)
         */
        MeshElementToIndexMapping surface_polygons_mapping;
        /*!
         * Mapping from (Block uuid, polyhedron index) to the output solid
         * polyhedron
         */
        MeshElementToIndexMapping solid_polyhedra_mapping;
        /*!
         * Mapping from the unique vertices of the model to the output mesh
         * vertices; only the unique vertices used by the output mesh are mapped
         */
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

    /*!
     * Return (EdgedCurve2D, ModelToMeshMappings): the curve made of the edges
     * of all the Lines of the Section. The mappings filled are
     * line_edges_mapping (all the Line edges), corner_vertices_mapping (the
     * Corners on a Line) and unique_vertices_mapping; the others are empty
     */
    [[nodiscard]] std::tuple< std::unique_ptr< EdgedCurve2D >,
        ModelToMeshMappings > opengeode_model_api
        convert_section_into_curve( const Section& section );

    /*!
     * Return (SurfaceMesh2D, ModelToMeshMappings): the surface made of the
     * polygons of all the Surfaces of the Section, vertices being shared
     * according to the unique vertices. The mappings filled are
     * surface_polygons_mapping (all the polygons), line_edges_mapping (the Line
     * edges which are edges of the surface), corner_vertices_mapping and
     * unique_vertices_mapping; solid_polyhedra_mapping is empty
     */
    [[nodiscard]] std::tuple< std::unique_ptr< SurfaceMesh2D >,
        ModelToMeshMappings > opengeode_model_api
        convert_section_into_surface( const Section& section );

    /*!
     * Return (EdgedCurve3D, ModelToMeshMappings): the curve made of the edges
     * of all the Lines of the BRep. The mappings filled are line_edges_mapping
     * (all the Line edges), corner_vertices_mapping (the Corners on a Line) and
     * unique_vertices_mapping; the others are empty
     */
    [[nodiscard]] std::tuple< std::unique_ptr< EdgedCurve3D >,
        ModelToMeshMappings >
        opengeode_model_api convert_brep_into_curve( const BRep& brep );

    /*!
     * Return (SurfaceMesh3D, ModelToMeshMappings): the surface made of the
     * polygons of all the Surfaces of the BRep, vertices being shared according
     * to the unique vertices. The mappings filled are surface_polygons_mapping
     * (all the polygons), line_edges_mapping (the Line edges which are edges of
     * the surface), corner_vertices_mapping and unique_vertices_mapping;
     * solid_polyhedra_mapping is empty
     */
    [[nodiscard]] std::tuple< std::unique_ptr< SurfaceMesh3D >,
        ModelToMeshMappings >
        opengeode_model_api convert_brep_into_surface( const BRep& brep );

    /*!
     * Return (SolidMesh3D, ModelToMeshMappings): the solid made of the
     * polyhedra of all the Blocks of the BRep, vertices being shared according
     * to the unique vertices. The mappings filled are solid_polyhedra_mapping,
     * unique_vertices_mapping and, only if the solid has polyhedra,
     * surface_polygons_mapping (to the solid facets), line_edges_mapping and
     * corner_vertices_mapping; they stay empty otherwise
     * @exception OpenGeodeException if a unique vertex is not in a Block (data
     * error)
     */
    [[nodiscard]] std::tuple< std::unique_ptr< SolidMesh3D >,
        ModelToMeshMappings >
        opengeode_model_api convert_brep_into_solid( const BRep& brep );

    /*!
     * Return (TriangulatedSurface3D, ModelToMeshMappings): the surface bounding
     * the Block, made of the triangles of all its boundary Surfaces, vertices
     * being shared according to the unique vertices, with polygon orientations
     * made consistent across the Surfaces (not necessarily pointing outward).
     * The mappings filled are surface_polygons_mapping (all the boundary
     * polygons) and unique_vertices_mapping; the others are empty
     * @exception OpenGeodeException if a boundary Surface polygon is not a
     * triangle, or if the orientations cannot be made consistent (data error).
     */
    [[nodiscard]] std::tuple< std::unique_ptr< TriangulatedSurface3D >,
        ModelToMeshMappings >
        opengeode_model_api convert_block_boundaries_into_surface(
            const BRep& brep, const Block3D& block );
} // namespace geode