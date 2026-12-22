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

#include <memory>

#include <geode/model/helpers/convert_to_mesh.hpp>

#include <absl/container/flat_hash_map.h>

#include <geode/basic/attribute.hpp>
#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/mapping.hpp>
#include <geode/basic/progress_logger.hpp>
#include <geode/basic/range.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/builder/solid_mesh_builder.hpp>
#include <geode/mesh/builder/surface_mesh_builder.hpp>
#include <geode/mesh/builder/triangulated_surface_builder.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/hybrid_solid.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/core/polygonal_surface.hpp>
#include <geode/mesh/core/polyhedral_solid.hpp>
#include <geode/mesh/core/solid_edges.hpp>
#include <geode/mesh/core/solid_facets.hpp>
#include <geode/mesh/core/solid_mesh.hpp>
#include <geode/mesh/core/surface_edges.hpp>
#include <geode/mesh/core/surface_mesh.hpp>
#include <geode/mesh/core/tetrahedral_solid.hpp>
#include <geode/mesh/core/triangulated_surface.hpp>
#include <geode/mesh/helpers/detail/create_mesh.hpp>
#include <geode/mesh/helpers/internal/copy.hpp>
#include <geode/mesh/helpers/repair_polygon_orientations.hpp>

#include <geode/model/helpers/component_mesh_edges.hpp>
#include <geode/model/helpers/component_mesh_polygons.hpp>
#include <geode/model/helpers/component_mesh_vertices.hpp>
#include <geode/model/mixin/core/block.hpp>
#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/core/brep.hpp>
#include <geode/model/representation/core/section.hpp>

namespace
{
    // Polyhedra converted between two increments of the polyhedron logger
    constexpr geode::index_t NB_POLYHEDRA_PER_INCREMENT{ 10000 };

    class UniqueVertexToMeshVertex
    {
    public:
        explicit UniqueVertexToMeshVertex( geode::index_t nb_unique_vertices )
            : mesh_vertices_( nb_unique_vertices, geode::NO_ID )
        {
        }

        [[nodiscard]] geode::index_t mesh_vertex(
            geode::index_t unique_vertex ) const
        {
            if( unique_vertex == geode::NO_ID )
            {
                return geode::NO_ID;
            }
            return mesh_vertices_[unique_vertex];
        }

        void set_mesh_vertex(
            geode::index_t unique_vertex, geode::index_t mesh_vertex )
        {
            mesh_vertices_[unique_vertex] = mesh_vertex;
        }

        void fill_mapping(
            geode::BijectiveMapping< geode::index_t >& mapping ) const
        {
            mapping.reserve( mesh_vertices_.size() );
            for( const auto unique_vertex : geode::Indices{ mesh_vertices_ } )
            {
                const auto mesh_vertex = mesh_vertices_[unique_vertex];
                if( mesh_vertex != geode::NO_ID )
                {
                    mapping.map( unique_vertex, mesh_vertex );
                }
            }
        }

    private:
        absl::FixedArray< geode::index_t > mesh_vertices_;
    };

    /*!
     * First component mesh vertex of each output mesh vertex, giving the
     * values of the CRSs copied from the component meshes.
     */
    class MeshVertexOrigins
    {
    public:
        void set_origin_if_unset( geode::index_t mesh_vertex,
            geode::index_t component_mesh,
            geode::index_t vertex )
        {
            if( mesh_vertex >= origins_.size() )
            {
                origins_.resize( mesh_vertex + 1 );
            }
            auto& origin = origins_[mesh_vertex];
            if( origin.mesh == geode::NO_ID )
            {
                origin = { component_mesh, vertex };
            }
        }

        /*!
         * Copy the CRSs common to every component mesh into the output
         * mesh: an output vertex takes the values of its first component
         * mesh vertex.
         */
        template < typename ComponentMesh, typename Mesh, typename Builder >
        void copy_coordinate_reference_systems(
            absl::Span< const std::reference_wrapper< const ComponentMesh > >
                component_meshes,
            const Mesh& mesh,
            Builder& builder )
        {
            origins_.resize( mesh.nb_vertices() );
            geode::internal::copy_common_coordinate_reference_systems(
                component_meshes, mesh, builder, origins_ );
        }

    private:
        std::vector< geode::internal::MeshVertexOrigin > origins_;
    };

    /*!
     * Replace model unique vertices by their output mesh vertices.
     * Return false if one of them is not in the output mesh.
     */
    template < typename Container >
    bool to_mesh_vertices(
        const UniqueVertexToMeshVertex& uv2mesh, Container& vertices )
    {
        for( auto& vertex : vertices )
        {
            vertex = uv2mesh.mesh_vertex( vertex );
            if( vertex == geode::NO_ID )
            {
                return false;
            }
        }
        return true;
    }

    /*!
     * Return the output mesh vertex of a component mesh vertex, creating it
     * if needed. Component vertices not linked to a unique vertex are not
     * merged with any other component vertex. The first component mesh
     * vertex of each output mesh vertex is recorded in origins.
     */
    template < typename ComponentMesh, typename MeshBuilder >
    geode::index_t find_or_create_mesh_vertex(
        UniqueVertexToMeshVertex& uv2mesh,
        absl::FixedArray< geode::index_t >& unlinked_vertices,
        MeshVertexOrigins& origins,
        geode::index_t component_mesh_index,
        const ComponentMesh& component_mesh,
        geode::index_t vertex,
        geode::index_t unique_vertex,
        MeshBuilder& mesh_builder )
    {
        auto mesh_vertex = geode::NO_ID;
        if( unique_vertex == geode::NO_ID )
        {
            auto& unlinked_vertex = unlinked_vertices[vertex];
            if( unlinked_vertex == geode::NO_ID )
            {
                unlinked_vertex =
                    mesh_builder.create_point( component_mesh.point( vertex ) );
            }
            mesh_vertex = unlinked_vertex;
        }
        else
        {
            mesh_vertex = uv2mesh.mesh_vertex( unique_vertex );
            if( mesh_vertex == geode::NO_ID )
            {
                mesh_vertex =
                    mesh_builder.create_point( component_mesh.point( vertex ) );
                uv2mesh.set_mesh_vertex( unique_vertex, mesh_vertex );
            }
        }
        origins.set_origin_if_unset(
            mesh_vertex, component_mesh_index, vertex );
        return mesh_vertex;
    }

    template < typename Model >
    void map_corner_vertices( Model& model,
        const UniqueVertexToMeshVertex& uv2mesh,
        geode::ModelToMeshMappings& model2mesh )
    {
        for( const auto& corner : model.corners() )
        {
            if( corner.mesh().nb_vertices() == 0 )
            {
                continue;
            }
            const auto mesh_vertex = uv2mesh.mesh_vertex(
                model.unique_vertex( { corner.component_id(), 0 } ) );
            if( mesh_vertex == geode::NO_ID )
            {
                // Corner not in the output mesh
                continue;
            }
            geode::OpenGeodeModelException::check_exception(
                !model2mesh.corner_vertices_mapping.has_mapping_output(
                    mesh_vertex ),
                corner.id(), geode::OpenGeodeException::TYPE::data,
                "[map_corner_vertices] Mesh vertex ", mesh_vertex,
                " is already mapped to another Corner vertex." );
            model2mesh.corner_vertices_mapping.map(
                { corner.id(), 0 }, mesh_vertex );
        }
    }

    template < typename Model >
    void build_edges_from_model( const Model& model,
        UniqueVertexToMeshVertex& uv2mesh,
        MeshVertexOrigins& origins,
        geode::ModelToMeshMappings& model2mesh,
        geode::EdgedCurveBuilder< Model::dim >& mesh_builder )
    {
        geode::index_t line_index{ 0 };
        for( const auto& line : model.lines() )
        {
            const auto& line_mesh = line.mesh();
            absl::FixedArray< geode::index_t > unlinked_vertices(
                line_mesh.nb_vertices(), geode::NO_ID );
            for( const auto& edge_id : geode::Range{ line_mesh.nb_edges() } )
            {
                std::array< geode::index_t, 2 > vertices;
                for( const auto edge_vertex_id : geode::LRange{ 2 } )
                {
                    const auto vertex =
                        line_mesh.edge_vertex( { edge_id, edge_vertex_id } );
                    const auto unique_vertex =
                        model.unique_vertex( { line.component_id(), vertex } );
                    vertices[edge_vertex_id] = find_or_create_mesh_vertex(
                        uv2mesh, unlinked_vertices, origins, line_index,
                        line_mesh, vertex, unique_vertex, mesh_builder );
                }
                const auto edge_index =
                    mesh_builder.create_edge( vertices[0], vertices[1] );
                model2mesh.line_edges_mapping.map(
                    { line.id(), edge_id }, edge_index );
            }
            line_index++;
        }
    }

    template < typename Model >
    std::tuple< std::unique_ptr< geode::EdgedCurve< Model::dim > >,
        geode::ModelToMeshMappings >
        convert_model_into_curve( const Model& model )
    {
        std::vector<
            std::reference_wrapper< const geode::EdgedCurve< Model::dim > > >
            meshes;
        meshes.reserve( model.nb_lines() );
        for( const auto& line : model.lines() )
        {
            meshes.emplace_back( line.mesh() );
        }
        std::tuple< std::unique_ptr< geode::EdgedCurve< Model::dim > >,
            geode::ModelToMeshMappings >
            result;
        auto& [mesh, model2mesh] = result;
        mesh = geode::detail::create_mesh< geode::EdgedCurve< Model::dim > >(
            meshes );
        auto mesh_builder =
            geode::EdgedCurveBuilder< Model::dim >::create( *mesh );
        UniqueVertexToMeshVertex uv2mesh{ model.nb_unique_vertices() };
        MeshVertexOrigins origins;
        build_edges_from_model(
            model, uv2mesh, origins, model2mesh, *mesh_builder );
        origins.copy_coordinate_reference_systems<
            geode::EdgedCurve< Model::dim > >( meshes, *mesh, *mesh_builder );
        map_corner_vertices( model, uv2mesh, model2mesh );
        uv2mesh.fill_mapping( model2mesh.unique_vertices_mapping );
        return result;
    }

    template < geode::index_t dim >
    void set_polygons_surface_adjacencies(
        const absl::FixedArray< geode::index_t >& polygons,
        const geode::SurfaceMesh< dim >& surface_mesh,
        geode::SurfaceMeshBuilder< dim >& mesh_builder )
    {
        for( const auto polygon_id :
            geode::Range{ surface_mesh.nb_polygons() } )
        {
            for( const auto edge_id :
                geode::LRange{ surface_mesh.nb_polygon_edges( polygon_id ) } )
            {
                if( const auto adj = surface_mesh.polygon_adjacent(
                        { polygon_id, edge_id } ) )
                {
                    mesh_builder.set_polygon_adjacent(
                        { polygons[polygon_id], edge_id },
                        polygons[adj.value()] );
                }
            }
        }
    }

    template < typename Model >
    void build_polygons_from_model( const Model& model,
        geode::SurfaceMeshBuilder< Model::dim >& mesh_builder,
        UniqueVertexToMeshVertex& uv2mesh,
        MeshVertexOrigins& origins,
        geode::ModelToMeshMappings& model2mesh )
    {
        geode::index_t surface_index{ 0 };
        for( const auto& surface : model.surfaces() )
        {
            const auto& surface_mesh = surface.mesh();
            absl::FixedArray< geode::index_t > polygons(
                surface_mesh.nb_polygons() );
            absl::FixedArray< geode::index_t > unlinked_vertices(
                surface_mesh.nb_vertices(), geode::NO_ID );
            for( const auto polygon_id :
                geode::Range{ surface_mesh.nb_polygons() } )
            {
                absl::FixedArray< geode::index_t > polygon_vertices(
                    surface_mesh.nb_polygon_vertices( polygon_id ) );
                for( const auto polygon_vertex :
                    geode::LIndices{ polygon_vertices } )
                {
                    const auto vertex = surface_mesh.polygon_vertex(
                        { polygon_id, polygon_vertex } );
                    const auto unique_vertex = model.unique_vertex(
                        { surface.component_id(), vertex } );
                    polygon_vertices[polygon_vertex] =
                        find_or_create_mesh_vertex( uv2mesh, unlinked_vertices,
                            origins, surface_index, surface_mesh, vertex,
                            unique_vertex, mesh_builder );
                }
                polygons[polygon_id] =
                    mesh_builder.create_polygon( polygon_vertices );
                model2mesh.surface_polygons_mapping.map(
                    { surface.id(), polygon_id }, polygons[polygon_id] );
            }
            set_polygons_surface_adjacencies< Model::dim >(
                polygons, surface_mesh, mesh_builder );
            surface_index++;
        }
    }

    template < typename Model, typename MeshType >
    void map_line_edges( Model& model,
        const UniqueVertexToMeshVertex& uv2mesh,
        geode::ModelToMeshMappings& model2mesh,
        MeshType& mesh )
    {
        mesh.enable_edges();
        for( const auto& line : model.lines() )
        {
            const auto& line_mesh = line.mesh();
            for( const auto line_edge : geode::Range{ line_mesh.nb_edges() } )
            {
                auto vertices =
                    geode::edge_unique_vertices( model, line, line_edge );
                if( !to_mesh_vertices( uv2mesh, vertices ) )
                {
                    // Line edge not in the output mesh
                    continue;
                }
                const auto mesh_edge =
                    mesh.edges().edge_from_vertices( vertices );
                if( !mesh_edge )
                {
                    // Line edge not in the output mesh
                    continue;
                }
                geode::OpenGeodeModelException::check_exception(
                    !model2mesh.line_edges_mapping.has_mapping_output(
                        mesh_edge.value() ),
                    line.id(), geode::OpenGeodeException::TYPE::data,
                    "[map_line_edges] Mesh edge ", mesh_edge.value(),
                    " is already mapped to another Line edge." );
                model2mesh.line_edges_mapping.map(
                    { line.id(), line_edge }, mesh_edge.value() );
            }
        }
    }

    template < typename Model >
    std::tuple< std::unique_ptr< geode::SurfaceMesh< Model::dim > >,
        geode::ModelToMeshMappings >
        convert_model_into_surface( const Model& model )
    {
        std::vector<
            std::reference_wrapper< const geode::SurfaceMesh< Model::dim > > >
            meshes;
        meshes.reserve( model.nb_surfaces() );
        for( const auto& surface : model.surfaces() )
        {
            meshes.emplace_back( surface.mesh() );
        }
        std::tuple< std::unique_ptr< geode::SurfaceMesh< Model::dim > >,
            geode::ModelToMeshMappings >
            result;
        auto& [mesh, model2mesh] = result;
        mesh = geode::detail::create_mesh< geode::SurfaceMesh< Model::dim > >(
            meshes );
        auto mesh_builder =
            geode::SurfaceMeshBuilder< Model::dim >::create( *mesh );
        UniqueVertexToMeshVertex uv2mesh{ model.nb_unique_vertices() };
        MeshVertexOrigins origins;
        build_polygons_from_model(
            model, *mesh_builder, uv2mesh, origins, model2mesh );
        origins.copy_coordinate_reference_systems<
            geode::SurfaceMesh< Model::dim > >( meshes, *mesh, *mesh_builder );
        mesh_builder->compute_polygon_adjacencies();
        map_line_edges( model, uv2mesh, model2mesh, *mesh );
        map_corner_vertices( model, uv2mesh, model2mesh );
        uv2mesh.fill_mapping( model2mesh.unique_vertices_mapping );
        return result;
    }

    void set_block_polyhedra_adjacencies(
        const absl::FixedArray< geode::index_t >& polyhedra,
        const geode::SolidMesh3D& block_mesh,
        geode::SolidMeshBuilder3D& mesh_builder )
    {
        for( const auto polyhedron_id :
            geode::Range{ block_mesh.nb_polyhedra() } )
        {
            for( const auto polyhedron_facet : geode::LRange{
                     block_mesh.nb_polyhedron_facets( polyhedron_id ) } )
            {
                if( const auto adj = block_mesh.polyhedron_adjacent(
                        { polyhedron_id, polyhedron_facet } ) )
                {
                    mesh_builder.set_polyhedron_adjacent(
                        { polyhedra[polyhedron_id], polyhedron_facet },
                        polyhedra[adj.value()] );
                }
            }
        }
    }

    void build_polyhedra_from_model( const geode::BRep& brep,
        geode::SolidMeshBuilder3D& mesh_builder,
        UniqueVertexToMeshVertex& uv2mesh,
        MeshVertexOrigins& origins,
        geode::ModelToMeshMappings& brep2mesh )
    {
        absl::FixedArray< bool > is_point_set(
            brep.nb_unique_vertices(), false );
        // Steps: one per polyhedron, by batches, and one per Block for its
        // adjacencies
        geode::index_t nb_steps{ brep.nb_blocks() };
        for( const auto& block : brep.blocks() )
        {
            nb_steps += block.mesh().nb_polyhedra();
        }
        geode::ProgressLogger logger{ geode::Logger::LEVEL::debug,
            "Converting Block polyhedra", nb_steps };
        geode::index_t block_index{ 0 };
        for( const auto& block : brep.blocks() )
        {
            geode::index_t nb_pending_polyhedra{ 0 };
            const auto& block_mesh = block.mesh();
            absl::FixedArray< geode::index_t > polyhedra(
                block_mesh.nb_polyhedra() );
            absl::FixedArray< geode::index_t > unlinked_vertices(
                block_mesh.nb_vertices(), geode::NO_ID );
            for( const auto polyhedron_id :
                geode::Range{ block_mesh.nb_polyhedra() } )
            {
                absl::FixedArray< geode::index_t > polyhedron_vertices(
                    block_mesh.nb_polyhedron_vertices( polyhedron_id ) );
                for( const auto polyhedron_vertex : geode::LRange{
                         block_mesh.nb_polyhedron_vertices( polyhedron_id ) } )
                {
                    const auto vertex = block_mesh.polyhedron_vertex(
                        { polyhedron_id, polyhedron_vertex } );
                    const auto unique_vertex =
                        brep.unique_vertex( { block.component_id(), vertex } );
                    polyhedron_vertices[polyhedron_vertex] =
                        find_or_create_mesh_vertex( uv2mesh, unlinked_vertices,
                            origins, block_index, block_mesh, vertex,
                            unique_vertex, mesh_builder );
                    if( unique_vertex != geode::NO_ID
                        && !is_point_set[unique_vertex] )
                    {
                        mesh_builder.set_point(
                            polyhedron_vertices[polyhedron_vertex],
                            block_mesh.point( vertex ) );
                        is_point_set[unique_vertex] = true;
                    }
                }
                absl::FixedArray< std::vector< geode::local_index_t > >
                    polyhedron_facet_vertices(
                        block_mesh.nb_polyhedron_facets( polyhedron_id ) );
                for( const auto polyhedron_facet : geode::LRange{
                         block_mesh.nb_polyhedron_facets( polyhedron_id ) } )
                {
                    auto& facet_vertices =
                        polyhedron_facet_vertices[polyhedron_facet];
                    facet_vertices.resize(
                        block_mesh.nb_polyhedron_facet_vertices(
                            { polyhedron_id, polyhedron_facet } ) );
                    for( const auto polyhedron_facet_vertex :
                        geode::LRange{ block_mesh.nb_polyhedron_facet_vertices(
                            { polyhedron_id, polyhedron_facet } ) } )
                    {
                        const auto vertex = block_mesh.polyhedron_facet_vertex(
                            { { polyhedron_id, polyhedron_facet },
                                polyhedron_facet_vertex } );
                        facet_vertices[polyhedron_facet_vertex] =
                            block_mesh
                                .vertex_in_polyhedron( polyhedron_id, vertex )
                                .value();
                    }
                }
                polyhedra[polyhedron_id] = mesh_builder.create_polyhedron(
                    polyhedron_vertices, polyhedron_facet_vertices );
                brep2mesh.solid_polyhedra_mapping.map(
                    { block.id(), polyhedron_id }, polyhedra[polyhedron_id] );
                if( ++nb_pending_polyhedra == NB_POLYHEDRA_PER_INCREMENT )
                {
                    logger.increment( nb_pending_polyhedra );
                    nb_pending_polyhedra = 0;
                }
            }
            logger.increment( nb_pending_polyhedra );
            set_block_polyhedra_adjacencies(
                polyhedra, block_mesh, mesh_builder );
            logger.increment();
            block_index++;
        }
    }

    void map_polygons_to_solid_facets( const geode::BRep& brep,
        const UniqueVertexToMeshVertex& uv2mesh,
        geode::ModelToMeshMappings& brep2mesh,
        geode::SolidMesh3D& mesh )
    {
        mesh.enable_facets();
        for( const auto& surface : brep.surfaces() )
        {
            const auto& surface_mesh = surface.mesh();
            for( const auto surface_polygon :
                geode::Range{ surface_mesh.nb_polygons() } )
            {
                auto vertices = geode::polygon_unique_vertices(
                    brep, surface, surface_polygon );
                if( !to_mesh_vertices( uv2mesh, vertices ) )
                {
                    // Surface polygon not in the output mesh
                    continue;
                }
                const auto solid_facet =
                    mesh.facets().facet_from_vertices( vertices );
                if( !solid_facet )
                {
                    // Surface polygon not in the output mesh
                    continue;
                }
                geode::OpenGeodeModelException::check_exception(
                    !brep2mesh.surface_polygons_mapping.has_mapping_output(
                        solid_facet.value() ),
                    surface.id(), geode::OpenGeodeException::TYPE::data,
                    "[map_polygons_to_solid_facets] Solid facet ",
                    solid_facet.value(),
                    " is already mapped to another Surface polygon." );
                brep2mesh.surface_polygons_mapping.map(
                    { surface.id(), surface_polygon }, solid_facet.value() );
            }
        }
    }
} // namespace

namespace geode
{
    std::tuple< std::unique_ptr< EdgedCurve< 2 > >, ModelToMeshMappings >
        convert_section_into_curve( const Section& section )
    {
        return convert_model_into_curve( section );
    }

    std::tuple< std::unique_ptr< EdgedCurve< 3 > >, ModelToMeshMappings >
        convert_brep_into_curve( const geode::BRep& brep )
    {
        return convert_model_into_curve( brep );
    }

    std::tuple< std::unique_ptr< SurfaceMesh2D >, ModelToMeshMappings >
        convert_section_into_surface( const Section& section )
    {
        return convert_model_into_surface( section );
    }

    std::tuple< std::unique_ptr< SurfaceMesh3D >, ModelToMeshMappings >
        convert_brep_into_surface( const BRep& brep )
    {
        return convert_model_into_surface( brep );
    }

    std::tuple< std::unique_ptr< SolidMesh3D >, ModelToMeshMappings >
        convert_brep_into_solid( const BRep& brep )
    {
        // Steps: polyhedra, Surface polygons, Line edges and Corners
        ProgressLogger logger{ Logger::LEVEL::debug,
            "Converting BRep into solid", 3 };
        std::vector< std::reference_wrapper< const geode::SolidMesh3D > >
            meshes;
        meshes.reserve( brep.nb_blocks() );
        for( const auto& block : brep.blocks() )
        {
            meshes.emplace_back( block.mesh() );
        }
        std::tuple< std::unique_ptr< geode::SolidMesh3D >, ModelToMeshMappings >
            result;
        auto& [mesh, brep2mesh] = result;
        mesh = geode::detail::create_mesh< SolidMesh3D >( meshes );
        auto mesh_builder = geode::SolidMeshBuilder< 3 >::create( *mesh );
        for( const auto unique_vertex :
            geode::Range{ brep.nb_unique_vertices() } )
        {
            OpenGeodeModelException::check_exception(
                brep.has_component_mesh_vertices(
                    unique_vertex, geode::Block3D::component_type_static() ),
                unique_vertex, OpenGeodeException::TYPE::data,
                "The model contains a vertex not in a block." );
        }
        UniqueVertexToMeshVertex uv2mesh{ brep.nb_unique_vertices() };
        const auto first_vertex =
            mesh_builder->create_vertices( brep.nb_unique_vertices() );
        for( const auto unique_vertex :
            geode::Range{ brep.nb_unique_vertices() } )
        {
            uv2mesh.set_mesh_vertex(
                unique_vertex, first_vertex + unique_vertex );
        }
        MeshVertexOrigins origins;
        build_polyhedra_from_model(
            brep, *mesh_builder, uv2mesh, origins, brep2mesh );
        logger.increment();
        origins.copy_coordinate_reference_systems< SolidMesh3D >(
            meshes, *mesh, *mesh_builder );
        uv2mesh.fill_mapping( brep2mesh.unique_vertices_mapping );
        if( mesh->nb_polyhedra() == 0 )
        {
            logger.increment( 2 );
            return result;
        }
        mesh_builder->compute_polyhedron_adjacencies();
        map_polygons_to_solid_facets( brep, uv2mesh, brep2mesh, *mesh );
        logger.increment();
        map_line_edges( brep, uv2mesh, brep2mesh, *mesh );
        map_corner_vertices( brep, uv2mesh, brep2mesh );
        logger.increment();
        return result;
    }

    std::tuple< std::unique_ptr< TriangulatedSurface3D >, ModelToMeshMappings >
        convert_block_boundaries_into_surface(
            const BRep& brep, const Block3D& block )
    {
        std::tuple< std::unique_ptr< TriangulatedSurface3D >,
            ModelToMeshMappings >
            result;
        auto& [mesh, brep2mesh] = result;
        mesh = TriangulatedSurface3D::create();
        auto builder = TriangulatedSurfaceBuilder3D::create( *mesh );
        std::vector< std::reference_wrapper< const SurfaceMesh3D > > meshes;
        MeshVertexOrigins origins;
        for( const auto& surface : brep.boundaries( block ) )
        {
            const auto& surface_mesh = surface.mesh();
            const auto surface_index = static_cast< index_t >( meshes.size() );
            meshes.emplace_back( surface_mesh );
            for( const auto p : Range{ surface_mesh.nb_polygons() } )
            {
                OpenGeodeModelException::check_exception(
                    surface_mesh.nb_polygon_vertices( p ) == 3, surface.id(),
                    OpenGeodeException::TYPE::data,
                    "[convert_block_boundaries_into_surface] Polygon ", p,
                    " of a boundary Surface is not a triangle" );
                std::array< index_t, 3 > triangle;
                for( const auto v : LRange{ 3 } )
                {
                    const auto vertex = surface_mesh.polygon_vertex( { p, v } );
                    const auto unique_vertex = brep.unique_vertex(
                        { surface.component_id(), vertex } );
                    if( !brep2mesh.unique_vertices_mapping.has_mapping_input(
                            unique_vertex ) )
                    {
                        brep2mesh.unique_vertices_mapping.map(
                            unique_vertex, builder->create_point(
                                               surface_mesh.point( vertex ) ) );
                    }
                    triangle[v] = brep2mesh.unique_vertices_mapping.in2out(
                        unique_vertex );
                    origins.set_origin_if_unset(
                        triangle[v], surface_index, vertex );
                }
                brep2mesh.surface_polygons_mapping.map(
                    { surface.id(), p }, builder->create_triangle( triangle ) );
            }
        }
        builder->compute_polygon_adjacencies();
        repair_polygon_orientations( *mesh, *builder );
        origins.copy_coordinate_reference_systems< SurfaceMesh3D >(
            meshes, *mesh, *builder );
        return result;
    }
} // namespace geode
