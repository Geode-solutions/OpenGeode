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

#include <geode/basic/algorithm.hpp>
#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/identifier.hpp>

#include <geode/model/common.hpp>
#include <geode/model/mixin/core/corner_collections.hpp>
#include <geode/model/mixin/core/corners.hpp>
#include <geode/model/mixin/core/line_collections.hpp>
#include <geode/model/mixin/core/lines.hpp>
#include <geode/model/mixin/core/model_boundaries.hpp>
#include <geode/model/mixin/core/topology.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( BoundingBox );
    FORWARD_DECLARATION_DIMENSION_CLASS( Component );
    ALIAS_1D( BoundingBox );
    ALIAS_1D( Component );
    ALIAS_1D( Corner );
    ALIAS_1D( CornerCollection );
    ALIAS_1D( Line );
    ALIAS_1D( LineCollection );
    ALIAS_1D( ModelBoundary );
    class WireBuilder;
} // namespace geode

namespace geode
{
    /*!
     * A 1D model made of Corners and Lines linked by boundary relationships (a
     * Line is bounded by Corners), internal relationships, and organized by
     * ModelBoundaries and collections. The linearity of the chain (connected,
     * no branching) is not enforced by the WireBuilder. A Wire is modified
     * through WireBuilder. Besides its own methods it inherits those of the
     * Topology and of the component containers
     *
     * A Wire is a chain of Lines between Corners, the 1D sibling of Section
     * (2D) and BRep (3D). Its linearity is meant to be checked afterwards (by
     * the Inspector). The items of its ModelBoundaries are Corners (the ends of
     * the chain). This class provides classes for range-based iteration on
     * Component boundaries and incidences.
     */
    class opengeode_model_api Wire : public Topology,
                                     public Corners1D,
                                     public Lines1D,
                                     public ModelBoundaries1D,
                                     public CornerCollections1D,
                                     public LineCollections1D,
                                     public Identifier
    {
    public:
        static constexpr index_t dim{ 1 };
        using Builder = WireBuilder;
        using MeshComponents = std::tuple< Corners1D, Lines1D >;
        using CollectionComponents = std::
            tuple< ModelBoundaries1D, CornerCollections1D, LineCollections1D >;
        using Components = tuple_cat< MeshComponents, CollectionComponents >;

        class opengeode_model_api BoundaryCornerRange
            : public Relationships::BoundaryRangeIterator
        {
        public:
            BoundaryCornerRange( const Wire& wire, const Line1D& line );
            BoundaryCornerRange( const BoundaryCornerRange& range );
            ~BoundaryCornerRange();

            [[nodiscard]] const BoundaryCornerRange& begin() const;

            [[nodiscard]] const BoundaryCornerRange& end() const;

            [[nodiscard]] const Corner1D& operator*() const;

        private:
            const Wire& wire_;
        };

        class opengeode_model_api IncidentLineRange
            : public Relationships::IncidenceRangeIterator
        {
        public:
            IncidentLineRange( const Wire& wire, const Corner1D& corner );
            IncidentLineRange( const IncidentLineRange& range );
            ~IncidentLineRange();

            [[nodiscard]] const IncidentLineRange& begin() const;

            [[nodiscard]] const IncidentLineRange& end() const;

            [[nodiscard]] const Line1D& operator*() const;

        private:
            const Wire& wire_;
        };

        class opengeode_model_api InternalCornerRange
            : public Relationships::InternalRangeIterator
        {
        public:
            InternalCornerRange( const Wire& wire, const Line1D& line );
            InternalCornerRange( const InternalCornerRange& range );
            ~InternalCornerRange();

            [[nodiscard]] const InternalCornerRange& begin() const;

            [[nodiscard]] const InternalCornerRange& end() const;

            void operator++();

            [[nodiscard]] const Corner1D& operator*() const;

        private:
            const Wire& wire_;
        };

        class opengeode_model_api EmbeddingLineRange
            : public Relationships::EmbeddingRangeIterator
        {
        public:
            EmbeddingLineRange( const Wire& wire, const Corner1D& corner );
            EmbeddingLineRange( const EmbeddingLineRange& range );
            ~EmbeddingLineRange();

            [[nodiscard]] const EmbeddingLineRange& begin() const;

            [[nodiscard]] const EmbeddingLineRange& end() const;

            void operator++();

            [[nodiscard]] const Line1D& operator*() const;

        private:
            const Wire& wire_;
        };

        class opengeode_model_api ItemCornerRange
            : public Relationships::ItemRangeIterator
        {
        public:
            ItemCornerRange(
                const Wire& wire, const ModelBoundary1D& boundary );
            ItemCornerRange(
                const Wire& wire, const CornerCollection1D& collection );
            ItemCornerRange( const ItemCornerRange& range );
            ~ItemCornerRange();

            [[nodiscard]] const ItemCornerRange& begin() const;

            [[nodiscard]] const ItemCornerRange& end() const;

            [[nodiscard]] const Corner1D& operator*() const;

        private:
            const Wire& wire_;
        };

        class opengeode_model_api ItemLineRange
            : public Relationships::ItemRangeIterator
        {
        public:
            ItemLineRange(
                const Wire& wire, const LineCollection1D& collection );
            ItemLineRange( const ItemLineRange& range );
            ~ItemLineRange();

            [[nodiscard]] const ItemLineRange& begin() const;

            [[nodiscard]] const ItemLineRange& end() const;

            [[nodiscard]] const Line1D& operator*() const;

        private:
            const Wire& wire_;
        };

    public:
        /*!
         * Build an empty Wire
         */
        Wire();
        Wire( BITSERY );
        Wire( Wire&& wire ) noexcept;
        Wire& operator=( Wire&& wire );
        ~Wire();

        [[nodiscard]] Wire clone() const;

        /*!
         * Return the component of the Wire with the given uuid, whatever its
         * type
         * @exception OpenGeodeException if the Wire has no component with this
         * uuid (data error)
         */
        [[nodiscard]] const Component1D& component( const uuid& id ) const;

        [[nodiscard]] BoundaryCornerRange boundaries(
            const Line1D& line ) const;

        [[nodiscard]] IncidentLineRange incidences(
            const Corner1D& corner ) const;

        /*!
         * Return the number of Corners internal to the Line, i.e. lying on it
         * without being one of its boundaries
         */
        [[nodiscard]] index_t nb_internal_corners( const Line1D& line ) const;

        [[nodiscard]] InternalCornerRange internal_corners(
            const Line1D& line ) const;

        /*!
         * Return the number of Lines in which the Corner is internal
         */
        [[nodiscard]] index_t nb_embedding_lines(
            const Corner1D& corner ) const;

        [[nodiscard]] EmbeddingLineRange embedding_lines(
            const Corner1D& corner ) const;

        [[nodiscard]] ItemCornerRange model_boundary_items(
            const ModelBoundary1D& boundary ) const;

        [[nodiscard]] ItemCornerRange corner_collection_items(
            const CornerCollection1D& collection ) const;

        [[nodiscard]] ItemLineRange line_collection_items(
            const LineCollection1D& collection ) const;

        /*!
         * Return true if the Corner is a boundary of the Line
         */
        [[nodiscard]] bool is_boundary(
            const Corner1D& corner, const Line1D& line ) const;

        /*!
         * Return true if the Corner is internal to the Line
         */
        [[nodiscard]] bool is_internal(
            const Corner1D& corner, const Line1D& line ) const;

        /*!
         * Return true if the Corner belongs to the ModelBoundary
         */
        [[nodiscard]] bool is_model_boundary_item(
            const Corner1D& corner, const ModelBoundary1D& boundary ) const;

        /*!
         * Return true if the Corner belongs to the CornerCollection
         */
        [[nodiscard]] bool is_corner_collection_item( const Corner1D& corner,
            const CornerCollection1D& collection ) const;

        /*!
         * Return true if the Line belongs to the LineCollection
         */
        [[nodiscard]] bool is_line_collection_item(
            const Line1D& line, const LineCollection1D& collection ) const;

        /*!
         * Return the bounding box of the meshes of all the components, active
         * or not, in their native (1D) coordinates
         * @exception OpenGeodeException if the model has no vertex (data error)
         */
        [[nodiscard]] BoundingBox1D bounding_box() const;

        [[nodiscard]] BoundingBox1D active_components_bounding_box() const;

        [[nodiscard]] static std::string_view native_extension_static()
        {
            static const auto extension = "og_wire";
            return extension;
        }

        /*!
         * Return the extension of the native file format of the class
         */
        [[nodiscard]] std::string_view native_extension() const
        {
            return native_extension_static();
        }
    };
} // namespace geode
