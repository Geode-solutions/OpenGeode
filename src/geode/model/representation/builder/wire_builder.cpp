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

#include <geode/model/representation/builder/wire_builder.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/mesh_id.hpp>
#include <geode/mesh/core/point_set.hpp>

#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/corner_collection.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/line_collection.hpp>
#include <geode/model/mixin/core/model_boundary.hpp>
#include <geode/model/representation/builder/detail/copy.hpp>
#include <geode/model/representation/builder/detail/register.hpp>
#include <geode/model/representation/core/wire.hpp>

namespace geode
{
    WireBuilder::WireBuilder( Wire& wire )
        : TopologyBuilder( wire ),
          CornersBuilder1D( wire ),
          LinesBuilder1D( wire ),
          ModelBoundariesBuilder1D( wire ),
          CornerCollectionsBuilder1D( wire ),
          LineCollectionsBuilder1D( wire ),
          IdentifierBuilder( wire ),
          wire_( wire )
    {
    }

    ModelCopyMapping WireBuilder::copy( const Wire& wire )
    {
        auto nb_components =
            wire_.nb_corners() + wire_.nb_lines() + wire_.nb_model_boundaries()
            + wire_.nb_corner_collections() + wire_.nb_line_collections()
            + wire_.nb_unique_vertices() + wire_.nb_components_with_relations();
        OpenGeodeModelException::check_exception( nb_components == 0, nullptr,
            OpenGeodeException::TYPE::data,
            "[WireBuilder::copy] Wire should be empty before copy. To add "
            "Wire components in a Wire which is not empty, use "
            "ModelConcatener." );
        if( const auto name = wire.name() )
        {
            set_name( name.value() );
        }
        auto mapping = copy_components( wire );
        copy_relationships( mapping, wire );
        copy_component_geometry( mapping, wire );
        return mapping;
    }

    ModelCopyMapping WireBuilder::copy_components( const Wire& wire )
    {
        ModelCopyMapping mappings;
        copy_components( mappings, wire );
        return mappings;
    }

    void WireBuilder::copy_components(
        ModelCopyMapping& mapping, const Wire& wire )
    {
        detail::copy_corner_components(
            wire, wire_, *this, mapping[Corner1D::component_type_static()] );
        detail::copy_line_components(
            wire, wire_, *this, mapping[Line1D::component_type_static()] );
        detail::copy_model_boundary_components( wire, wire_, *this,
            mapping[ModelBoundary1D::component_type_static()] );
        detail::copy_corner_collection_components( wire, wire_, *this,
            mapping[CornerCollection1D::component_type_static()] );
        detail::copy_line_collection_components( wire, wire_, *this,
            mapping[LineCollection1D::component_type_static()] );
    }

    void WireBuilder::copy_component_geometry(
        const ModelCopyMapping& mappings, const Wire& wire )
    {
        detail::copy_corner_geometry( wire, wire_, *this,
            mappings.at( Corner1D::component_type_static() ) );
        detail::copy_line_geometry( wire, wire_, *this,
            mappings.at( Line1D::component_type_static() ) );
        const auto first_new_unique_vertex_id =
            create_unique_vertices( wire.nb_unique_vertices() );
        detail::copy_vertex_identifier_components(
            wire, *this, first_new_unique_vertex_id, mappings );
    }

    const uuid& WireBuilder::add_corner()
    {
        const auto& id = create_corner();
        detail::add_mesh_component( *this, wire_.corner( id ) );
        return id;
    }

    const uuid& WireBuilder::add_corner( const MeshImpl& impl )
    {
        const auto& id = create_corner( impl );
        detail::add_mesh_component( *this, wire_.corner( id ) );
        return id;
    }

    const uuid& WireBuilder::add_line()
    {
        const auto& id = create_line();
        detail::add_mesh_component( *this, wire_.line( id ) );
        return id;
    }

    const uuid& WireBuilder::add_line( const MeshImpl& impl )
    {
        const auto& id = create_line( impl );
        detail::add_mesh_component( *this, wire_.line( id ) );
        return id;
    }

    const uuid& WireBuilder::add_model_boundary()
    {
        const auto& id = create_model_boundary();
        detail::add_collection_component( *this, wire_.model_boundary( id ) );
        return id;
    }

    const uuid& WireBuilder::add_corner_collection()
    {
        const auto& id = create_corner_collection();
        detail::add_collection_component(
            *this, wire_.corner_collection( id ) );
        return id;
    }

    const uuid& WireBuilder::add_line_collection()
    {
        const auto& id = create_line_collection();
        detail::add_collection_component( *this, wire_.line_collection( id ) );
        return id;
    }

    void WireBuilder::add_corner( const uuid& corner_id )
    {
        create_corner( corner_id );
        detail::add_mesh_component( *this, wire_.corner( corner_id ) );
    }

    void WireBuilder::add_corner( const uuid& corner_id, const MeshImpl& impl )
    {
        create_corner( corner_id, impl );
        detail::add_mesh_component( *this, wire_.corner( corner_id ) );
    }

    void WireBuilder::add_line( const uuid& line_id )
    {
        create_line( line_id );
        detail::add_mesh_component( *this, wire_.line( line_id ) );
    }

    void WireBuilder::add_line( const uuid& line_id, const MeshImpl& impl )
    {
        create_line( line_id, impl );
        detail::add_mesh_component( *this, wire_.line( line_id ) );
    }

    void WireBuilder::add_model_boundary( const uuid& model_boundary_id )
    {
        create_model_boundary( model_boundary_id );
        detail::add_collection_component(
            *this, wire_.model_boundary( model_boundary_id ) );
    }

    void WireBuilder::add_corner_collection( const uuid& corner_collection_id )
    {
        create_corner_collection( corner_collection_id );
        detail::add_collection_component(
            *this, wire_.corner_collection( corner_collection_id ) );
    }

    void WireBuilder::add_line_collection( const uuid& line_collection_id )
    {
        create_line_collection( line_collection_id );
        detail::add_collection_component(
            *this, wire_.line_collection( line_collection_id ) );
    }

    void WireBuilder::update_corner_mesh(
        const Corner1D& corner, std::unique_ptr< PointSet1D > mesh )
    {
        unregister_mesh_component( corner );
        set_corner_mesh( corner.id(), std::move( mesh ) );
        register_mesh_component( corner );
    }

    void WireBuilder::update_line_mesh(
        const Line1D& line, std::unique_ptr< EdgedCurve1D > mesh )
    {
        unregister_mesh_component( line );
        set_line_mesh( line.id(), std::move( mesh ) );
        register_mesh_component( line );
    }

    void WireBuilder::remove_corner( const Corner1D& corner )
    {
        detail::remove_mesh_component( *this, corner );
        delete_corner( corner );
    }

    void WireBuilder::remove_line( const Line1D& line )
    {
        detail::remove_mesh_component( *this, line );
        delete_line( line );
    }

    void WireBuilder::remove_corners( absl::Span< const uuid > corner_ids )
    {
        for( const auto* corner :
            detail::remove_mesh_components< WireBuilder, Corner1D >(
                *this, corner_ids, [this]( const uuid& id ) -> const Corner1D& {
                    return wire_.corner( id );
                } ) )
        {
            delete_corner( *corner );
        }
    }

    void WireBuilder::remove_lines( absl::Span< const uuid > line_ids )
    {
        for( const auto* line :
            detail::remove_mesh_components< WireBuilder, Line1D >(
                *this, line_ids, [this]( const uuid& id ) -> const Line1D& {
                    return wire_.line( id );
                } ) )
        {
            delete_line( *line );
        }
    }

    void WireBuilder::remove_model_boundary( const ModelBoundary1D& boundary )
    {
        detail::remove_collection_component( *this, boundary );
        delete_model_boundary( boundary );
    }

    void WireBuilder::remove_corner_collection(
        const CornerCollection1D& collection )
    {
        detail::remove_collection_component( *this, collection );
        delete_corner_collection( collection );
    }

    void WireBuilder::remove_line_collection(
        const LineCollection1D& collection )
    {
        detail::remove_collection_component( *this, collection );
        delete_line_collection( collection );
    }

    void WireBuilder::add_corner_line_boundary_relationship(
        const Corner1D& corner, const Line1D& line )
    {
        add_boundary_relation( corner.component_id(), line.component_id() );
    }

    void WireBuilder::add_corner_line_internal_relationship(
        const Corner1D& corner, const Line1D& line )
    {
        add_internal_relation( corner.component_id(), line.component_id() );
    }

    void WireBuilder::add_corner_in_model_boundary(
        const Corner1D& corner, const ModelBoundary1D& boundary )
    {
        add_item_in_collection(
            corner.component_id(), boundary.component_id() );
    }

    void WireBuilder::add_corner_in_corner_collection(
        const Corner1D& corner, const CornerCollection1D& collection )
    {
        add_item_in_collection(
            corner.component_id(), collection.component_id() );
    }

    void WireBuilder::add_line_in_line_collection(
        const Line1D& line, const LineCollection1D& collection )
    {
        add_item_in_collection(
            line.component_id(), collection.component_id() );
    }

    void WireBuilder::set_point( index_t unique_vertex, const Point1D& point )
    {
        for( const auto& cmv : wire_.component_mesh_vertices( unique_vertex ) )
        {
            if( cmv.component_id.type == Line1D::component_type_static() )
            {
                line_mesh_builder( wire_.line( cmv.component_id.id ) )
                    ->set_point( cmv.vertex, point );
            }
            else if( cmv.component_id.type
                     == Corner1D::component_type_static() )
            {
                corner_mesh_builder( wire_.corner( cmv.component_id.id ) )
                    ->set_point( cmv.vertex, point );
            }
        }
    }
} // namespace geode
