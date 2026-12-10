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

#include <geode/mesh/helpers/convert_surface_mesh.hpp>

#include <absl/container/flat_hash_map.h>

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/logger.hpp>

#include <geode/geometry/basic_objects/polygon.hpp>
#include <geode/geometry/octree.hpp>
#include <geode/geometry/point.hpp>
#include <geode/geometry/vector.hpp>

#include <geode/mesh/builder/polygonal_surface_builder.hpp>
#include <geode/mesh/builder/triangulated_surface_builder.hpp>
#include <geode/mesh/core/light_regular_grid.hpp>
#include <geode/mesh/core/polygonal_surface.hpp>
#include <geode/mesh/core/regular_grid_solid.hpp>
#include <geode/mesh/core/regular_grid_surface.hpp>
#include <geode/mesh/core/surface_edges.hpp>
#include <geode/mesh/core/triangulated_surface.hpp>
#include <geode/mesh/helpers/detail/surface_merger.hpp>
#include <geode/mesh/helpers/internal/copy.hpp>
#include <geode/mesh/helpers/internal/grid_coordinate_reference_systems.hpp>

namespace
{
    template < geode::index_t dimension >
    bool all_polygons_are_simplex(
        const geode::SurfaceMesh< dimension >& surface )
    {
        for( const auto p : geode::Range{ surface.nb_polygons() } )
        {
            if( surface.nb_polygon_vertices( p ) > 3 )
            {
                return false;
            }
        }
        return true;
    }

    template < typename Surface, typename Builder >
    void copy_polygons( const Surface& surface, Builder& builder )
    {
        for( const auto p : geode::Range{ surface.nb_polygons() } )
        {
            absl::FixedArray< geode::index_t > vertices(
                surface.nb_polygon_vertices( p ) );
            for( const auto v :
                geode::LRange{ surface.nb_polygon_vertices( p ) } )
            {
                vertices[v] = surface.polygon_vertex( { p, v } );
            }
            builder.create_polygon( vertices );
        }
        for( const auto p : geode::Range{ surface.nb_polygons() } )
        {
            for( const auto e : geode::LRange{ surface.nb_polygon_edges( p ) } )
            {
                const geode::PolygonEdge edge{ p, e };
                if( const auto adj = surface.polygon_adjacent( edge ) )
                {
                    builder.set_polygon_adjacent( edge, adj.value() );
                }
            }
        }
    }

    template < geode::index_t dimension >
    void convert_surface( const geode::SurfaceMesh< dimension >& input,
        geode::SurfaceMesh< dimension >& output )
    {
        auto builder = geode::SurfaceMeshBuilder< dimension >::create( output );
        geode::internal::copy_points( input, *builder );
        output.vertex_attribute_manager().copy(
            input.vertex_attribute_manager() );
        geode::internal::copy_coordinate_reference_systems(
            input, output, *builder );
        copy_polygons( input, *builder );
        output.polygon_attribute_manager().copy(
            input.polygon_attribute_manager() );
        geode::internal::copy_meta_info( input, *builder );
    }

    template < typename SurfaceIn, typename SurfaceOut >
    void copy_surface_attributes(
        const SurfaceIn& surface_in, const SurfaceOut& surface_out )
    {
        geode::internal::copy_attributes( surface_in.vertex_attribute_manager(),
            surface_out.vertex_attribute_manager() );
        geode::internal::copy_attributes(
            surface_in.polygon_attribute_manager(),
            surface_out.polygon_attribute_manager() );
        if( surface_in.are_edges_enabled() )
        {
            surface_out.enable_edges();
            geode::internal::copy_attributes(
                surface_in.edges().edge_attribute_manager(),
                surface_out.edges().edge_attribute_manager() );
        }
    }

    template < geode::index_t dimension >
    std::unique_ptr< geode::TriangulatedSurface< dimension > >
        create_triangulated_surface_from_grid(
            const geode::Grid< dimension >& /*unused*/,
            absl::Span< const geode::index_t > /*unused*/ )
    {
        throw geode::OpenGeodeMeshException{ nullptr,
            geode::OpenGeodeException::TYPE::data,
            "[create_triangulated_surface_from_grid] Cannot convert "
            "SurfaceMesh from RegularGrid3D" };
    }

    std::array< geode::index_t, 4 > create_triangles_from_cross_pattern(
        geode::TriangulatedSurfaceBuilder2D& builder,
        const geode::Grid2D& grid,
        const geode::Grid2D::CellIndices& cell_indices,
        geode::index_t additional_vertex_id )
    {
        const auto cell_vertices = grid.cell_vertices( cell_indices );
        std::array< geode::index_t, 4 > cell_mesh_vertices;
        for( const auto vertex_id : geode::LIndices{ cell_mesh_vertices } )
        {
            const auto cell_vertex_id =
                grid.vertex_index( cell_vertices[vertex_id] );
            cell_mesh_vertices[vertex_id] = cell_vertex_id;
        }
        std::array< geode::index_t, 4 > created_triangles;
        created_triangles[0] = builder.create_triangle( { cell_mesh_vertices[0],
            cell_mesh_vertices[1], additional_vertex_id } );
        created_triangles[1] = builder.create_triangle( { cell_mesh_vertices[1],
            cell_mesh_vertices[3], additional_vertex_id } );
        created_triangles[2] = builder.create_triangle( { cell_mesh_vertices[3],
            cell_mesh_vertices[2], additional_vertex_id } );
        created_triangles[3] = builder.create_triangle( { cell_mesh_vertices[2],
            cell_mesh_vertices[0], additional_vertex_id } );
        return created_triangles;
    }

    std::array< geode::index_t, 2 > create_triangles_from_diagonal_pattern(
        geode::TriangulatedSurfaceBuilder2D& builder,
        const geode::Grid2D& grid,
        const geode::Grid2D::CellIndices& cell_indices )
    {
        const auto cell_vertices = grid.cell_vertices( cell_indices );
        std::array< geode::index_t, 4 > cell_mesh_vertices;
        for( const auto vertex_id : geode::LIndices{ cell_mesh_vertices } )
        {
            const auto cell_vertex_id =
                grid.vertex_index( cell_vertices[vertex_id] );
            cell_mesh_vertices[vertex_id] = cell_vertex_id;
        }
        std::array< geode::index_t, 2 > created_triangles;
        created_triangles[0] = builder.create_triangle( { cell_mesh_vertices[0],
            cell_mesh_vertices[1], cell_mesh_vertices[3] } );
        created_triangles[1] = builder.create_triangle( { cell_mesh_vertices[0],
            cell_mesh_vertices[3], cell_mesh_vertices[2] } );
        return created_triangles;
    }

    void create_polygons_from_grid_cells(
        const geode::PolygonalSurface2D& surface,
        geode::PolygonalSurfaceBuilder2D& builder,
        const geode::Grid2D& grid )
    {
        geode::GenericMapping< geode::index_t > old2new_mapping;
        for( const auto cell_id : geode::Range{ grid.nb_cells() } )
        {
            const auto cell_indices = grid.cell_indices( cell_id );
            const auto cell_vertices = grid.cell_vertices( cell_indices );
            std::array< geode::index_t, 4 > cell_mesh_vertices;
            for( const auto vertex_id : geode::LIndices{ cell_mesh_vertices } )
            {
                cell_mesh_vertices[vertex_id] =
                    grid.vertex_index( cell_vertices[vertex_id] );
            }
            builder.create_polygon(
                { cell_mesh_vertices[0], cell_mesh_vertices[1],
                    cell_mesh_vertices[3], cell_mesh_vertices[2] } );
        }
        builder.compute_polygon_adjacencies();
        geode::internal::copy_attributes( grid.cell_attribute_manager(),
            surface.polygon_attribute_manager() );
    }

    void create_triangles_from_grid_cells(
        const geode::TriangulatedSurface2D& surface,
        geode::TriangulatedSurfaceBuilder2D& builder,
        const geode::Grid2D& grid,
        absl::Span< const geode::index_t > cells_to_densify )
    {
        builder.reserve_triangles(
            2 * grid.nb_cells() + 2 * cells_to_densify.size() );
        std::vector< bool > to_densify( grid.nb_cells(), false );
        for( const auto& cell_id : cells_to_densify )
        {
            to_densify[cell_id] = true;
        }
        geode::GenericMapping< geode::index_t > old2new_mapping;
        for( const auto cell_id : geode::Range{ grid.nb_cells() } )
        {
            if( to_densify[cell_id] )
            {
                continue;
            }
            const auto cell_indices = grid.cell_indices( cell_id );
            for( const auto triangle_id :
                create_triangles_from_diagonal_pattern(
                    builder, grid, cell_indices ) )
            {
                old2new_mapping.map( cell_id, triangle_id );
            }
        }
        for( const auto cell_index : geode::Indices{ cells_to_densify } )
        {
            const auto cell_indices =
                grid.cell_indices( cells_to_densify.at( cell_index ) );
            const auto additional_vertex_id =
                grid.nb_grid_vertices() + cell_index;
            for( const auto triangle_id : create_triangles_from_cross_pattern(
                     builder, grid, cell_indices, additional_vertex_id ) )
            {
                old2new_mapping.map(
                    cells_to_densify.at( cell_index ), triangle_id );
            }
        }
        builder.compute_polygon_adjacencies();
        surface.polygon_attribute_manager().import(
            grid.cell_attribute_manager(), old2new_mapping );
    }

    void create_vertices_from_grid( const geode::SurfaceMesh2D& surface,
        geode::SurfaceMeshBuilder2D& builder,
        const geode::Grid2D& grid,
        absl::Span< const geode::index_t > cells_to_densify )
    {
        builder.create_vertices(
            grid.nb_grid_vertices() + cells_to_densify.size() );
        auto& surface_attribute_manager = surface.vertex_attribute_manager();
        geode::internal::copy_attributes(
            grid.grid_vertex_attribute_manager(), surface_attribute_manager );
        std::vector< geode::index_t > new_to_old(
            grid.nb_grid_vertices() + cells_to_densify.size(), geode::NO_ID );
        for( const auto vertex_id : geode::Range{ grid.nb_grid_vertices() } )
        {
            builder.set_point( vertex_id,
                grid.grid_point( grid.vertex_indices( vertex_id ) ) );
            new_to_old[vertex_id] = vertex_id;
        }
        // Registered before the interpolations below: they fill the CRSs
        // of the densified vertices
        geode::internal::copy_grid_coordinate_reference_systems(
            grid, surface, builder, new_to_old );
        geode::index_t counter{ grid.nb_grid_vertices() };
        for( const auto cell_id : cells_to_densify )
        {
            const auto cell_indices = grid.cell_indices( cell_id );
            builder.set_point( counter, grid.cell_barycenter( cell_indices ) );
            std::vector< geode::index_t > cell_vertices;
            std::vector< double > lambdas;
            cell_vertices.reserve( 4 );
            lambdas.reserve( 4 );
            geode::Point2D position{ { 0., 0. } };
            for( const auto& vertex_indices :
                grid.cell_vertices( cell_indices ) )
            {
                cell_vertices.push_back( grid.vertex_index( vertex_indices ) );
                lambdas.push_back( 0.25 );
                position += grid.grid_point( vertex_indices ) * 0.25;
            }
            surface_attribute_manager.interpolate_attribute_value(
                { cell_vertices, lambdas }, counter );
            builder.set_point( counter, position );
            counter++;
        }
    }

    template <>
    std::unique_ptr< geode::TriangulatedSurface2D >
        create_triangulated_surface_from_grid( const geode::Grid2D& grid,
            absl::Span< const geode::index_t > cells_to_densify )
    {
        auto surface = geode::TriangulatedSurface2D::create();
        auto builder = geode::TriangulatedSurfaceBuilder2D::create( *surface );
        create_vertices_from_grid( *surface, *builder, grid, cells_to_densify );
        create_triangles_from_grid_cells(
            *surface, *builder, grid, cells_to_densify );
        return surface;
    }

    std::unique_ptr< geode::PolygonalSurface2D >
        create_polygonal_surface_from_grid( const geode::Grid2D& grid )
    {
        auto surface = geode::PolygonalSurface2D::create();
        auto builder = geode::PolygonalSurfaceBuilder2D::create( *surface );
        create_vertices_from_grid( *surface, *builder, grid, {} );
        create_polygons_from_grid_cells( *surface, *builder, grid );
        return surface;
    }

    std::unique_ptr< geode::PolygonalSurface2D >
        create_polygonal_surface_from_octree( const geode::Octree2D& octree )
    {
        auto mesh = geode::PolygonalSurface2D::create();
        auto builder = geode::PolygonalSurfaceBuilder2D::create( *mesh );
        const auto leaves = octree.leaves();
        absl::flat_hash_map< std::array< geode::index_t, 2 >, geode::index_t >
            corner_ids;
        corner_ids.reserve( leaves.size() * 2 );
        geode::GenericMapping< geode::index_t > old2new_mapping;
        for( const auto leaf : leaves )
        {
            const auto box = octree.cell_bounding_box( leaf );
            const auto& anchor = octree.cell_anchor( leaf );
            const geode::index_t size{ geode::index_t{ 1 }
                                       << ( octree.max_depth()
                                              - octree.level( leaf ) ) };
            std::array< geode::index_t, 4 > corners;
            for( const auto c : geode::LRange{ 4 } )
            {
                std::array< geode::index_t, 2 > key;
                geode::Point2D point;
                for( const auto d : geode::LRange{ 2 } )
                {
                    const auto upper = ( ( c >> d ) & 1u ) != 0;
                    key[d] = anchor[d] + ( upper ? size : geode::index_t{ 0 } );
                    point.set_value( d,
                        upper ? box.max().value( d ) : box.min().value( d ) );
                }
                const auto it =
                    corner_ids.try_emplace( key, mesh->nb_vertices() );
                if( it.second )
                {
                    builder->create_point( point );
                }
                corners[c] = it.first->second;
            }
            const auto element_id = builder->create_polygon(
                { corners[0], corners[1], corners[3], corners[2] } );
            old2new_mapping.map( leaf, element_id );
        }
        builder->compute_polygon_adjacencies();
        mesh->polygon_attribute_manager().import(
            octree.cell_attribute_manager(), old2new_mapping );
        return mesh;
    }

    std::vector< geode::index_t > checked_cells_to_densify(
        const geode::Grid2D& grid,
        absl::Span< const geode::index_t > cells_to_densify )
    {
        std::vector< bool > already_added( grid.nb_cells(), false );
        std::vector< geode::index_t > cells;
        cells.reserve( cells_to_densify.size() );
        for( const auto cell_id : cells_to_densify )
        {
            geode::OpenGeodeMeshException::check_exception(
                cell_id < grid.nb_cells(), nullptr,
                geode::OpenGeodeException::TYPE::data,
                "[convert_grid_into_densified_triangulated_surface] Cell ",
                cell_id, " to densify is out of range (the grid has ",
                grid.nb_cells(), " cells)" );
            if( already_added[cell_id] )
            {
                continue;
            }
            already_added[cell_id] = true;
            cells.push_back( cell_id );
        }
        return cells;
    }
} // namespace

namespace geode
{
    template < index_t dimension >
    std::unique_ptr< PolygonalSurface< dimension > >
        convert_surface_mesh_into_polygonal_surface(
            const SurfaceMesh< dimension >& surface )
    {
        auto poly_surface = PolygonalSurface< dimension >::create();
        convert_surface( surface, *poly_surface );
        return poly_surface;
    }

    template < index_t dimension >
    std::optional< std::unique_ptr< TriangulatedSurface< dimension > > >
        convert_surface_mesh_into_triangulated_surface(
            const SurfaceMesh< dimension >& surface )
    {
        if( surface.type_name()
            == TriangulatedSurface< dimension >::type_name_static() )
        {
            return dynamic_cast< const TriangulatedSurface< dimension >& >(
                surface )
                .clone();
        }
        if( surface.type_name()
            == RegularGrid< dimension >::type_name_static() )
        {
            std::optional< std::unique_ptr< TriangulatedSurface< dimension > > >
                result{ create_triangulated_surface_from_grid(
                    dynamic_cast< const RegularGrid< dimension >& >( surface ),
                    {} ) };
            auto builder = TriangulatedSurfaceBuilder< dimension >::create(
                *result->get() );
            internal::copy_meta_info( surface, *builder );
            return result;
        }
        if( !all_polygons_are_simplex( surface ) )
        {
            Logger::info( "[convert_surface_mesh_into_triangulated_surface] "
                          "SurfaceMesh is not made of only triangles." );
            return std::nullopt;
        }
        std::optional< std::unique_ptr< TriangulatedSurface< dimension > > >
            tri_surface{ TriangulatedSurface< dimension >::create() };
        convert_surface( surface, *tri_surface->get() );
        return tri_surface;
    }

    std::unique_ptr< TriangulatedSurface2D >
        convert_grid_into_triangulated_surface( const Grid2D& grid )
    {
        return create_triangulated_surface_from_grid( grid, {} );
    }

    std::unique_ptr< PolygonalSurface2D > convert_grid_into_polygonal_surface(
        const Grid2D& grid )
    {
        return create_polygonal_surface_from_grid( grid );
    }

    std::unique_ptr< PolygonalSurface2D > convert_octree_into_polygonal_surface(
        const Octree2D& octree )
    {
        return create_polygonal_surface_from_octree( octree );
    }

    std::unique_ptr< TriangulatedSurface2D >
        convert_grid_into_densified_triangulated_surface( const Grid2D& grid,
            absl::Span< const geode::index_t > cells_to_densify )
    {
        return create_triangulated_surface_from_grid(
            grid, checked_cells_to_densify( grid, cells_to_densify ) );
    }

    template < index_t dimension >
    void triangulate_surface_mesh( SurfaceMesh< dimension >& surface )
    {
        triangulate_surface_mesh(
            surface, *SurfaceMeshBuilder< dimension >::create( surface ) );
    }

    template < index_t dimension >
    void triangulate_surface_mesh( const SurfaceMesh< dimension >& surface,
        SurfaceMeshBuilder< dimension >& builder )
    {
        std::vector< bool > to_delete( surface.nb_polygons(), false );
        for( const auto p : Range{ surface.nb_polygons() } )
        {
            const auto nb_vertices = surface.nb_polygon_vertices( p );
            to_delete[p] = nb_vertices != 3;
            if( nb_vertices > 3 )
            {
                using Edge = std::array< index_t, 2 >;
                absl::flat_hash_map< Edge, PolygonEdge > adjacents;
                const auto vertices = surface.polygon_vertices( p );
                for( const auto e : LRange{ nb_vertices } )
                {
                    if( const auto adj =
                            surface.polygon_adjacent_edge( { p, e } ) )
                    {
                        adjacents.emplace(
                            Edge{ vertices[e],
                                vertices[e + 1 == nb_vertices ? 0 : e + 1] },
                            adj.value() );
                    }
                }
                const auto new_triangles = surface.polygon( p ).triangulate();
                absl::FixedArray< index_t > new_polygons(
                    new_triangles.size() );
                for( const auto trgl : LIndices{ new_polygons } )
                {
                    const auto& new_triangle = new_triangles[trgl];
                    const std::array triangle{ vertices[new_triangle[0]],
                        vertices[new_triangle[1]], vertices[new_triangle[2]] };
                    new_polygons[trgl] = builder.create_polygon( triangle );
                    surface.polygon_attribute_manager().copy_attribute_value(
                        p, new_polygons[trgl] );
                    for( const auto e : LRange{ 3 } )
                    {
                        const auto vertex0 = triangle[e];
                        const auto vertex1 = triangle[e == 2 ? 0 : e + 1];
                        const auto adj_it =
                            adjacents.find( { vertex0, vertex1 } );
                        if( adj_it == adjacents.end() )
                        {
                            continue;
                        }
                        builder.set_polygon_adjacent(
                            adj_it->second, new_polygons[trgl] );
                        builder.set_polygon_adjacent( { new_polygons[trgl], e },
                            adj_it->second.polygon_id );
                    }
                }
                builder.compute_polygon_adjacencies( new_polygons );
            }
        }
        to_delete.resize( surface.nb_polygons(), false );
        builder.delete_polygons( to_delete );
    }

    std::unique_ptr< SurfaceMesh3D > convert_surface_mesh2d_into_3d(
        const SurfaceMesh2D& surface2d,
        local_index_t axis_to_add,
        double axis_coordinate )
    {
        auto surface3d = SurfaceMesh3D::create();
        auto builder3d = SurfaceMeshBuilder3D::create( *surface3d );
        internal::copy_meta_info( surface2d, *builder3d );
        internal::copy_points2d_into_3d(
            surface2d, *builder3d, axis_to_add, axis_coordinate );
        copy_polygons( surface2d, *builder3d );
        copy_surface_attributes( surface2d, *surface3d );
        internal::copy_coordinate_reference_systems(
            surface2d, *surface3d, *builder3d );
        return surface3d;
    }

    std::unique_ptr< SurfaceMesh2D > convert_surface_mesh3d_into_2d(
        const SurfaceMesh3D& surface3d, local_index_t axis_to_remove )
    {
        auto surface2d = SurfaceMesh2D::create();
        auto builder2d = SurfaceMeshBuilder2D::create( *surface2d );
        internal::copy_meta_info( surface3d, *builder2d );
        internal::copy_points3d_into_2d(
            surface3d, *builder2d, axis_to_remove );
        copy_polygons( surface3d, *builder2d );
        copy_surface_attributes( surface3d, *surface2d );
        internal::copy_coordinate_reference_systems(
            surface3d, *surface2d, *builder2d );
        return surface2d;
    }

    std::unique_ptr< PolygonalSurface3D > convert_polygonal_surface2d_into_3d(
        const PolygonalSurface2D& surface2d,
        local_index_t axis_to_add,
        double axis_coordinate )
    {
        auto surface3d = PolygonalSurface3D::create();
        auto builder3d = PolygonalSurfaceBuilder3D::create( *surface3d );
        internal::copy_meta_info( surface2d, *builder3d );
        internal::copy_points2d_into_3d(
            surface2d, *builder3d, axis_to_add, axis_coordinate );
        copy_polygons( surface2d, *builder3d );
        copy_surface_attributes( surface2d, *surface3d );
        internal::copy_coordinate_reference_systems(
            surface2d, *surface3d, *builder3d );
        return surface3d;
    }

    std::unique_ptr< PolygonalSurface2D > convert_polygonal_surface3d_into_2d(
        const PolygonalSurface3D& surface3d, local_index_t axis_to_remove )
    {
        auto surface2d = PolygonalSurface2D::create();
        auto builder2d = PolygonalSurfaceBuilder2D::create( *surface2d );
        internal::copy_meta_info( surface3d, *builder2d );
        internal::copy_points3d_into_2d(
            surface3d, *builder2d, axis_to_remove );
        copy_polygons( surface3d, *builder2d );
        copy_surface_attributes( surface3d, *surface2d );
        internal::copy_coordinate_reference_systems(
            surface3d, *surface2d, *builder2d );
        return surface2d;
    }

    std::unique_ptr< TriangulatedSurface3D >
        convert_triangulated_surface2d_into_3d(
            const TriangulatedSurface2D& surface2d,
            local_index_t axis_to_add,
            double axis_coordinate )
    {
        auto surface3d = TriangulatedSurface3D::create();
        auto builder3d = TriangulatedSurfaceBuilder3D::create( *surface3d );
        internal::copy_points2d_into_3d(
            surface2d, *builder3d, axis_to_add, axis_coordinate );
        internal::copy_meta_info( surface2d, *builder3d );
        copy_polygons( surface2d, *builder3d );
        copy_surface_attributes( surface2d, *surface3d );
        internal::copy_coordinate_reference_systems(
            surface2d, *surface3d, *builder3d );
        return surface3d;
    }

    std::unique_ptr< TriangulatedSurface2D >
        convert_triangulated_surface3d_into_2d(
            const TriangulatedSurface3D& surface3d,
            local_index_t axis_to_remove )
    {
        auto surface2d = TriangulatedSurface2D::create();
        auto builder2d = TriangulatedSurfaceBuilder2D::create( *surface2d );

        internal::copy_points3d_into_2d(
            surface3d, *builder2d, axis_to_remove );
        internal::copy_meta_info( surface3d, *builder2d );
        copy_polygons( surface3d, *builder2d );
        copy_surface_attributes( surface3d, *surface2d );
        internal::copy_coordinate_reference_systems(
            surface3d, *surface2d, *builder2d );
        return surface2d;
    }

    template std::unique_ptr< PolygonalSurface2D > opengeode_mesh_api
        convert_surface_mesh_into_polygonal_surface( const SurfaceMesh2D& );
    template std::unique_ptr< PolygonalSurface3D > opengeode_mesh_api
        convert_surface_mesh_into_polygonal_surface( const SurfaceMesh3D& );

    template std::optional< std::unique_ptr< TriangulatedSurface2D > >
        opengeode_mesh_api convert_surface_mesh_into_triangulated_surface(
            const SurfaceMesh2D& );
    template std::optional< std::unique_ptr< TriangulatedSurface3D > >
        opengeode_mesh_api convert_surface_mesh_into_triangulated_surface(
            const SurfaceMesh3D& );

    template void opengeode_mesh_api triangulate_surface_mesh( SurfaceMesh2D& );
    template void opengeode_mesh_api triangulate_surface_mesh( SurfaceMesh3D& );

    template void opengeode_mesh_api triangulate_surface_mesh(
        const SurfaceMesh2D&, SurfaceMeshBuilder2D& );
    template void opengeode_mesh_api triangulate_surface_mesh(
        const SurfaceMesh3D&, SurfaceMeshBuilder3D& );
} // namespace geode
