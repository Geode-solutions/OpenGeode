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

#include <geode/basic/identifier_builder.hpp>
#include <geode/basic/mapping.hpp>

#include <geode/model/common.hpp>
#include <geode/model/mixin/builder/corner_collections_builder.hpp>
#include <geode/model/mixin/builder/corners_builder.hpp>
#include <geode/model/mixin/builder/line_collections_builder.hpp>
#include <geode/model/mixin/builder/lines_builder.hpp>
#include <geode/model/mixin/builder/model_boundaries_builder.hpp>
#include <geode/model/mixin/builder/surface_collections_builder.hpp>
#include <geode/model/mixin/builder/surfaces_builder.hpp>
#include <geode/model/mixin/builder/topology_builder.hpp>
#include <geode/model/mixin/core/corner_collections.hpp>
#include <geode/model/mixin/core/corners.hpp>
#include <geode/model/mixin/core/line_collections.hpp>
#include <geode/model/mixin/core/lines.hpp>
#include <geode/model/mixin/core/model_boundaries.hpp>
#include <geode/model/mixin/core/surface_collections.hpp>
#include <geode/model/mixin/core/surfaces.hpp>
#include <geode/model/mixin/core/topology.hpp>
#include <geode/model/representation/core/mapping.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    FORWARD_DECLARATION_DIMENSION_CLASS( EdgedCurve );
    FORWARD_DECLARATION_DIMENSION_CLASS( PointSet );
    FORWARD_DECLARATION_DIMENSION_CLASS( SurfaceMesh );
    ALIAS_2D( Point );
    ALIAS_2D( Corner );
    ALIAS_2D( EdgedCurve );
    ALIAS_2D( PointSet );
    ALIAS_2D( Line );
    ALIAS_2D( Surface );
    ALIAS_2D( SurfaceMesh );
    ALIAS_2D( ModelBoundary );
    ALIAS_2D( CornerCollection );
    ALIAS_2D( LineCollection );
    ALIAS_2D( SurfaceCollection );
    class Section;
    struct uuid;
} // namespace geode

namespace geode
{
    /*!
     * Builder of a Section: the only way to modify it. It also gives the
     * builders of the component meshes and inherits the methods of the
     * topology, component and collection builders
     */
    class opengeode_model_api SectionBuilder
        : public TopologyBuilder,
          public CornersBuilder2D,
          public LinesBuilder2D,
          public SurfacesBuilder2D,
          public ModelBoundariesBuilder2D,
          public CornerCollectionsBuilder2D,
          public LineCollectionsBuilder2D,
          public SurfaceCollectionsBuilder2D,
          public IdentifierBuilder
    {
        OPENGEODE_DISABLE_COPY( SectionBuilder );

    public:
        static constexpr index_t dim{ 2 };

        /*!
         * Build a builder of the Section
         */
        explicit SectionBuilder( Section& section );
        SectionBuilder( SectionBuilder&& other ) = default;

        /*!
         * Copy the components, relationships, unique vertices and geometry of
         * section into the empty Section, and return the ModelCopyMapping from
         * the uuids of section to the new ones; the name of section is copied
         * too if it has one
         * @exception OpenGeodeException if the Section is not empty (data
         * error): use SectionConcatener to add to a non-empty Section
         */
        ModelCopyMapping copy( const Section& section );

        void replace_components_meshes_by_others(
            Section&& other, const ModelCopyMapping& mapping );

        ModelCopyMapping copy_components( const Section& section );

        void copy_components(
            ModelCopyMapping& mapping, const Section& section );

        void copy_component_geometry(
            const ModelCopyMapping& mapping, const Section& section );

        /*!
         * Create a corner with the default mesh implementation, register it in
         * the model (also for the unique vertices) and return its uuid
         */
        [[nodiscard]] const uuid& add_corner();

        /*!
         * Create a corner whose mesh uses the given implementation, register it
         * in the model (also for the unique vertices) and return its uuid
         */
        [[nodiscard]] const uuid& add_corner( const MeshImpl& impl );

        /*!
         * Create a line with the default mesh implementation, register it in
         * the model (also for the unique vertices) and return its uuid
         */
        [[nodiscard]] const uuid& add_line();

        /*!
         * Create a line whose mesh uses the given implementation, register it
         * in the model (also for the unique vertices) and return its uuid
         */
        [[nodiscard]] const uuid& add_line( const MeshImpl& impl );

        /*!
         * Create a surface with the default mesh implementation, register it in
         * the model (also for the unique vertices) and return its uuid
         */
        [[nodiscard]] const uuid& add_surface();

        /*!
         * Create a surface whose mesh uses the given implementation, register
         * it in the model (also for the unique vertices) and return its uuid
         */
        [[nodiscard]] const uuid& add_surface( const MeshImpl& impl );

        /*!
         * Create a ModelBoundary, register it in the model and return its uuid
         */
        [[nodiscard]] const uuid& add_model_boundary();

        /*!
         * Create a CornerCollection, register it in the model and return its
         * uuid
         */
        [[nodiscard]] const uuid& add_corner_collection();

        /*!
         * Create a LineCollection, register it in the model and return its uuid
         */
        [[nodiscard]] const uuid& add_line_collection();

        /*!
         * Create a SurfaceCollection, register it in the model and return its
         * uuid
         */
        [[nodiscard]] const uuid& add_surface_collection();

        void add_corner( const uuid& corner_id );

        void add_corner( const uuid& corner_id, const MeshImpl& impl );

        void add_line( const uuid& line_id );

        void add_line( const uuid& line_id, const MeshImpl& impl );

        void add_surface( const uuid& surface_id );

        void add_surface( const uuid& surface_id, const MeshImpl& impl );

        void add_model_boundary( const uuid& model_boundary_id );

        void add_corner_collection( const uuid& corner_collection_id );

        void add_line_collection( const uuid& line_collection_id );

        void add_surface_collection( const uuid& surface_collection_id );

        void update_corner_mesh(
            const Corner2D& corner, std::unique_ptr< PointSet2D > mesh );

        void update_line_mesh(
            const Line2D& line, std::unique_ptr< EdgedCurve2D > mesh );

        void update_surface_mesh(
            const Surface2D& surface, std::unique_ptr< SurfaceMesh2D > mesh );

        /*!
         * Remove the corner from the model with all its relationships and the
         * identification of its vertices; the unique vertices left without any
         * component vertex are kept (delete_isolated_vertices removes them)
         */
        void remove_corner( const Corner2D& corner );

        /*!
         * Remove the line from the model with all its relationships and the
         * identification of its vertices; the unique vertices left without any
         * component vertex are kept (delete_isolated_vertices removes them)
         */
        void remove_line( const Line2D& line );

        /*!
         * Remove the surface from the model with all its relationships and the
         * identification of its vertices; the unique vertices left without any
         * component vertex are kept (delete_isolated_vertices removes them)
         */
        void remove_surface( const Surface2D& surface );

        /*!
         * Remove several corners at once (faster than removing them one by one)
         */
        void remove_corners( absl::Span< const uuid > corner_ids );

        /*!
         * Remove several lines at once (faster than removing them one by one)
         */
        void remove_lines( absl::Span< const uuid > line_ids );

        /*!
         * Remove several surfaces at once (faster than removing them one by
         * one)
         */
        void remove_surfaces( absl::Span< const uuid > surface_ids );

        /*!
         * Remove the ModelBoundary and its relationships; its items are kept
         */
        void remove_model_boundary( const ModelBoundary2D& boundary );

        /*!
         * Remove the CornerCollection and its relationships; its items are kept
         */
        void remove_corner_collection( const CornerCollection2D& collection );

        /*!
         * Remove the LineCollection and its relationships; its items are kept
         */
        void remove_line_collection( const LineCollection2D& collection );

        /*!
         * Remove the SurfaceCollection and its relationships; its items are
         * kept
         */
        void remove_surface_collection( const SurfaceCollection2D& collection );

        /*!
         * Make the Corner a boundary of the Line
         */
        void add_corner_line_boundary_relationship(
            const Corner2D& corner, const Line2D& line );

        /*!
         * Make the Line a boundary of the Surface
         */
        void add_line_surface_boundary_relationship(
            const Line2D& line, const Surface2D& surface );

        /*!
         * Make the Corner internal to the Line
         */
        void add_corner_line_internal_relationship(
            const Corner2D& corner, const Line2D& line );

        /*!
         * Make the Corner internal to the Surface
         */
        void add_corner_surface_internal_relationship(
            const Corner2D& corner, const Surface2D& surface );

        /*!
         * Make the Line internal to the Surface
         */
        void add_line_surface_internal_relationship(
            const Line2D& line, const Surface2D& surface );

        /*!
         * Add the Line to the ModelBoundary
         */
        void add_line_in_model_boundary(
            const Line2D& line, const ModelBoundary2D& boundary );

        /*!
         * Add the Corner to the CornerCollection
         */
        void add_corner_in_corner_collection(
            const Corner2D& surface, const CornerCollection2D& collection );

        /*!
         * Add the Line to the LineCollection
         */
        void add_line_in_line_collection(
            const Line2D& surface, const LineCollection2D& collection );

        /*!
         * Add the Surface to the SurfaceCollection
         */
        void add_surface_in_surface_collection(
            const Surface2D& surface, const SurfaceCollection2D& collection );

        void set_point( index_t unique_vertex, const Point2D& point );

    private:
        Section& section_;
    };
} // namespace geode
