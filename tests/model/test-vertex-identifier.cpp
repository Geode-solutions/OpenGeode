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

#include <filesystem>
#include <sstream>

#include <bitsery/traits/vector.h>

#include <absl/algorithm/container.h>

#include <geode/basic/assert.hpp>
#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/logger.hpp>
#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/builder/surface_mesh_builder.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/surface_mesh.hpp>

#include <geode/model/mixin/builder/corners_builder.hpp>
#include <geode/model/mixin/builder/surfaces_builder.hpp>
#include <geode/model/mixin/builder/topology_builder.hpp>
#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/corners.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/mixin/core/surfaces.hpp>
#include <geode/model/mixin/core/topology.hpp>
#include <geode/model/mixin/core/vertex_identifier.hpp>
#include <geode/model/representation/builder/brep_builder.hpp>
#include <geode/model/representation/core/brep.hpp>
#include <geode/model/representation/io/brep_input.hpp>
#include <geode/model/representation/io/brep_output.hpp>

#include <geode/tests/common.hpp>

class CornerProvider : public geode::Topology, public geode::Corners2D
{
public:
    CornerProvider() = default;
};

class CornerProviderBuilder : public geode::TopologyBuilder,
                              public geode::CornersBuilder2D
{
public:
    CornerProviderBuilder( CornerProvider& corner_provider )
        : TopologyBuilder( corner_provider ),
          geode::CornersBuilder2D( corner_provider ),
          corner_provider_( corner_provider )
    {
    }

    const geode::uuid& add_corner()
    {
        const auto& id = create_corner();
        register_mesh_component( corner_provider_.corner( id ) );
        return id;
    }

private:
    CornerProvider& corner_provider_;
};

class SurfaceProvider : public geode::Topology, public geode::Surfaces2D
{
public:
    SurfaceProvider() = default;
};

class SurfaceProviderBuilder : public geode::TopologyBuilder,
                               public geode::SurfacesBuilder2D
{
public:
    SurfaceProviderBuilder( SurfaceProvider& surface_provider )
        : TopologyBuilder( surface_provider ),
          geode::SurfacesBuilder2D( surface_provider ),
          surface_provider_( surface_provider )
    {
    }

    const geode::uuid& add_surface()
    {
        const auto& id = create_surface();
        register_mesh_component( surface_provider_.surface( id ) );
        return id;
    }

private:
    SurfaceProvider& surface_provider_;
};

void test_create_unique_vertices( geode::VertexIdentifier& vertex_identifier )
{
    geode::VertexIdentifierBuilder builder{ vertex_identifier };
    builder.create_unique_vertices( 4 );
    geode::OpenGeodeModelException::test(
        vertex_identifier.nb_unique_vertices() == 4,
        "Creation of unique vertices is not correct" );
}

void test_set_unique_vertices(
    geode::VertexIdentifier& vertex_identifier, const CornerProvider& provider )
{
    geode::index_t count{ 0 };
    std::vector< geode::uuid > uuids;
    geode::VertexIdentifierBuilder builder{ vertex_identifier };
    for( const auto& corner : provider.corners() )
    {
        builder.set_unique_vertex( { corner.component_id(), 0 }, count++ % 3 );
        uuids.push_back( corner.id() );
    }

    geode::OpenGeodeModelException::test(
        vertex_identifier.nb_unique_vertices() == 4,
        "Creation of unique vertices is not correct" );

    const auto& uvertices0 = vertex_identifier.component_mesh_vertices( 0 );
    geode::OpenGeodeModelException::test(
        uvertices0.size() == 2, "Search of unique vertices is not correct" );
    geode::OpenGeodeModelException::test(
        vertex_identifier.has_component_mesh_vertices(
            0, geode::Corner2D::component_type_static() ),
        "Unique vertex should have component mesh vertices of type "
        "Corner" );

    const auto& uvertices3 = vertex_identifier.component_mesh_vertices( 3 );
    geode::OpenGeodeModelException::test(
        uvertices3.size() == 0, "Search of unique vertices is not correct" );
}

void test_modify_unique_vertices( geode::VertexIdentifier& vertex_identifier )
{
    geode::VertexIdentifierBuilder builder{ vertex_identifier };
    geode::OpenGeodeModelException::test( builder.create_unique_vertex() == 4,
        "Creation of an unique vertices is not correct" );

    const auto component_mesh_vertex0 =
        vertex_identifier.component_mesh_vertices( 0 ).front();

    builder.set_unique_vertex( component_mesh_vertex0, 0 );
    geode::OpenGeodeModelException::test(
        vertex_identifier.component_mesh_vertices( 0 ).size() == 2
            && vertex_identifier.component_mesh_vertices( 3 ).size() == 0,
        "Reset of a unique vertex (to similar value) is not correct" );

    builder.set_unique_vertex( component_mesh_vertex0, 4 );
    geode::OpenGeodeModelException::test(
        vertex_identifier.component_mesh_vertices( 0 ).size() == 1
            && vertex_identifier.component_mesh_vertices( 4 ).size() == 1,
        "Reset of a unique vertex is not correct - sizes" );
    geode::OpenGeodeModelException::test(
        vertex_identifier.unique_vertex( component_mesh_vertex0 ) == 4,
        "Reset of a unique vertex is not correct - values" );
}

std::vector< geode::ComponentMeshVertex > sorted_component_mesh_vertices(
    const geode::VertexIdentifier& vertex_identifier,
    geode::index_t unique_vertex )
{
    auto vertices = vertex_identifier.component_mesh_vertices( unique_vertex );
    absl::c_sort( vertices );
    return vertices;
}

std::uintmax_t vertices_file_size()
{
    return std::filesystem::file_size( std::filesystem::u8path( "vertices" ) );
}

/*
 * The vertices file stores the number of unique vertices, not their component
 * mesh vertices: these are rebuilt from the component mesh attributes when
 * the components are loaded, by repair_component_vertices. The rebuilt order
 * follows the component registration order, so lists are compared as sets.
 */
void test_save_and_load_unique_vertices(
    geode::VertexIdentifier& vertex_identifier, const CornerProvider& provider )
{
    vertex_identifier.save_unique_vertices( "." );
    const auto file_size = vertices_file_size();
    geode::VertexIdentifier vertex_identifier2;
    geode::VertexIdentifierBuilder loader{ vertex_identifier2 };
    loader.load_unique_vertices( "." );
    geode::OpenGeodeModelException::test(
        vertex_identifier2.nb_unique_vertices()
            == vertex_identifier.nb_unique_vertices(),
        "Save/Load of unique vertices are not correct (different number "
        "of unique vertices)" );
    for( const auto v_id :
        geode::Range{ vertex_identifier2.nb_unique_vertices() } )
    {
        geode::OpenGeodeModelException::test(
            vertex_identifier2.is_unique_vertex_isolated( v_id ),
            "Loaded unique vertices should be isolated before loading their "
            "components" );
    }
    for( const auto& corner : provider.corners() )
    {
        loader.load_mesh_component( corner );
    }
    loader.repair_component_vertices();
    for( const auto v_id :
        geode::Range{ vertex_identifier2.nb_unique_vertices() } )
    {
        geode::OpenGeodeModelException::test(
            sorted_component_mesh_vertices( vertex_identifier, v_id )
                == sorted_component_mesh_vertices( vertex_identifier2, v_id ),
            "Save/Load of unique vertices are not correct (different "
            "component mesh vertices)" );
    }

    // The file size does not depend on the number of component mesh vertices
    geode::VertexIdentifier empty_identifier;
    geode::VertexIdentifierBuilder{ empty_identifier }.create_unique_vertices(
        vertex_identifier.nb_unique_vertices() );
    empty_identifier.save_unique_vertices( "." );
    geode::OpenGeodeModelException::test( vertices_file_size() == file_size,
        "Saved unique vertices should not store the component mesh vertices "
        "(file size ",
        file_size, " instead of ", vertices_file_size(), ")" );
}

void test_update_unique_vertices()
{
    SurfaceProvider provider;
    SurfaceProviderBuilder builder( provider );

    const auto& surface_id = builder.add_surface();
    auto surf_builder =
        builder.surface_mesh_builder( provider.surface( surface_id ) );
    const auto surface_cid = provider.surface( surface_id ).component_id();
    builder.create_unique_vertices( 5 );
    for( const auto i : geode::Range{ 10 } )
    {
        surf_builder->create_vertex();
        builder.set_unique_vertex( { surface_cid, i },
            static_cast< geode::index_t >( std::floor( i / 2 ) ) );
    }
    surf_builder->create_polygon( { 1, 3, 5, 7, 9 } );

    geode::OpenGeodeModelException::test( provider.nb_unique_vertices() == 5,
        "Initialization of VertexIdentifier is not correct (nb)" );
    geode::OpenGeodeModelException::test(
        provider.component_mesh_vertices( 0 ).size() == 2,
        "Initialization of VertexIdentifier is not correct (uid 0)" );
    builder.unset_unique_vertex( { surface_cid, 0 }, 0 );
    geode::OpenGeodeModelException::test(
        provider.component_mesh_vertices( 0 ).size() == 1,
        "VertexIdentifier after unset mesh component 0 is not correct "
        "(size)" );
    geode::OpenGeodeModelException::test(
        provider.component_mesh_vertices( 0 ).front().vertex == 1,
        "VertexIdentifier after unset mesh component 0 is not correct "
        "(id)" );
    std::vector< bool > to_delete{ true, false, true, false, true, false, true,
        false, true, false };
    const auto old2new = surf_builder->delete_isolated_vertices();
    builder.update_unique_vertices( surface_cid, old2new );
    for( const auto uid : geode::Range{ 5 } )
    {
        geode::OpenGeodeModelException::test(
            provider.component_mesh_vertices( uid ).size() == 1,
            "VertexIdentifier after update_unique_vertices is not "
            "correct (size)" );
    }
}

geode::index_t count_component_mesh_vertices(
    const geode::VertexIdentifier& vertex_identifier,
    const geode::uuid& component_id )
{
    geode::index_t count{ 0 };
    for( const auto uv :
        geode::Range{ vertex_identifier.nb_unique_vertices() } )
    {
        for( const auto& cmv : vertex_identifier.component_mesh_vertices( uv ) )
        {
            if( cmv.component_id.id == component_id )
            {
                count++;
            }
        }
    }
    return count;
}

const geode::uuid& add_surface_with_vertices( SurfaceProviderBuilder& builder,
    const SurfaceProvider& provider,
    absl::Span< const geode::index_t > unique_vertices )
{
    const auto& surface_id = builder.add_surface();
    const auto& surface = provider.surface( surface_id );
    auto mesh_builder = builder.surface_mesh_builder( surface );
    for( const auto v : geode::Indices{ unique_vertices } )
    {
        mesh_builder->create_point( geode::Point2D{ { 1. * v, 0. } } );
        builder.set_unique_vertex(
            { surface.component_id(), v }, unique_vertices[v] );
    }
    return surface_id;
}

void test_unregister_mesh_component()
{
    SurfaceProvider provider;
    SurfaceProviderBuilder builder( provider );
    builder.create_unique_vertices( 6 );
    const auto& surface0 = add_surface_with_vertices(
        builder, provider, std::vector< geode::index_t >{ 0, 1, 2, 3, 4, 5 } );
    const auto& surface1 = add_surface_with_vertices(
        builder, provider, std::vector< geode::index_t >{ 0, 1, 2, 3, 4, 5 } );
    const auto& surface2 = add_surface_with_vertices(
        builder, provider, std::vector< geode::index_t >{ 0, 0, 1, 1, 2, 2 } );
    const auto& surface3 = builder.add_surface();

    builder.unregister_mesh_component( provider.surface( surface1 ) );
    geode::OpenGeodeModelException::test(
        count_component_mesh_vertices( provider, surface1 ) == 0,
        "[unregister] Component mesh vertices of unregistered surface "
        "should be removed" );
    geode::OpenGeodeModelException::test(
        count_component_mesh_vertices( provider, surface0 ) == 6
            && count_component_mesh_vertices( provider, surface2 ) == 6,
        "[unregister] Other component mesh vertices should be kept" );
    const auto& uv0 = provider.component_mesh_vertices( 0 );
    geode::OpenGeodeModelException::test(
        uv0.size() == 3 && uv0[0].component_id.id == surface0
            && uv0[1].component_id.id == surface2 && uv0[1].vertex == 0
            && uv0[2].component_id.id == surface2 && uv0[2].vertex == 1,
        "[unregister] Wrong component mesh vertices order on unique "
        "vertex 0" );

    builder.unregister_mesh_component( provider.surface( surface3 ) );
    geode::OpenGeodeModelException::test(
        count_component_mesh_vertices( provider, surface0 ) == 6
            && count_component_mesh_vertices( provider, surface2 ) == 6,
        "[unregister] Unregistering an empty component should not modify "
        "other component mesh vertices" );

    // Delete mesh vertices without updating the VertexIdentifier: the
    // component attribute no longer references unique vertex 0.
    auto mesh_builder =
        builder.surface_mesh_builder( provider.surface( surface2 ) );
    mesh_builder->create_polygon( { 2, 3, 4, 5 } );
    mesh_builder->delete_isolated_vertices();
    builder.unregister_mesh_component( provider.surface( surface2 ) );
    geode::OpenGeodeModelException::test(
        count_component_mesh_vertices( provider, surface2 ) == 0,
        "[unregister] Component mesh vertices of unregistered surface "
        "should be removed even if the VertexIdentifier is inconsistent" );
    geode::OpenGeodeModelException::test(
        count_component_mesh_vertices( provider, surface0 ) == 6,
        "[unregister] Other component mesh vertices should be kept (2)" );
}

void check_vertex_identifier_consistency( const SurfaceProvider& provider )
{
    for( const auto uv : geode::Range{ provider.nb_unique_vertices() } )
    {
        for( const auto& cmv : provider.component_mesh_vertices( uv ) )
        {
            geode::OpenGeodeModelException::test(
                provider.unique_vertex( cmv ) == uv,
                "[delete_isolated_vertices] Wrong unique vertex for ",
                cmv.string() );
        }
    }
}

void test_delete_isolated_vertices()
{
    SurfaceProvider provider;
    SurfaceProviderBuilder builder( provider );
    builder.create_unique_vertices( 6 );
    const auto& surface0 = add_surface_with_vertices(
        builder, provider, std::vector< geode::index_t >{ 0, 1, 2, 3, 4, 5 } );
    const auto& surface1 = add_surface_with_vertices(
        builder, provider, std::vector< geode::index_t >{ 5, 5, 3, 1 } );

    const auto identity = builder.delete_isolated_vertices();
    geode::OpenGeodeModelException::test(
        identity == std::vector< geode::index_t >{ 0, 1, 2, 3, 4, 5 },
        "[delete_isolated_vertices] Mapping should be identity when no "
        "unique vertex is isolated" );
    geode::OpenGeodeModelException::test( provider.nb_unique_vertices() == 6,
        "[delete_isolated_vertices] No unique vertex should be deleted" );
    check_vertex_identifier_consistency( provider );

    builder.unregister_mesh_component( provider.surface( surface0 ) );
    const auto old2new = builder.delete_isolated_vertices();
    geode::OpenGeodeModelException::test(
        old2new
            == std::vector< geode::index_t >{ geode::NO_ID, 0, geode::NO_ID, 1,
                geode::NO_ID, 2 },
        "[delete_isolated_vertices] Wrong mapping" );
    geode::OpenGeodeModelException::test( provider.nb_unique_vertices() == 3,
        "[delete_isolated_vertices] Wrong number of unique vertices" );
    check_vertex_identifier_consistency( provider );
    const auto& surface = provider.surface( surface1 );
    const std::array< geode::index_t, 4 > expected{ 2, 2, 1, 0 };
    for( const auto v : geode::LRange{ 4 } )
    {
        geode::OpenGeodeModelException::test(
            provider.unique_vertex( { surface.component_id(), v } )
                == expected[v],
            "[delete_isolated_vertices] Wrong unique vertex for vertex ", v );
    }
}

void test_unregister_after_load()
{
    geode::BRep brep;
    geode::BRepBuilder builder{ brep };
    const auto& surface0 = builder.add_surface();
    const auto& surface1 = builder.add_surface();
    builder.create_unique_vertices( 4 );
    for( const auto& surface_id : { surface0, surface1 } )
    {
        const auto& surface = brep.surface( surface_id );
        auto mesh_builder = builder.surface_mesh_builder( surface );
        for( const auto v : geode::Range{ 4 } )
        {
            mesh_builder->create_point( geode::Point3D{ { 1. * v, 0., 0. } } );
            builder.set_unique_vertex( { surface.component_id(), v }, v );
        }
    }
    const auto filename =
        absl::StrCat( "test_vertex_identifier.", brep.native_extension() );
    geode::save_brep( brep, filename );
    auto reloaded = geode::load_one( geode::load_brep( filename ), filename );
    geode::BRepBuilder reloaded_builder{ reloaded };
    reloaded_builder.remove_surface( reloaded.surface( surface0 ) );
    geode::OpenGeodeModelException::test(
        count_component_mesh_vertices( reloaded, surface0 ) == 0,
        "[unregister after load] Removed surface mesh vertices should be "
        "removed" );
    geode::OpenGeodeModelException::test(
        count_component_mesh_vertices( reloaded, surface1 ) == 4,
        "[unregister after load] Other surface mesh vertices should be "
        "kept" );
    for( const auto v : geode::Range{ 4 } )
    {
        geode::OpenGeodeModelException::test(
            reloaded.unique_vertex(
                { reloaded.surface( surface1 ).component_id(), v } )
                == v,
            "[unregister after load] Wrong unique vertex" );
    }
}

template < typename MeshComponent >
geode::index_t check_unique_vertices_after_assignment(
    const geode::BRep& brep, const MeshComponent& component )
{
    const auto& mesh = component.mesh();
    geode::index_t nb_assignments{ 0 };
    for( const auto vertex : geode::Range{ 1, mesh.nb_vertices() } )
    {
        const geode::ComponentMeshVertex source{ component.component_id(),
            vertex - 1 };
        const geode::ComponentMeshVertex target{ component.component_id(),
            vertex };
        const auto unique_vertex = brep.unique_vertex( target );
        if( brep.unique_vertex( source ) == unique_vertex )
        {
            continue;
        }
        mesh.vertex_attribute_manager().assign_attribute_value(
            source.vertex, target.vertex );
        geode::OpenGeodeModelException::test(
            brep.unique_vertex( target ) == unique_vertex,
            "[assign after load] Unique vertex of ", target.string(),
            " should be ", unique_vertex, ", not ",
            brep.unique_vertex( target ) );
        nb_assignments++;
    }
    return nb_assignments;
}

/*
 * Old files store the unique vertices attribute with other properties than
 * the ones set when registering a component.
 */
void test_assign_vertex_attributes_after_load( std::string_view file )
{
    const auto filename = absl::StrCat( geode::DATA_PATH, file );
    const auto brep = geode::load_one( geode::load_brep( filename ), filename );
    geode::index_t nb_assignments{ 0 };
    for( const auto& line : brep.lines() )
    {
        nb_assignments += check_unique_vertices_after_assignment( brep, line );
    }
    for( const auto& surface : brep.surfaces() )
    {
        nb_assignments +=
            check_unique_vertices_after_assignment( brep, surface );
    }
    geode::OpenGeodeModelException::test( nb_assignments > 0,
        "[assign after load] No vertex attribute assigned in ", file );
}

void test_component_mesh_vertex_deserialization()
{
    const geode::uuid nil{ geode::BITSERY::constructor };
    const auto created_id = bitsery::Access::create< geode::ComponentID >();
    geode::OpenGeodeModelException::test(
        created_id.type.get() == "undefined" && created_id.id == nil,
        "ComponentID created by bitsery should be undefined and nil" );
    const auto created_vertex =
        bitsery::Access::create< geode::ComponentMeshVertex >();
    geode::OpenGeodeModelException::test(
        created_vertex.component_id.type.get() == "undefined"
            && created_vertex.component_id.id == nil,
        "ComponentMeshVertex created by bitsery should have an undefined and "
        "nil ComponentID" );
    const geode::ComponentID default_id;
    geode::OpenGeodeModelException::test(
        default_id.id != nil, "Default ComponentID should generate its uuid" );

    const geode::ComponentID component_id{
        geode::Corner2D::component_type_static(), geode::uuid{}
    };
    std::vector< geode::ComponentMeshVertex > vertices{ { component_id, 3 },
        { { geode::Surface2D::component_type_static(), geode::uuid{} }, 7 } };
    std::stringstream stream;
    {
        geode::TContext context{};
        geode::Serializer archive{ context, stream };
        archive.object( component_id );
        archive.container( vertices, vertices.size() );
        archive.adapter().flush();
    }
    geode::ComponentID loaded_id{ geode::BITSERY::constructor };
    std::vector< geode::ComponentMeshVertex > loaded_vertices;
    {
        geode::TContext context{};
        const auto bytes = stream.str();
        geode::Deserializer archive{ context, bytes.data(), bytes.size() };
        archive.object( loaded_id );
        archive.container( loaded_vertices, vertices.size() );
        geode::OpenGeodeModelException::test(
            archive.adapter().error() == bitsery::ReaderError::NoError
                && archive.adapter().isCompletedSuccessfully(),
            "ComponentMeshVertex deserialization should succeed" );
    }
    geode::OpenGeodeModelException::test( loaded_id == component_id,
        "Deserialized ComponentID should be the saved one" );
    geode::OpenGeodeModelException::test( loaded_vertices == vertices,
        "Deserialized ComponentMeshVertex should be the saved ones" );
}

struct BatchUpdateModel
{
    BatchUpdateModel() : builder( provider )
    {
        for( const auto c : geode::Range{ 3 } )
        {
            ids.push_back( builder.add_surface() );
            const auto& surface = provider.surface( ids[c] );
            cids.push_back( surface.component_id() );
        }
        builder.create_unique_vertices( 12 );
        for( const auto c : geode::Range{ 3 } )
        {
            auto mesh_builder =
                builder.surface_mesh_builder( provider.surface( ids[c] ) );
            for( const auto i : geode::Range{ 12 } )
            {
                mesh_builder->create_vertex();
                if( ( i + c ) % 4 != 3 )
                {
                    builder.set_unique_vertex( { cids[c], i }, i );
                }
            }
        }
    }

    SurfaceProvider provider;
    SurfaceProviderBuilder builder;
    std::vector< geode::uuid > ids;
    std::vector< geode::ComponentID > cids;
};

void test_batch_update_unique_vertices()
{
    BatchUpdateModel batch;
    BatchUpdateModel sequential;
    // Components 0 and 1 get remaps and deletions, component 2 is untouched
    // (and absent from the map).
    std::vector< std::vector< geode::index_t > > old2new( 2 );
    for( const auto c : geode::Range{ 2 } )
    {
        geode::index_t next{ 0 };
        for( const auto i : geode::Range{ 12 } )
        {
            old2new[c].push_back(
                ( i * 5 + c ) % 3 == 0 ? geode::NO_ID : next++ );
        }
    }
    absl::flat_hash_map< geode::uuid, absl::Span< const geode::index_t > >
        mappings;
    for( const auto c : geode::Range{ 2 } )
    {
        mappings.emplace( batch.ids[c], old2new[c] );
    }
    batch.builder.update_unique_vertices( mappings );
    for( const auto c : geode::Range{ 2 } )
    {
        sequential.builder.update_unique_vertices(
            sequential.cids[c], old2new[c] );
    }

    const auto& a = batch.provider;
    const auto& b = sequential.provider;
    geode::OpenGeodeModelException::test(
        a.nb_unique_vertices() == b.nb_unique_vertices(),
        "Batch update changed the number of unique vertices" );
    for( const auto uv : geode::Range{ a.nb_unique_vertices() } )
    {
        const auto& va = a.component_mesh_vertices( uv );
        const auto& vb = b.component_mesh_vertices( uv );
        geode::OpenGeodeModelException::test( va.size() == vb.size(),
            "Batch update: wrong number of component vertices" );
        for( const auto i : geode::Range{ va.size() } )
        {
            geode::OpenGeodeModelException::test(
                va[i].component_id.id == batch.ids[0]
                    || va[i].component_id.id == batch.ids[1]
                    || va[i].component_id.id == batch.ids[2],
                "Batch update: unexpected component" );
            geode::OpenGeodeModelException::test(
                va[i].vertex == vb[i].vertex
                    && va[i].component_id.type == vb[i].component_id.type,
                "Batch update: component vertices differ or are unordered" );
            const auto c = va[i].component_id.id == batch.ids[0]   ? 0
                           : va[i].component_id.id == batch.ids[1] ? 1
                                                                   : 2;
            geode::OpenGeodeModelException::test(
                vb[i].component_id.id == sequential.ids[c],
                "Batch update: component order differs" );
            geode::OpenGeodeModelException::test(
                a.unique_vertex( va[i] ) == b.unique_vertex( vb[i] ),
                "Batch update: unique_vertex mismatch" );
        }
    }
    for( const auto c : geode::Range{ 3 } )
    {
        geode::OpenGeodeModelException::test(
            count_component_mesh_vertices( a, batch.ids[c] )
                == count_component_mesh_vertices( b, sequential.ids[c] ),
            "Batch update: wrong component vertex count" );
    }
    geode::OpenGeodeModelException::test(
        count_component_mesh_vertices( a, batch.ids[2] ) == 9,
        "Batch update modified an absent component" );
    geode::OpenGeodeModelException::test(
        count_component_mesh_vertices( a, batch.ids[0] ) < 9,
        "Batch update did not delete component vertices" );
}

static void test_batch_update_unique_vertices_empty_map()
{
    BatchUpdateModel batch;
    BatchUpdateModel reference;
    const absl::flat_hash_map< geode::uuid, absl::Span< const geode::index_t > >
        mappings;
    batch.builder.update_unique_vertices( mappings );

    const auto& batch_provider = batch.provider;
    const auto& reference_provider = reference.provider;
    geode::OpenGeodeModelException::test(
        batch_provider.nb_unique_vertices()
            == reference_provider.nb_unique_vertices(),
        "Empty batch update changed the number of unique vertices" );
    for( const auto unique_vertex :
        geode::Range{ batch_provider.nb_unique_vertices() } )
    {
        const auto& batch_vertices =
            batch_provider.component_mesh_vertices( unique_vertex );
        const auto& reference_vertices =
            reference_provider.component_mesh_vertices( unique_vertex );
        geode::OpenGeodeModelException::test(
            batch_vertices.size() == reference_vertices.size(),
            "Empty batch update changed the component vertices" );
        for( const auto vertex : geode::Indices{ batch_vertices } )
        {
            geode::OpenGeodeModelException::test(
                batch_vertices[vertex].vertex
                    == reference_vertices[vertex].vertex,
                "Empty batch update changed a component vertex" );
        }
    }
    constexpr geode::index_t NB_VERTICES_PER_COMPONENT{ 9 };
    for( const auto component : geode::Range{ 3 } )
    {
        geode::OpenGeodeModelException::test(
            count_component_mesh_vertices(
                batch_provider, batch.ids[component] )
                == NB_VERTICES_PER_COMPONENT,
            "Empty batch update modified a component" );
    }
}

void test()
{
    geode::OpenGeodeModelLibrary::initialize();
    test_component_mesh_vertex_deserialization();
    geode::VertexIdentifier vertex_identifier;
    geode::OpenGeodeModelException::test(
        vertex_identifier.nb_unique_vertices() == 0,
        "Initialization of VertexIdentifier is not correct" );

    CornerProvider provider;
    CornerProviderBuilder builder( provider );

    const auto& corner0_id = builder.add_corner();
    const auto& corner1_id = builder.add_corner();
    const auto& corner2_id = builder.add_corner();
    const auto& corner3_id = builder.add_corner();
    builder.corner_mesh_builder( provider.corner( corner0_id ) )
        ->create_point( geode::Point2D{ { 0.1, 2.3 } } );
    builder.corner_mesh_builder( provider.corner( corner1_id ) )
        ->create_point( geode::Point2D{ { 1.1, 4.3 } } );
    builder.corner_mesh_builder( provider.corner( corner2_id ) )
        ->create_point( geode::Point2D{ { 0.9, -3.7 } } );
    builder.corner_mesh_builder( provider.corner( corner3_id ) )
        ->create_point( geode::Point2D{ { 0.1, 2.3 } } );

    geode::VertexIdentifierBuilder vertex_id_builder{ vertex_identifier };
    vertex_id_builder.register_mesh_component( provider.corner( corner0_id ) );
    vertex_id_builder.register_mesh_component( provider.corner( corner1_id ) );
    vertex_id_builder.register_mesh_component( provider.corner( corner2_id ) );
    vertex_id_builder.register_mesh_component( provider.corner( corner3_id ) );

    test_create_unique_vertices( vertex_identifier );
    test_set_unique_vertices( vertex_identifier, provider );
    test_modify_unique_vertices( vertex_identifier );
    test_save_and_load_unique_vertices( vertex_identifier, provider );

    test_update_unique_vertices();
    test_batch_update_unique_vertices();
    test_batch_update_unique_vertices_empty_map();
    test_unregister_mesh_component();
    test_unregister_after_load();
    test_assign_vertex_attributes_after_load( "box_brep.og_brep" );
    test_assign_vertex_attributes_after_load(
        "physical_properties_v1.og_brep" );
    test_delete_isolated_vertices();

    builder.unregister_mesh_component( provider.corner( corner2_id ) );
    builder.register_mesh_component( provider.corner( corner2_id ) );

    const auto cmv = vertex_identifier.component_mesh_vertices( 4 ).front();
    vertex_id_builder.delete_isolated_vertices();
    geode::OpenGeodeModelException::test(
        vertex_identifier.unique_vertex( cmv ) == 3,
        "Wrong UID after delete_isolated_vertices" );
}

OPENGEODE_TEST( "vertex-identifier" )