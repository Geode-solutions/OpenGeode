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

#include <geode/mesh/helpers/detail/vertex_merger.hpp>

#include <string>
#include <vector>

#include <geode/basic/pimpl_impl.hpp>

#include <geode/geometry/nn_search.hpp>
#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/builder/solid_mesh_builder.hpp>
#include <geode/mesh/builder/surface_mesh_builder.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/mesh_factory.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/core/solid_mesh.hpp>
#include <geode/mesh/core/surface_mesh.hpp>
#include <geode/mesh/helpers/detail/create_mesh.hpp>
#include <geode/mesh/helpers/internal/copy.hpp>

namespace
{
    template < geode::index_t dimension, typename Mesh >
    const geode::CoordinateReferenceSystemManager< dimension >& crs_manager(
        const Mesh& mesh )
    {
        if constexpr( dimension == 1 )
        {
            return mesh.coordinate_reference_system_manager1D();
        }
        else if constexpr( dimension == 2 )
        {
            return mesh.coordinate_reference_system_manager2D();
        }
        else
        {
            return mesh.coordinate_reference_system_manager3D();
        }
    }

    template < geode::index_t dimension, typename Builder >
    geode::CoordinateReferenceSystemManagerBuilder< dimension >
        crs_manager_builder( Builder& builder )
    {
        if constexpr( dimension == 1 )
        {
            return builder.coordinate_reference_system_manager_builder1D();
        }
        else if constexpr( dimension == 2 )
        {
            return builder.coordinate_reference_system_manager_builder2D();
        }
        else
        {
            return builder.coordinate_reference_system_manager_builder3D();
        }
    }
} // namespace

namespace geode
{
    namespace detail
    {
        template < typename Mesh >
        class VertexMerger< Mesh >::Impl
        {
            static constexpr auto dimension = Mesh::dim;
            using Builder = typename Mesh::Builder;
            using ColocatedInfo = typename NNSearch< dimension >::ColocatedInfo;

        public:
            Impl( absl::Span< const std::reference_wrapper< const Mesh > >
                    meshes )
                : meshes_( meshes.begin(), meshes.end() ),
                  mesh_{ create_mesh( meshes ) },
                  builder_{ Builder::create( *mesh_ ) },
                  offset_vertices_( meshes.size() + 1 )
            {
                offset_vertices_[0] = 0;
                for( const auto m : Indices{ meshes_ } )
                {
                    const auto& mesh = meshes_[m].get();
                    offset_vertices_[m + 1] =
                        offset_vertices_[m] + mesh.nb_vertices();
                }
                vertices_origins_.resize( offset_vertices_.back() );
            }

            index_t vertex_in_merged( index_t mesh, index_t vertex ) const
            {
                OpenGeodeMeshException::check_assertion( mesh < meshes_.size(),
                    "[Merger::vertex_in_merged] Wrong mesh index" );
                OpenGeodeMeshException::check_assertion(
                    vertex < meshes_[mesh].get().nb_vertices(),
                    "[Merger::vertex_in_merged] Wrong mesh vertex index" );
                OpenGeodeMeshException::check_assertion(
                    offset_vertices_[mesh] + vertex < vertices_.size(),
                    "[Merger::vertex_in_merged] Wrong global vertex index" );
                return vertices_[offset_vertices_[mesh] + vertex];
            }

            const VertexOrigins& vertex_origins( index_t vertex ) const
            {
                return vertices_origins_[vertex];
            }

            absl::Span< const std::reference_wrapper< const Mesh > >
                meshes() const
            {
                return meshes_;
            }

            const Mesh& mesh() const
            {
                return *mesh_;
            }

            std::unique_ptr< Mesh > steal_mesh()
            {
                return std::move( mesh_ );
            }

            Builder& builder()
            {
                return *builder_;
            }

            void create_points( double epsilon )
            {
                auto info = create_colocated_index_mapping( epsilon );
                vertices_ = std::move( info.colocated_mapping );
                builder_->create_vertices( info.nb_unique_points() );
                for( const auto p : Range{ info.nb_unique_points() } )
                {
                    builder_->set_point( p, info.unique_points[p] );
                }
                for( const auto m : Indices{ meshes_ } )
                {
                    const auto& mesh = meshes_[m].get();
                    for( const auto v : Range{ mesh.nb_vertices() } )
                    {
                        vertices_origins_[vertex_in_merged( m, v )]
                            .emplace_back( m, v );
                    }
                }
                copy_coordinate_reference_systems();
            }

            void create_points( const Frame< dimension >& epsilon )
            {
                auto info = create_colocated_index_mapping( epsilon );
                vertices_ = std::move( info.colocated_mapping );
                builder_->create_vertices( info.nb_unique_points() );
                for( const auto p : Range{ info.nb_unique_points() } )
                {
                    builder_->set_point( p, info.unique_points[p] );
                }
                for( const auto m : Indices{ meshes_ } )
                {
                    const auto& mesh = meshes_[m].get();
                    for( const auto v : Range{ mesh.nb_vertices() } )
                    {
                        vertices_origins_[vertex_in_merged( m, v )]
                            .emplace_back( m, v );
                    }
                }
                copy_coordinate_reference_systems();
            }

        private:
            /*!
             * Copy the CRSs common to every merged mesh (same name, same
             * dimension): a merged vertex takes the values of its first
             * source vertex. The main active CRS (the merged points) is left
             * untouched.
             */
            void copy_coordinate_reference_systems()
            {
                const std::string main_active_name{ mesh_
                        ->main_coordinate_reference_system_manager()
                        .active_coordinate_reference_system_name() };
                copy_coordinate_reference_system_manager< 1 >(
                    dimension == 1 ? main_active_name : "" );
                copy_coordinate_reference_system_manager< 2 >(
                    dimension == 2 ? main_active_name : "" );
                copy_coordinate_reference_system_manager< 3 >(
                    dimension == 3 ? main_active_name : "" );
            }

            template < index_t crs_dimension >
            void copy_coordinate_reference_system_manager(
                std::string_view kept_crs_name )
            {
                const auto& first_manager =
                    crs_manager< crs_dimension >( meshes_.front().get() );
                std::vector< std::string > common_names;
                for( const auto& name :
                    first_manager.coordinate_reference_system_names() )
                {
                    if( name == kept_crs_name )
                    {
                        continue;
                    }
                    if( absl::c_all_of( meshes_, [&name]( const Mesh& mesh ) {
                            return crs_manager< crs_dimension >( mesh )
                                .coordinate_reference_system_exists( name );
                        } ) )
                    {
                        common_names.push_back( name );
                    }
                }
                const auto& manager = crs_manager< crs_dimension >( *mesh_ );
                auto builder =
                    crs_manager_builder< crs_dimension >( *builder_ );
                internal::register_coordinate_reference_system_copies(
                    first_manager, manager, builder,
                    mesh_->vertex_attribute_manager(), common_names,
                    kept_crs_name );
                std::vector< const CoordinateReferenceSystem< crs_dimension >* >
                    sources( meshes_.size() );
                for( const auto& name : common_names )
                {
                    if( !manager.coordinate_reference_system_exists( name ) )
                    {
                        continue;
                    }
                    for( const auto m : Indices{ meshes_ } )
                    {
                        sources[m] =
                            &crs_manager< crs_dimension >( meshes_[m].get() )
                                 .find_coordinate_reference_system( name );
                    }
                    auto& crs = builder.coordinate_reference_system( name );
                    for( const auto v : Range{ mesh_->nb_vertices() } )
                    {
                        const auto& origin = vertices_origins_[v].front();
                        crs.set_point(
                            v, sources[origin.mesh]->point( origin.vertex ) );
                    }
                }
            }

            template < typename EpsilonType >
            ColocatedInfo create_colocated_index_mapping(
                const EpsilonType& epsilon )
            {
                index_t nb_points{ 0 };
                for( const auto& mesh : meshes_ )
                {
                    nb_points += mesh.get().nb_vertices();
                }
                std::vector< Point< dimension > > points;
                points.reserve( nb_points );
                for( const auto& mesh : meshes_ )
                {
                    for( const auto v : Range{ mesh.get().nb_vertices() } )
                    {
                        points.emplace_back( mesh.get().point( v ) );
                    }
                }
                NNSearch< dimension > nnsearch{ std::move( points ) };
                return nnsearch.colocated_index_mapping( epsilon );
            }

        private:
            // Copy of the given references: the given span may refer to a
            // temporary (e.g. a braced list) destroyed after construction
            std::vector< std::reference_wrapper< const Mesh > > meshes_;
            std::unique_ptr< Mesh > mesh_;
            std::unique_ptr< Builder > builder_;
            std::vector< index_t > vertices_;
            absl::FixedArray< index_t > offset_vertices_;
            std::vector< VertexOrigins > vertices_origins_;
        };

        template < typename Mesh >
        VertexMerger< Mesh >::VertexMerger(
            absl::Span< const std::reference_wrapper< const Mesh > > meshes )
            : impl_{ meshes }
        {
        }

        template < typename Mesh >
        VertexMerger< Mesh >::VertexMerger( VertexMerger&& ) noexcept = default;

        template < typename Mesh >
        VertexMerger< Mesh >::~VertexMerger() = default;

        template < typename Mesh >
        index_t VertexMerger< Mesh >::vertex_in_merged(
            index_t mesh, index_t vertex ) const
        {
            return impl_->vertex_in_merged( mesh, vertex );
        }

        template < typename Mesh >
        auto VertexMerger< Mesh >::vertex_origins( index_t vertex ) const
            -> const VertexOrigins&
        {
            return impl_->vertex_origins( vertex );
        }

        template < typename Mesh >
        absl::Span< const std::reference_wrapper< const Mesh > >
            VertexMerger< Mesh >::meshes() const
        {
            return impl_->meshes();
        }

        template < typename Mesh >
        const Mesh& VertexMerger< Mesh >::mesh() const
        {
            return impl_->mesh();
        }

        template < typename Mesh >
        std::unique_ptr< Mesh > VertexMerger< Mesh >::steal_mesh()
        {
            return impl_->steal_mesh();
        }

        template < typename Mesh >
        auto VertexMerger< Mesh >::builder() -> Builder&
        {
            return impl_->builder();
        }

        template < typename Mesh >
        void VertexMerger< Mesh >::create_points( double epsilon )
        {
            impl_->create_points( epsilon );
        }

        template < typename Mesh >
        void VertexMerger< Mesh >::create_points(
            const Frame< Mesh::dim >& epsilons_frame )
        {
            impl_->create_points( epsilons_frame );
        }

        template class opengeode_mesh_api VertexMerger< PointSet2D >;
        template class opengeode_mesh_api VertexMerger< PointSet3D >;

        template class opengeode_mesh_api VertexMerger< EdgedCurve2D >;
        template class opengeode_mesh_api VertexMerger< EdgedCurve3D >;

        template class opengeode_mesh_api VertexMerger< SurfaceMesh2D >;
        template class opengeode_mesh_api VertexMerger< SurfaceMesh3D >;

        template class opengeode_mesh_api VertexMerger< SolidMesh3D >;
    } // namespace detail
} // namespace geode
