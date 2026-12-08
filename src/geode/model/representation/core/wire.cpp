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

#include <geode/model/representation/core/wire.hpp>

#include <geode/basic/detail/count_range_elements.hpp>

#include <geode/geometry/bounding_box.hpp>

#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/point_set.hpp>

#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/corner_collection.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/line_collection.hpp>
#include <geode/model/mixin/core/model_boundary.hpp>
#include <geode/model/representation/builder/wire_builder.hpp>
#include <geode/model/representation/core/detail/clone.hpp>
#include <geode/model/representation/core/detail/model_component.hpp>
#include <geode/model/representation/core/internal/helpers.hpp>

namespace geode
{
    Wire::BoundaryCornerRange Wire::boundaries( const Line1D& line ) const
    {
        return { *this, line };
    }

    Wire::BoundaryCornerRange::BoundaryCornerRange(
        const Wire& wire, const Line1D& line )
        : Relationships::BoundaryRangeIterator( wire, line.id() ), wire_( wire )
    {
    }

    Wire::BoundaryCornerRange::BoundaryCornerRange(
        const BoundaryCornerRange& range )
        : Relationships::BoundaryRangeIterator{ range }, wire_( range.wire_ )
    {
    }

    Wire::BoundaryCornerRange::~BoundaryCornerRange() = default;

    auto Wire::BoundaryCornerRange::begin() const -> const BoundaryCornerRange&
    {
        return *this;
    }

    auto Wire::BoundaryCornerRange::end() const -> const BoundaryCornerRange&
    {
        return *this;
    }

    const Corner1D& Wire::BoundaryCornerRange::operator*() const
    {
        return wire_.corner(
            Relationships::BoundaryRangeIterator::operator*().id );
    }

    Wire::IncidentLineRange Wire::incidences( const Corner1D& corner ) const
    {
        return { *this, corner };
    }

    Wire::IncidentLineRange::IncidentLineRange(
        const Wire& wire, const Corner1D& corner )
        : Relationships::IncidenceRangeIterator( wire, corner.id() ),
          wire_( wire )
    {
    }

    Wire::IncidentLineRange::IncidentLineRange( const IncidentLineRange& range )
        : Relationships::IncidenceRangeIterator{ range }, wire_( range.wire_ )
    {
    }

    Wire::IncidentLineRange::~IncidentLineRange() = default;

    auto Wire::IncidentLineRange::begin() const -> const IncidentLineRange&
    {
        return *this;
    }

    auto Wire::IncidentLineRange::end() const -> const IncidentLineRange&
    {
        return *this;
    }

    const Line1D& Wire::IncidentLineRange::operator*() const
    {
        return wire_.line(
            Relationships::IncidenceRangeIterator::operator*().id );
    }

    Wire::InternalCornerRange Wire::internal_corners( const Line1D& line ) const
    {
        return { *this, line };
    }

    Wire::InternalCornerRange::InternalCornerRange(
        const Wire& wire, const Line1D& line )
        : Relationships::InternalRangeIterator( wire, line.id() ), wire_( wire )
    {
        internal::next_filtered_internal_iterator< Corner1D >( *this );
    }

    Wire::InternalCornerRange::InternalCornerRange(
        const InternalCornerRange& range )
        : Relationships::InternalRangeIterator{ range }, wire_( range.wire_ )
    {
    }

    Wire::InternalCornerRange::~InternalCornerRange() = default;

    auto Wire::InternalCornerRange::begin() const -> const InternalCornerRange&
    {
        return *this;
    }

    auto Wire::InternalCornerRange::end() const -> const InternalCornerRange&
    {
        return *this;
    }

    void Wire::InternalCornerRange::operator++()
    {
        Relationships::InternalRangeIterator::operator++();
        internal::next_filtered_internal_iterator< Corner1D >( *this );
    }

    const Corner1D& Wire::InternalCornerRange::operator*() const
    {
        return wire_.corner(
            Relationships::InternalRangeIterator::operator*().id );
    }

    Wire::EmbeddingLineRange Wire::embedding_lines(
        const Corner1D& corner ) const
    {
        return { *this, corner };
    }

    Wire::EmbeddingLineRange::EmbeddingLineRange(
        const Wire& wire, const Corner1D& corner )
        : Relationships::EmbeddingRangeIterator( wire, corner.id() ),
          wire_( wire )
    {
        internal::next_filtered_embedding_iterator< Line1D >( *this );
    }

    Wire::EmbeddingLineRange::EmbeddingLineRange(
        const EmbeddingLineRange& range )
        : Relationships::EmbeddingRangeIterator{ range }, wire_( range.wire_ )
    {
    }

    Wire::EmbeddingLineRange::~EmbeddingLineRange() = default;

    auto Wire::EmbeddingLineRange::begin() const -> const EmbeddingLineRange&
    {
        return *this;
    }

    auto Wire::EmbeddingLineRange::end() const -> const EmbeddingLineRange&
    {
        return *this;
    }

    void Wire::EmbeddingLineRange::operator++()
    {
        Relationships::EmbeddingRangeIterator::operator++();
        internal::next_filtered_embedding_iterator< Line1D >( *this );
    }

    const Line1D& Wire::EmbeddingLineRange::operator*() const
    {
        return wire_.line(
            Relationships::EmbeddingRangeIterator::operator*().id );
    }

    Wire::ItemCornerRange::ItemCornerRange(
        const Wire& wire, const ModelBoundary1D& boundary )
        : Relationships::ItemRangeIterator( wire, boundary.id() ), wire_( wire )
    {
    }

    Wire::ItemCornerRange::ItemCornerRange(
        const Wire& wire, const CornerCollection1D& collection )
        : Relationships::ItemRangeIterator( wire, collection.id() ),
          wire_( wire )
    {
    }

    Wire::ItemCornerRange::ItemCornerRange( const ItemCornerRange& range )
        : Relationships::ItemRangeIterator{ range }, wire_( range.wire_ )
    {
    }

    Wire::ItemCornerRange::~ItemCornerRange() = default;

    auto Wire::ItemCornerRange::begin() const -> const ItemCornerRange&
    {
        return *this;
    }

    auto Wire::ItemCornerRange::end() const -> const ItemCornerRange&
    {
        return *this;
    }

    const Corner1D& Wire::ItemCornerRange::operator*() const
    {
        return wire_.corner( Relationships::ItemRangeIterator::operator*().id );
    }

    Wire::ItemLineRange::ItemLineRange(
        const Wire& wire, const LineCollection1D& collection )
        : Relationships::ItemRangeIterator( wire, collection.id() ),
          wire_( wire )
    {
    }

    Wire::ItemLineRange::ItemLineRange( const ItemLineRange& range )
        : Relationships::ItemRangeIterator{ range }, wire_( range.wire_ )
    {
    }

    Wire::ItemLineRange::~ItemLineRange() = default;

    auto Wire::ItemLineRange::begin() const -> const ItemLineRange&
    {
        return *this;
    }

    auto Wire::ItemLineRange::end() const -> const ItemLineRange&
    {
        return *this;
    }

    const Line1D& Wire::ItemLineRange::operator*() const
    {
        return wire_.line( Relationships::ItemRangeIterator::operator*().id );
    }

    Wire::Wire() = default;

    Wire::Wire( BITSERY bitsery ) : Topology{ bitsery } {}

    Wire::Wire( Wire&& wire ) noexcept
        : Topology{ std::move( wire ) },
          Corners1D{ std::move( wire ) },
          Lines1D{ std::move( wire ) },
          ModelBoundaries1D{ std::move( wire ) },
          CornerCollections1D{ std::move( wire ) },
          LineCollections1D{ std::move( wire ) },
          Identifier{ std::move( wire ) }
    {
    }

    Wire& Wire::operator=( Wire&& wire )
    {
        Topology::operator=( std::move( wire ) );
        Corners1D::operator=( std::move( wire ) );
        Lines1D::operator=( std::move( wire ) );
        ModelBoundaries1D::operator=( std::move( wire ) );
        CornerCollections1D::operator=( std::move( wire ) );
        LineCollections1D::operator=( std::move( wire ) );
        Identifier::operator=( std::move( wire ) );
        return *this;
    }

    Wire::~Wire() = default;

    Wire Wire::clone() const
    {
        Wire model_clone;
        WireBuilder clone_builder{ model_clone };
        clone_builder.copy_identifier( *this );
        auto mappings = detail::wire_clone_mapping( *this );
        clone_builder.copy_components( mappings, *this );
        clone_builder.copy_relationships( mappings, *this );
        clone_builder.copy_component_geometry( mappings, *this );
        return model_clone;
    }

    const Component1D& Wire::component( const uuid& id ) const
    {
        return detail::model_component( *this, id );
    }

    Wire::ItemCornerRange Wire::model_boundary_items(
        const ModelBoundary1D& boundary ) const
    {
        return { *this, boundary };
    }

    Wire::ItemCornerRange Wire::corner_collection_items(
        const CornerCollection1D& collection ) const
    {
        return { *this, collection };
    }

    Wire::ItemLineRange Wire::line_collection_items(
        const LineCollection1D& collection ) const
    {
        return { *this, collection };
    }

    index_t Wire::nb_internal_corners( const Line1D& line ) const
    {
        return detail::count_range_elements( internal_corners( line ) );
    }

    index_t Wire::nb_embedding_lines( const Corner1D& corner ) const
    {
        return detail::count_range_elements( embedding_lines( corner ) );
    }

    bool Wire::is_boundary( const Corner1D& corner, const Line1D& line ) const
    {
        return Relationships::is_boundary( corner.id(), line.id() );
    }

    bool Wire::is_internal( const Corner1D& corner, const Line1D& line ) const
    {
        return Relationships::is_internal( corner.id(), line.id() );
    }

    bool Wire::is_model_boundary_item(
        const Corner1D& corner, const ModelBoundary1D& boundary ) const
    {
        return Relationships::is_item( corner.id(), boundary.id() );
    }

    bool Wire::is_corner_collection_item(
        const Corner1D& corner, const CornerCollection1D& collection ) const
    {
        return Relationships::is_item( corner.id(), collection.id() );
    }

    bool Wire::is_line_collection_item(
        const Line1D& line, const LineCollection1D& collection ) const
    {
        return Relationships::is_item( line.id(), collection.id() );
    }

    BoundingBox1D Wire::bounding_box() const
    {
        BoundingBox1D bbox;
        bool bbox_computed{ false };
        if( const auto box = internal::meshes_bounding_box< 1 >( lines() ) )
        {
            bbox.add_box( box.value() );
            bbox_computed = true;
        }
        if( const auto box = internal::meshes_bounding_box< 1 >( corners() ) )
        {
            bbox.add_box( box.value() );
            bbox_computed = true;
        }
        OpenGeodeModelException::check_exception( bbox_computed, nullptr,
            OpenGeodeException::TYPE::data,
            "[Wire::bounding_box] Cannot return the "
            "bounding_box of an empty Wire." );
        return bbox;
    }

    BoundingBox1D Wire::active_components_bounding_box() const
    {
        BoundingBox1D bbox;
        if( const auto box =
                internal::meshes_bounding_box< 1 >( active_lines() ) )
        {
            bbox.add_box( box.value() );
        }
        if( const auto box =
                internal::meshes_bounding_box< 1 >( active_corners() ) )
        {
            bbox.add_box( box.value() );
        }
        OpenGeodeModelException::check_exception( bbox.min() <= bbox.max(),
            nullptr, OpenGeodeException::TYPE::data,
            "[Wire::active_components_bounding_box] Cannot return the "
            "bounding_box of a full inactive Wire." );
        return bbox;
    }
} // namespace geode
