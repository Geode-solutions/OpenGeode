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

#include <geode/model/helpers/geometrical_operations_on_model.hpp>

#include <geode/basic/range.hpp>

#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/builder/regular_grid_solid_builder.hpp>
#include <geode/mesh/builder/regular_grid_surface_builder.hpp>
#include <geode/mesh/builder/solid_mesh_builder.hpp>
#include <geode/mesh/builder/surface_mesh_builder.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/core/regular_grid_solid.hpp>
#include <geode/mesh/core/regular_grid_surface.hpp>
#include <geode/mesh/core/solid_mesh.hpp>
#include <geode/mesh/core/surface_mesh.hpp>

#include <geode/model/mixin/core/block.hpp>
#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/builder/brep_builder.hpp>
#include <geode/model/representation/builder/section_builder.hpp>
#include <geode/model/representation/core/brep.hpp>
#include <geode/model/representation/core/section.hpp>

namespace
{
    template < geode::index_t dimension, typename Model >
    class ModelTransformer
    {
    public:
        using Transform = std::function< geode::Point< dimension >(
            const geode::Point< dimension >& ) >;

        ModelTransformer( const Model& model, const Transform& transform )
            : model_( model ),
              transform_( transform ),
              unique_points_( model.nb_unique_vertices() )
        {
            for( const auto unique_vertex :
                geode::Range{ model_.nb_unique_vertices() } )
            {
                if( model_.is_unique_vertex_isolated( unique_vertex ) )
                {
                    continue;
                }
                unique_points_[unique_vertex] =
                    transform_( model_.point( unique_vertex ) );
            }
        }

        template < typename ModelBuilder >
        void transform_corners_and_lines( ModelBuilder& builder ) const
        {
            for( const auto& corner : model_.corners() )
            {
                transform_component(
                    corner, *builder.corner_mesh_builder( corner ) );
            }
            for( const auto& line : model_.lines() )
            {
                transform_component( line, *builder.line_mesh_builder( line ) );
            }
        }

        /*!
         * Transform a component whose mesh may be a RegularGrid< dimension >
         * (Section surfaces, BRep blocks), then rebuild the grid coordinate
         * system from the moved vertices.
         */
        template < typename Component, typename MeshBuilder >
        void transform_grid_component(
            const Component& component, MeshBuilder& mesh_builder ) const
        {
            transform_component( component, mesh_builder );
            const auto* grid =
                dynamic_cast< const geode::RegularGrid< dimension >* >(
                    &component.mesh() );
            if( grid == nullptr )
            {
                return;
            }
            rebuild_grid_coordinate_system(
                *grid, dynamic_cast< geode::RegularGridBuilder< dimension >& >(
                           mesh_builder ) );
        }

        template < typename Component, typename MeshBuilder >
        void transform_component(
            const Component& component, MeshBuilder& mesh_builder ) const
        {
            const auto& mesh = component.mesh();
            for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
            {
                const auto unique_vertex = model_.unique_vertex(
                    { component.component_id(), vertex } );
                if( unique_vertex == geode::NO_ID )
                {
                    mesh_builder.set_point(
                        vertex, transform_( mesh.point( vertex ) ) );
                }
                else
                {
                    mesh_builder.set_point(
                        vertex, unique_points_[unique_vertex] );
                }
            }
        }

    private:
        /*!
         * Set the grid origin to the point of the grid vertex 0 and each grid
         * direction to the vector from this origin to the point of the next
         * grid vertex along this direction (as repair_grid_coordinate_system
         * of OpenGeodeRegularGrid does on load).
         */
        static void rebuild_grid_coordinate_system(
            const geode::RegularGrid< dimension >& grid,
            geode::RegularGridBuilder< dimension >& builder )
        {
            const auto origin = grid.point( 0 );
            std::array< geode::Vector< dimension >, dimension > directions;
            for( const auto d : geode::LRange{ dimension } )
            {
                typename geode::Grid< dimension >::VertexIndices next_vertex{};
                next_vertex[d] = 1;
                directions[d] = geode::Vector< dimension >{ origin,
                    grid.point( grid.vertex_index( next_vertex ) ) };
            }
            builder.set_grid_origin( origin );
            builder.set_grid_directions( std::move( directions ) );
        }

        const Model& model_;
        const Transform& transform_;
        std::vector< geode::Point< dimension > > unique_points_;
    };

    template < geode::index_t dimension >
    geode::Point< dimension > rescaled_point(
        const geode::Point< dimension >& point,
        const std::array< double, dimension >& scale )
    {
        auto result = point;
        for( const auto d : geode::LRange{ dimension } )
        {
            result.set_value( d, point.value( d ) * scale[d] );
        }
        return result;
    }
} // namespace

namespace geode
{
    void transform_brep( const BRep& brep,
        BRepBuilder& builder,
        const std::function< Point3D( const Point3D& ) >& transform )
    {
        const ModelTransformer< 3, BRep > transformer{ brep, transform };
        transformer.transform_corners_and_lines( builder );
        for( const auto& surface : brep.surfaces() )
        {
            transformer.transform_component(
                surface, *builder.surface_mesh_builder( surface ) );
        }
        for( const auto& block : brep.blocks() )
        {
            transformer.transform_grid_component(
                block, *builder.block_mesh_builder( block ) );
        }
    }

    void translate_brep(
        const BRep& brep, BRepBuilder& builder, const Vector3D& translation )
    {
        transform_brep( brep, builder, [&translation]( const Point3D& point ) {
            return point + translation;
        } );
    }

    void rescale_brep( const BRep& brep,
        BRepBuilder& builder,
        const std::array< double, 3 >& scale )
    {
        transform_brep( brep, builder, [&scale]( const Point3D& point ) {
            return rescaled_point< 3 >( point, scale );
        } );
    }

    void transform_section( const Section& section,
        SectionBuilder& builder,
        const std::function< Point2D( const Point2D& ) >& transform )
    {
        const ModelTransformer< 2, Section > transformer{ section, transform };
        transformer.transform_corners_and_lines( builder );
        for( const auto& surface : section.surfaces() )
        {
            transformer.transform_grid_component(
                surface, *builder.surface_mesh_builder( surface ) );
        }
    }

    void translate_section( const Section& section,
        SectionBuilder& builder,
        const Vector2D& translation )
    {
        transform_section(
            section, builder, [&translation]( const Point2D& point ) {
                return point + translation;
            } );
    }

    void rescale_section( const Section& section,
        SectionBuilder& builder,
        const std::array< double, 2 >& scale )
    {
        transform_section( section, builder, [&scale]( const Point2D& point ) {
            return rescaled_point< 2 >( point, scale );
        } );
    }
} // namespace geode
