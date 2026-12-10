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
     * Class managing modification of a Wire.
     * The builder does not enforce that the Wire is a linear chain (no
     * branching, connected): this is meant to be checked afterwards (by the
     * Inspector).
     * @extends CornersBuilder
     * @extends LinesBuilder
     * @extends ModelBoundariesBuilder
     * @extends CornerCollectionsBuilder1D
     * @extends LineCollectionsBuilder1D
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

        explicit WireBuilder( Wire& wire );
        WireBuilder( WireBuilder&& other ) = default;

        ModelCopyMapping copy( const Wire& wire );

        ModelCopyMapping copy_components( const Wire& wire );

        void copy_components( ModelCopyMapping& mapping, const Wire& wire );

        void copy_component_geometry(
            const ModelCopyMapping& mapping, const Wire& wire );

        [[nodiscard]] const uuid& add_corner();

        [[nodiscard]] const uuid& add_corner( const MeshImpl& impl );

        [[nodiscard]] const uuid& add_line();

        [[nodiscard]] const uuid& add_line( const MeshImpl& impl );

        [[nodiscard]] const uuid& add_model_boundary();

        [[nodiscard]] const uuid& add_corner_collection();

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

        void remove_corner( const Corner1D& corner );

        void remove_line( const Line1D& line );

        /*!
         * Remove several corners at once (faster than removing them one by one)
         */
        void remove_corners( absl::Span< const uuid > corner_ids );

        /*!
         * Remove several lines at once (faster than removing them one by one)
         */
        void remove_lines( absl::Span< const uuid > line_ids );

        void remove_model_boundary( const ModelBoundary1D& boundary );

        void remove_corner_collection( const CornerCollection1D& collection );

        void remove_line_collection( const LineCollection1D& collection );

        void add_corner_line_boundary_relationship(
            const Corner1D& corner, const Line1D& line );

        void add_corner_line_internal_relationship(
            const Corner1D& corner, const Line1D& line );

        void add_corner_in_model_boundary(
            const Corner1D& corner, const ModelBoundary1D& boundary );

        void add_corner_in_corner_collection(
            const Corner1D& corner, const CornerCollection1D& collection );

        void add_line_in_line_collection(
            const Line1D& line, const LineCollection1D& collection );

        void set_point( index_t unique_vertex, const Point1D& point );

    private:
        Wire& wire_;
    };
} // namespace geode
