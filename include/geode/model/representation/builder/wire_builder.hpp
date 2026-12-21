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
#include <geode/model/mixin/builder/topology_builder.hpp>
#include <geode/model/mixin/core/corner_collections.hpp>
#include <geode/model/mixin/core/corners.hpp>
#include <geode/model/mixin/core/line_collections.hpp>
#include <geode/model/mixin/core/lines.hpp>
#include <geode/model/mixin/core/model_boundaries.hpp>
#include <geode/model/mixin/core/topology.hpp>
#include <geode/model/representation/core/mapping.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    FORWARD_DECLARATION_DIMENSION_CLASS( EdgedCurve );
    FORWARD_DECLARATION_DIMENSION_CLASS( PointSet );
    ALIAS_1D( Point );
    ALIAS_1D( Corner );
    ALIAS_1D( EdgedCurve );
    ALIAS_1D( PointSet );
    ALIAS_1D( Line );
    ALIAS_1D( ModelBoundary );
    ALIAS_1D( CornerCollection );
    ALIAS_1D( LineCollection );
    class Wire;
    struct uuid;
} // namespace geode

namespace geode
{
    /*!
     * Builder of a Wire: the only way to modify it. It also gives the builders
     * of the component meshes and inherits the methods of the topology,
     * component and collection builders
     *
     * The builder does not enforce that the Wire is a linear chain (no
     * branching, connected): this is meant to be checked afterwards (by the
     * Inspector).
     */
    class opengeode_model_api WireBuilder : public TopologyBuilder,
                                            public CornersBuilder1D,
                                            public LinesBuilder1D,
                                            public ModelBoundariesBuilder1D,
                                            public CornerCollectionsBuilder1D,
                                            public LineCollectionsBuilder1D,
                                            public IdentifierBuilder
    {
        OPENGEODE_DISABLE_COPY( WireBuilder );

    public:
        static constexpr index_t dim{ 1 };

        /*!
         * Build a builder of the Wire
         */
        explicit WireBuilder( Wire& wire );
        WireBuilder( WireBuilder&& other ) = default;

        /*!
         * Copy the components, relationships, unique vertices and geometry of
         * wire into the empty Wire, and return the ModelCopyMapping from the
         * uuids of wire to the new ones; the name of wire is copied too if it
         * has one
         * @exception OpenGeodeException if the Wire is not empty (data error)
         */
        ModelCopyMapping copy( const Wire& wire );

        ModelCopyMapping copy_components( const Wire& wire );

        void copy_components( ModelCopyMapping& mapping, const Wire& wire );

        void copy_component_geometry(
            const ModelCopyMapping& mapping, const Wire& wire );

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

        void add_corner( const uuid& corner_id );

        void add_corner( const uuid& corner_id, const MeshImpl& impl );

        void add_line( const uuid& line_id );

        void add_line( const uuid& line_id, const MeshImpl& impl );

        void add_model_boundary( const uuid& model_boundary_id );

        void add_corner_collection( const uuid& corner_collection_id );

        void add_line_collection( const uuid& line_collection_id );

        void update_corner_mesh(
            const Corner1D& corner, std::unique_ptr< PointSet1D > mesh );

        void update_line_mesh(
            const Line1D& line, std::unique_ptr< EdgedCurve1D > mesh );

        /*!
         * Remove the corner from the model with all its relationships and the
         * identification of its vertices; the unique vertices left without any
         * component vertex are kept (delete_isolated_vertices removes them)
         */
        void remove_corner( const Corner1D& corner );

        /*!
         * Remove the line from the model with all its relationships and the
         * identification of its vertices; the unique vertices left without any
         * component vertex are kept (delete_isolated_vertices removes them)
         */
        void remove_line( const Line1D& line );

        /*!
         * Remove several corners at once (faster than removing them one by one)
         */
        void remove_corners( absl::Span< const uuid > corner_ids );

        /*!
         * Remove several lines at once (faster than removing them one by one)
         */
        void remove_lines( absl::Span< const uuid > line_ids );

        /*!
         * Remove the ModelBoundary and its relationships; its items are kept
         */
        void remove_model_boundary( const ModelBoundary1D& boundary );

        /*!
         * Remove the CornerCollection and its relationships; its items are kept
         */
        void remove_corner_collection( const CornerCollection1D& collection );

        /*!
         * Remove the LineCollection and its relationships; its items are kept
         */
        void remove_line_collection( const LineCollection1D& collection );

        /*!
         * Make the Corner a boundary of the Line
         */
        void add_corner_line_boundary_relationship(
            const Corner1D& corner, const Line1D& line );

        /*!
         * Make the Corner internal to the Line
         */
        void add_corner_line_internal_relationship(
            const Corner1D& corner, const Line1D& line );

        /*!
         * Add the Corner to the ModelBoundary
         */
        void add_corner_in_model_boundary(
            const Corner1D& corner, const ModelBoundary1D& boundary );

        /*!
         * Add the Corner to the CornerCollection
         */
        void add_corner_in_corner_collection(
            const Corner1D& corner, const CornerCollection1D& collection );

        /*!
         * Add the Line to the LineCollection
         */
        void add_line_in_line_collection(
            const Line1D& line, const LineCollection1D& collection );

        void set_point( index_t unique_vertex, const Point1D& point );

    private:
        Wire& wire_;
    };
} // namespace geode
