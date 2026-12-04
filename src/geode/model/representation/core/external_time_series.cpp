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

#include <geode/model/representation/core/external_time_series.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <vector>

#include <absl/algorithm/container.h>
#include <absl/strings/str_cat.h>

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/mapping.hpp>
#include <geode/basic/pimpl_impl.hpp>
#include <geode/basic/range.hpp>

#include <geode/geometry/bounding_box.hpp>
#include <geode/geometry/distance.hpp>
#include <geode/geometry/nn_search.hpp>
#include <geode/geometry/point.hpp>

#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/core/solid_mesh.hpp>

#include <geode/model/mixin/core/block.hpp>
#include <geode/model/mixin/core/vertex_identifier.hpp>
#include <geode/model/representation/core/brep.hpp>

namespace
{
    // One index per element of each Block, Blocks in model.blocks() order
    using BlocksIndices = std::vector< std::vector< geode::index_t > >;

    struct BlockPolyhedron
    {
        geode::index_t block;
        geode::index_t polyhedron;
    };

    void delete_replaced_steps( const geode::AttributeManager& from,
        geode::AttributeManager& target,
        std::string_view name )
    {
        for( const auto& step : from.time_steps( name ) )
        {
            const auto attribute =
                from.find_generic_attribute( step.attribute_id );
            if( !attribute->properties().transferable )
            {
                continue;
            }
            for( const auto& existing_step : target.time_steps( name ) )
            {
                if( existing_step.time == step.time )
                {
                    target.delete_attribute( existing_step.attribute_id );
                }
            }
        }
    }

    void delete_replaced_steps(
        const geode::AttributeManager& from, geode::AttributeManager& target )
    {
        for( const auto& name : from.time_series_names() )
        {
            delete_replaced_steps( from, target, name );
        }
    }

    // Largest rounding of a coordinate stored in single precision, as
    // simulators often do: half the gap between consecutive floats around
    // the coordinate, magnitudes below 1 being rounded as 1
    double single_precision_rounding( double coordinate )
    {
        const auto magnitude =
            static_cast< float >( std::max( std::fabs( coordinate ), 1. ) );
        const auto next = std::nextafter(
            magnitude, std::numeric_limits< float >::infinity() );
        return ( static_cast< double >( next ) - magnitude ) / 2;
    }

    // Points may be rounded to single precision: the tolerance bounds this
    // rounding over the point set. Points computed in double precision from
    // rounded coordinates (e.g. barycenters of rounded vertices) are within
    // the same bound, GLOBAL_EPSILON is added for the double precision
    // computations. Points rounded twice (e.g. barycenters of rounded
    // vertices written in single precision) are not covered: a wider
    // tolerance would reject meshes whose elements are closer than one
    // float gap.
    double matching_tolerance( const geode::PointSet3D& point_set )
    {
        const auto box = point_set.bounding_box();
        double squared_rounding{ 0 };
        for( const auto axis : geode::LRange{ 3 } )
        {
            const auto largest_coordinate =
                std::max( std::fabs( box.min().value( axis ) ),
                    std::fabs( box.max().value( axis ) ) );
            const auto rounding =
                single_precision_rounding( largest_coordinate );
            squared_rounding += rounding * rounding;
        }
        return std::sqrt( squared_rounding ) + geode::GLOBAL_EPSILON;
    }

    // Point sets without transferable attribute have nothing to apply
    bool has_transferable_attribute( const geode::PointSet3D& point_set )
    {
        const auto& manager = point_set.vertex_attribute_manager();
        return absl::c_any_of(
            manager.attribute_ids(), [&manager]( const geode::uuid& id ) {
                return manager.find_generic_attribute( id )
                    ->properties()
                    .transferable;
            } );
    }

    // Each point is matched with the closest element. Matching is rejected
    // when a point is within the tolerance of several elements. Several
    // points matched with the same element (e.g. a vertex written with
    // slightly different coordinates by several datasets) are accepted with
    // a warning: the closest one is kept, the first one on a tie.
    void match_closest_points( const geode::PointSet3D& point_set,
        std::string_view point_set_name,
        const geode::NNSearch3D& search,
        std::vector< geode::index_t >& matches )
    {
        const auto tolerance = matching_tolerance( point_set );
        std::vector< double > distances( matches.size() );
        std::vector< bool > shared( matches.size(), false );
        geode::index_t nb_shared{ 0 };
        for( const auto vertex : geode::Range{ point_set.nb_vertices() } )
        {
            const auto& point = point_set.point( vertex );
            const auto closest = search.neighbors( point, 2 );
            const auto element = closest.front();
            const auto distance =
                geode::point_point_distance( point, search.point( element ) );
            geode::OpenGeodeModelException::check_exception(
                distance <= tolerance, nullptr,
                geode::OpenGeodeException::TYPE::data,
                "[ExternalTimeSeries::apply_to] Point ", vertex, " of the ",
                point_set_name, " [", point.string(), "] is at distance ",
                distance,
                " from the closest Block element, more than the tolerance ",
                tolerance );
            geode::OpenGeodeModelException::check_exception(
                closest.size() < 2
                    || geode::point_point_distance(
                           point, search.point( closest[1] ) )
                           > tolerance,
                nullptr, geode::OpenGeodeException::TYPE::data,
                "[ExternalTimeSeries::apply_to] Point ", vertex, " of the ",
                point_set_name, " [", point.string(),
                "] is within the tolerance ", tolerance,
                " of several Block elements" );
            if( matches[element] == geode::NO_ID )
            {
                matches[element] = vertex;
                distances[element] = distance;
                continue;
            }
            if( !shared[element] )
            {
                shared[element] = true;
                nb_shared++;
            }
            if( distance < distances[element] )
            {
                matches[element] = vertex;
                distances[element] = distance;
            }
        }
        if( nb_shared > 0 )
        {
            geode::Logger::error( "[ExternalTimeSeries::apply_to] ", nb_shared,
                " Block elements are matched with several points "
                "of the ",
                point_set_name, ": the closest point is kept" );
        }
    }

    // Returns the point matched with each element, NO_ID if none
    std::vector< geode::index_t > match_points(
        const geode::PointSet3D& point_set,
        std::string_view point_set_name,
        std::string_view element_name,
        std::vector< geode::Point3D > element_points )
    {
        std::vector< geode::index_t > matches(
            element_points.size(), geode::NO_ID );
        if( element_points.empty() )
        {
            geode::OpenGeodeModelException::check_exception(
                point_set.nb_vertices() == 0, nullptr,
                geode::OpenGeodeException::TYPE::data,
                "[ExternalTimeSeries::apply_to] No ", element_name,
                " to match the ", point_set_name, " with" );
            return matches;
        }
        const geode::NNSearch3D search{ std::move( element_points ) };
        if( point_set.nb_vertices() != 0 )
        {
            match_closest_points( point_set, point_set_name, search, matches );
        }
        return matches;
    }

    // Point matched with each element of each Block (NO_ID if none) and
    // whether each Block is represented in the point set
    struct BlocksMatches
    {
        BlocksIndices matches;
        std::vector< bool > represented;
    };

    // Names used by the error messages
    struct MatchNames
    {
        std::string_view point_set;
        std::string_view element;
    };

    // Required elements of a Block matched with no point
    template < typename IsRequired >
    std::vector< geode::index_t > unmatched_elements(
        absl::Span< const geode::index_t > block_matches,
        const IsRequired& is_required )
    {
        std::vector< geode::index_t > unmatched;
        for( const auto element : geode::Indices{ block_matches } )
        {
            if( block_matches[element] == geode::NO_ID
                && is_required( element ) )
            {
                unmatched.push_back( element );
            }
        }
        return unmatched;
    }

    // A simulation may cover only some Blocks (e.g. some GEOS regions). A
    // Block represented in the point set must have all its elements matched
    // (the mapping between its elements and their points is then
    // bijective). The matches of the other Blocks are removed: they are
    // left untouched.
    template < typename IsRequired >
    void check_represented_blocks( const geode::BRep& model,
        const MatchNames& names,
        const IsRequired& is_required,
        BlocksMatches& blocks_matches )
    {
        geode::index_t nb_unmatched{ 0 };
        std::string first_unmatched;
        geode::index_t block_index{ 0 };
        for( const auto& block : model.blocks() )
        {
            auto& block_matches = blocks_matches.matches[block_index];
            if( !blocks_matches.represented[block_index] )
            {
                absl::c_fill( block_matches, geode::NO_ID );
                block_index++;
                continue;
            }
            const auto unmatched = unmatched_elements( block_matches,
                [&is_required, block_index]( geode::index_t element ) {
                    return is_required( block_index, element );
                } );
            if( nb_unmatched == 0 && !unmatched.empty() )
            {
                first_unmatched = absl::StrCat( unmatched.front(), " of Block ",
                    block.name().value_or( "" ), " (", block.id().string(),
                    ")" );
            }
            nb_unmatched += static_cast< geode::index_t >( unmatched.size() );
            block_index++;
        }
        geode::OpenGeodeModelException::check_exception( nb_unmatched == 0,
            nullptr, geode::OpenGeodeException::TYPE::data,
            "[ExternalTimeSeries::apply_to] ", nb_unmatched,
            " elements of the Blocks represented in the ", names.point_set,
            " are matched with no point (e.g. ", names.element, " ",
            first_unmatched, ")" );
    }

    bool belongs_to_block_only( const geode::BRep& model,
        geode::index_t unique_vertex,
        const geode::uuid& block_id )
    {
        return absl::c_all_of( model.component_mesh_vertices( unique_vertex ),
            [&block_id]( const geode::ComponentMeshVertex& vertex ) {
                return vertex.component_id.type
                           != geode::Block3D::component_type_static()
                       || vertex.component_id.id == block_id;
            } );
    }

    // One of the matched vertices belongs to no other Block
    bool is_represented_by_vertices( const geode::BRep& model,
        const geode::uuid& block_id,
        absl::Span< const geode::index_t > unique_vertices,
        absl::Span< const geode::index_t > block_matches )
    {
        for( const auto vertex : geode::Indices{ block_matches } )
        {
            if( block_matches[vertex] != geode::NO_ID
                && belongs_to_block_only(
                    model, unique_vertices[vertex], block_id ) )
            {
                return true;
            }
        }
        return false;
    }

    // Unique vertex of each Block vertex, NO_ID if none
    BlocksIndices block_unique_vertices( const geode::BRep& model )
    {
        BlocksIndices unique_vertices;
        unique_vertices.reserve( model.nb_blocks() );
        for( const auto& block : model.blocks() )
        {
            const auto& mesh = block.mesh();
            auto& block_vertices =
                unique_vertices.emplace_back( mesh.nb_vertices() );
            for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
            {
                block_vertices[vertex] =
                    model.unique_vertex( { block.component_id(), vertex } );
            }
        }
        return unique_vertices;
    }

    // Point matched with each model unique vertex, NO_ID if none
    std::vector< geode::index_t > match_unique_vertices(
        const geode::BRep& model,
        const BlocksIndices& block_unique_vertices,
        const geode::PointSet3D& unique_vertices )
    {
        std::vector< geode::Point3D > points;
        std::vector< geode::index_t > model_unique_vertices;
        std::vector< bool > visited( model.nb_unique_vertices(), false );
        geode::index_t block_index{ 0 };
        for( const auto& block : model.blocks() )
        {
            const auto& mesh = block.mesh();
            const auto& block_vertices = block_unique_vertices[block_index++];
            for( const auto vertex : geode::Indices{ block_vertices } )
            {
                const auto unique_vertex = block_vertices[vertex];
                if( unique_vertex == geode::NO_ID || visited[unique_vertex] )
                {
                    continue;
                }
                visited[unique_vertex] = true;
                points.push_back( mesh.point( vertex ) );
                model_unique_vertices.push_back( unique_vertex );
            }
        }
        const auto point_matches = match_points( unique_vertices,
            "unique vertices", "model unique vertices", std::move( points ) );
        std::vector< geode::index_t > matches(
            model.nb_unique_vertices(), geode::NO_ID );
        for( const auto index : geode::Indices{ model_unique_vertices } )
        {
            matches[model_unique_vertices[index]] = point_matches[index];
        }
        return matches;
    }

    // Matching is done on the model unique vertices so that the colocated
    // vertices of several Blocks get the same values. A Block is represented
    // in the unique vertices when one of its matched vertices belongs to no
    // other Block: the vertices shared with a simulated Block do not
    // represent the Blocks around it.
    // Returns the point matched with each Block vertex, NO_ID if none.
    BlocksIndices match_block_vertices(
        const geode::BRep& model, const geode::PointSet3D& unique_vertices )
    {
        const auto block_vertices = block_unique_vertices( model );
        const auto unique_matches =
            match_unique_vertices( model, block_vertices, unique_vertices );
        BlocksMatches blocks_matches;
        blocks_matches.matches.reserve( model.nb_blocks() );
        blocks_matches.represented.reserve( model.nb_blocks() );
        geode::index_t block_index{ 0 };
        for( const auto& block : model.blocks() )
        {
            const auto& vertices = block_vertices[block_index++];
            auto& block_matches = blocks_matches.matches.emplace_back(
                vertices.size(), geode::NO_ID );
            for( const auto vertex : geode::Indices{ vertices } )
            {
                if( vertices[vertex] != geode::NO_ID )
                {
                    block_matches[vertex] = unique_matches[vertices[vertex]];
                }
            }
            blocks_matches.represented.push_back( is_represented_by_vertices(
                model, block.id(), vertices, block_matches ) );
        }
        check_represented_blocks(
            model, { "unique vertices", "vertex" },
            [&block_vertices]( geode::index_t block, geode::index_t vertex ) {
                return block_vertices[block][vertex] != geode::NO_ID;
            },
            blocks_matches );
        return std::move( blocks_matches.matches );
    }

    // A Block is represented in the cell barycenters when one of its
    // polyhedra is matched.
    // Returns the point matched with each Block polyhedron, NO_ID if none
    BlocksIndices match_block_polyhedra(
        const geode::BRep& model, const geode::PointSet3D& cell_barycenters )
    {
        BlocksMatches blocks_matches;
        auto& matches = blocks_matches.matches;
        matches.reserve( model.nb_blocks() );
        std::vector< geode::Point3D > barycenters;
        std::vector< BlockPolyhedron > polyhedra;
        for( const auto& block : model.blocks() )
        {
            const auto& mesh = block.mesh();
            const auto block_index =
                static_cast< geode::index_t >( matches.size() );
            matches.emplace_back( mesh.nb_polyhedra(), geode::NO_ID );
            for( const auto polyhedron : geode::Range{ mesh.nb_polyhedra() } )
            {
                barycenters.push_back(
                    mesh.polyhedron_barycenter( polyhedron ) );
                polyhedra.push_back( { block_index, polyhedron } );
            }
        }
        const auto point_matches = match_points( cell_barycenters,
            "cell barycenters", "Block polyhedra", std::move( barycenters ) );
        for( const auto index : geode::Indices{ polyhedra } )
        {
            const auto& block_polyhedron = polyhedra[index];
            matches[block_polyhedron.block][block_polyhedron.polyhedron] =
                point_matches[index];
        }
        blocks_matches.represented.reserve( model.nb_blocks() );
        for( const auto& block_matches : matches )
        {
            blocks_matches.represented.push_back(
                absl::c_any_of( block_matches, []( geode::index_t point ) {
                    return point != geode::NO_ID;
                } ) );
        }
        check_represented_blocks(
            model, { "cell barycenters", "polyhedron" },
            []( geode::index_t /*block*/, geode::index_t /*polyhedron*/ ) {
                return true;
            },
            blocks_matches );
        return std::move( matches );
    }

    // Element filled by each point, std::nullopt if a point fills several
    // elements
    std::optional< std::vector< geode::index_t > > point_to_element(
        geode::index_t nb_points, absl::Span< const geode::index_t > matches )
    {
        std::vector< geode::index_t > point2element( nb_points, geode::NO_ID );
        for( const auto element : geode::Indices{ matches } )
        {
            const auto point = matches[element];
            if( point == geode::NO_ID )
            {
                continue;
            }
            if( point2element[point] != geode::NO_ID )
            {
                return std::nullopt;
            }
            point2element[point] = element;
        }
        return point2element;
    }

    // A point fills several elements of a Block only when its unique vertex
    // has several vertices in the Block mesh (e.g. mesh cut along an
    // internal Surface): a GenericMapping is then needed
    geode::GenericMapping< geode::index_t > point_to_elements(
        absl::Span< const geode::index_t > matches )
    {
        geode::GenericMapping< geode::index_t > point2elements;
        for( const auto element : geode::Indices{ matches } )
        {
            if( matches[element] != geode::NO_ID )
            {
                point2elements.map( matches[element], element );
            }
        }
        return point2elements;
    }

    // Importing with a point2element array iterates over all the points: it
    // is only worth it when the Block is matched with most of them, the
    // GenericMapping only stores the matched ones
    void apply_matches( const geode::AttributeManager& from,
        absl::Span< const geode::index_t > matches,
        geode::AttributeManager& target )
    {
        const auto nb_matched = static_cast< geode::index_t >(
            absl::c_count_if( matches, []( geode::index_t point ) {
                return point != geode::NO_ID;
            } ) );
        if( nb_matched == 0 )
        {
            return;
        }
        delete_replaced_steps( from, target );
        if( 2 * nb_matched >= from.nb_elements() )
        {
            if( const auto point2element =
                    point_to_element( from.nb_elements(), matches ) )
            {
                target.import( from, point2element.value() );
                return;
            }
        }
        target.import( from, point_to_elements( matches ) );
    }
} // namespace

namespace geode
{
    class ExternalTimeSeries::Impl
    {
        friend class bitsery::Access;

    public:
        Impl()
            : unique_vertices_{ PointSet3D::create() },
              cell_barycenters_{ PointSet3D::create() }
        {
        }

        void set_unique_vertices( std::unique_ptr< PointSet3D > vertices )
        {
            check_point_set( vertices.get(), "unique vertices" );
            unique_vertices_ = std::move( vertices );
        }

        void set_cell_barycenters( std::unique_ptr< PointSet3D > barycenters )
        {
            check_point_set( barycenters.get(), "cell barycenters" );
            cell_barycenters_ = std::move( barycenters );
        }

        // Both point sets are matched before writing any value: a rejected
        // matching leaves the model unchanged
        void apply_to( const BRep& model ) const
        {
            std::optional< BlocksIndices > vertex_matches;
            if( has_transferable_attribute( *unique_vertices_ ) )
            {
                vertex_matches =
                    match_block_vertices( model, *unique_vertices_ );
            }
            std::optional< BlocksIndices > polyhedron_matches;
            if( has_transferable_attribute( *cell_barycenters_ ) )
            {
                polyhedron_matches =
                    match_block_polyhedra( model, *cell_barycenters_ );
            }
            index_t block_index{ 0 };
            for( const auto& block : model.blocks() )
            {
                const auto& mesh = block.mesh();
                if( vertex_matches )
                {
                    apply_matches( unique_vertices_->vertex_attribute_manager(),
                        vertex_matches.value()[block_index],
                        mesh.vertex_attribute_manager() );
                }
                if( polyhedron_matches )
                {
                    apply_matches(
                        cell_barycenters_->vertex_attribute_manager(),
                        polyhedron_matches.value()[block_index],
                        mesh.polyhedron_attribute_manager() );
                }
                block_index++;
            }
        }

    private:
        template < typename Archive >
        void serialize( Archive& archive )
        {
            archive.ext(
                *this, Growable< Archive, Impl >{
                           { []( Archive& local_archive, Impl& impl ) {
                               local_archive.ext( impl.unique_vertices_,
                                   bitsery::ext::StdSmartPtr{} );
                               local_archive.ext( impl.cell_barycenters_,
                                   bitsery::ext::StdSmartPtr{} );
                           } } } );
        }

        static void check_point_set(
            const PointSet3D* point_set, std::string_view name )
        {
            OpenGeodeModelException::check_exception( point_set != nullptr,
                nullptr, OpenGeodeException::TYPE::data,
                "[ExternalTimeSeries] Null ", name, " point set" );
        }

    private:
        std::unique_ptr< PointSet3D > unique_vertices_;
        std::unique_ptr< PointSet3D > cell_barycenters_;
    };

    ExternalTimeSeries::ExternalTimeSeries() = default;

    ExternalTimeSeries::ExternalTimeSeries(
        ExternalTimeSeries&& ) noexcept = default;

    ExternalTimeSeries& ExternalTimeSeries::operator=(
        ExternalTimeSeries&& ) noexcept = default;

    ExternalTimeSeries::~ExternalTimeSeries() = default;

    void ExternalTimeSeries::set_unique_vertices(
        std::unique_ptr< PointSet3D > vertices )
    {
        impl_->set_unique_vertices( std::move( vertices ) );
    }

    void ExternalTimeSeries::set_cell_barycenters(
        std::unique_ptr< PointSet3D > barycenters )
    {
        impl_->set_cell_barycenters( std::move( barycenters ) );
    }

    void ExternalTimeSeries::apply_to( BRep& model ) const
    {
        impl_->apply_to( model );
    }

    template < typename Archive >
    void ExternalTimeSeries::serialize( Archive& archive )
    {
        archive.ext( *this, Growable< Archive, ExternalTimeSeries >{
                                { []( Archive& local_archive,
                                      ExternalTimeSeries& time_series ) {
                                    local_archive.object( time_series.impl_ );
                                } } } );
    }

    SERIALIZE_BITSERY_ARCHIVE( opengeode_model_api, ExternalTimeSeries );
} // namespace geode
