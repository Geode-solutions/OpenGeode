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

#include <geode/model/helpers/ray_tracing.hpp>

#include <geode/basic/pimpl_impl.hpp>

#include <geode/geometry/aabb.hpp>

#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/surface_mesh.hpp>
#include <geode/mesh/helpers/aabb_edged_curve_helpers.hpp>
#include <geode/mesh/helpers/aabb_surface_helpers.hpp>

#include <geode/model/mixin/core/block.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/core/brep.hpp>
#include <geode/model/representation/core/section.hpp>

namespace
{
    constexpr geode::index_t NUMBER_2D_DIRECTIONS = 9;
    const std::array< geode::Vector2D, NUMBER_2D_DIRECTIONS >& directions_2D()
    {
        static const std::array< geode::Vector2D, NUMBER_2D_DIRECTIONS >
            directions = { {
                geode::Vector2D{ { 1., 0. } },
                geode::Vector2D{ { 0., 1. } },
                geode::Vector2D{ { 0.1, 1. } },
                geode::Vector2D{ { 0.3, 1. } },
                geode::Vector2D{ { 0.5, 1. } },
                geode::Vector2D{ { 0., 0.1 } },
                geode::Vector2D{ { 0., 0.3 } },
                geode::Vector2D{ { 0., 0.5 } },
                geode::Vector2D{ { 0.425, 0.134 } },
            } };
        return directions;
    }

    constexpr geode::index_t NUMBER_3D_DIRECTIONS = 13;
    const std::array< geode::Vector3D, NUMBER_3D_DIRECTIONS >& directions_3D()
    {
        static const std::array< geode::Vector3D, NUMBER_3D_DIRECTIONS >
            directions = { {
                geode::Vector3D{ { 1., 0., 0. } },
                geode::Vector3D{ { 1., 0., 0.1 } },
                geode::Vector3D{ { 1., 0., 0.3 } },
                geode::Vector3D{ { 1., 0., 0.5 } },
                geode::Vector3D{ { 0., 1., 0. } },
                geode::Vector3D{ { 0.1, 1., 0. } },
                geode::Vector3D{ { 0.3, 1., 0. } },
                geode::Vector3D{ { 0.5, 1., 0. } },
                geode::Vector3D{ { 0., 0., 1. } },
                geode::Vector3D{ { 0., 0.1, 1. } },
                geode::Vector3D{ { 0., 0.3, 1. } },
                geode::Vector3D{ { 0., 0.5, 1. } },
                geode::Vector3D{ { 0.425, 0.134, 0.741 } },
            } };
        return directions;
    }

    /*!
     * Cheap test done before anything else on the mesh: most of the boundaries
     * of a component are not reached by a given ray.
     */
    template < geode::index_t dimension >
    bool can_intersect( const geode::Ray< dimension >& ray,
        const geode::AABBTree< dimension >& aabb )
    {
        return aabb.nb_bboxes() != 0
               && aabb.bounding_box().epsilon_intersects( ray );
    }

    std::vector< geode::RayTracing2D::EdgeDistance >
        find_intersections_with_boundaries( const geode::Ray2D& ray,
            const geode::EdgedCurve2D& curve,
            const geode::AABBTree2D& aabb )
    {
        geode::RayTracing2D ray_tracing{ curve, aabb.bounding_box(), ray };
        aabb.compute_ray_element_bbox_intersections( ray, ray_tracing );
        return ray_tracing.all_intersections();
    }

    std::vector< geode::RayTracing3D::PolygonDistance >
        find_intersections_with_boundaries( const geode::Ray3D& ray,
            const geode::SurfaceMesh3D& surface,
            const geode::AABBTree3D& aabb )
    {
        geode::RayTracing3D ray_tracing{ surface, aabb.bounding_box(), ray };
        aabb.compute_ray_element_bbox_intersections( ray, ray_tracing );
        return ray_tracing.all_intersections();
    }

    template < typename Mesh >
    std::optional< std::tuple< geode::index_t, bool > >
        count_real_intersections_with_boundaries(
            const geode::Ray< Mesh::dim >& ray,
            const Mesh& mesh,
            const geode::AABBTree< Mesh::dim >& aabb )
    {
        std::optional< std::tuple< geode::index_t, bool > > result{
            std::in_place, 0, false
        };
        auto& [nb_intersections, on_border] = result.value();
        const auto tracing =
            find_intersections_with_boundaries( ray, mesh, aabb );
        for( const auto& intersection : tracing )
        {
            if( std::fabs( intersection.distance ) <= geode::GLOBAL_EPSILON )
            {
                on_border = true;
                break;
            }
            if( intersection.position != geode::POSITION::inside )
            {
                return std::nullopt;
            }
            nb_intersections++;
        }
        return result;
    }
} // namespace

namespace geode
{
    class SectionRayTracing::Impl
    {
    public:
        explicit Impl( const Section& section ) : section_( section ) {}

        RayTracingResult is_point_inside_surface(
            const Point2D& point, const Surface2D& surface )
        {
            for( const auto& direction : ::directions_2D() )
            {
                const Ray2D ray{ direction, point };
                index_t nb_intersections{ 0 };
                bool could_determine{ true };
                for( const auto& line : section_.boundaries( surface ) )
                {
                    const auto& aabb = line_aabb( line );
                    if( !can_intersect( ray, aabb ) )
                    {
                        continue;
                    }
                    const auto result =
                        count_real_intersections_with_boundaries(
                            ray, line.mesh(), aabb );
                    if( !result )
                    {
                        could_determine = false;
                        break;
                    }
                    const auto [nb_current_intersections, on_border] =
                        result.value();
                    if( on_border )
                    {
                        return { RayTracingResult::POSITION::on_border };
                    }
                    nb_intersections += nb_current_intersections;
                }
                if( could_determine )
                {
                    return { ( nb_intersections % 2 == 1 )
                                 ? geode::RayTracingResult::POSITION::inside
                                 : geode::RayTracingResult::POSITION::outside };
                }
            }
            throw OpenGeodeModelException{ point,
                OpenGeodeException::TYPE::internal,
                "Cannot determine if the point is inside the surface 2D or not "
                "(ambiguous intersection with rays)." };
        }

        std::optional< uuid > surface_containing_point( const Point2D& point )
        {
            for( const auto& surface : section_.surfaces() )
            {
                if( is_point_inside_surface( point, surface ) )
                {
                    return surface.id();
                }
            }
            return std::nullopt;
        }

        void prepare( const Surface2D& surface )
        {
            for( const auto& line : section_.boundaries( surface ) )
            {
                line_aabb( line );
            }
        }

    private:
        const AABBTree2D& line_aabb( const Line2D& line )
        {
            if( aabb_trees_.contains( line.id() ) )
            {
                return aabb_trees_.at( line.id() );
            }
            return aabb_trees_
                .emplace( line.id(), create_aabb_tree( line.mesh() ) )
                .first->second;
        }

    private:
        const Section& section_;
        absl::flat_hash_map< uuid, AABBTree2D > aabb_trees_;
    };

    SectionRayTracing::SectionRayTracing( const Section& section )
        : impl_{ section }
    {
    }

    SectionRayTracing::~SectionRayTracing() = default;

    void SectionRayTracing::prepare( const Surface2D& surface )
    {
        impl_->prepare( surface );
    }

    RayTracingResult SectionRayTracing::is_point_inside_surface(
        const Point2D& point, const Surface2D& surface )
    {
        return impl_->is_point_inside_surface( point, surface );
    }

    std::optional< uuid > SectionRayTracing::surface_containing_point(
        const Point2D& point )
    {
        return impl_->surface_containing_point( point );
    }

    class BRepRayTracing::Impl
    {
    public:
        explicit Impl( const BRep& brep ) : brep_( brep ) {}

        BoundarySurfaceIntersections find_intersections_with_boundaries(
            const InfiniteLine3D& infinite_line, const Block3D& block )
        {
            BoundarySurfaceIntersections result;
            for( const auto& surface : brep_.boundaries( block ) )
            {
                const auto& aabb = surface_aabb( surface.id() );
                auto& intersections = result[surface.id()];
                if( aabb.nb_bboxes() == 0 )
                {
                    continue;
                }
                RayTracing3D ray_tracing{ surface.mesh(), aabb.bounding_box(),
                    infinite_line };
                aabb.compute_line_element_bbox_intersections(
                    infinite_line, ray_tracing );
                intersections = ray_tracing.all_intersections();
            }
            return result;
        }

        RayTracingResult is_point_inside_block(
            const Point3D& point, const Block3D& block )
        {
            for( const auto& direction : ::directions_3D() )
            {
                const Ray3D ray{ direction, point };
                index_t nb_intersections{ 0 };
                bool could_determine{ true };
                for( const auto& surface :
                    brep_.Relationships::boundaries( block.id() ) )
                {
                    const auto& aabb = surface_aabb( surface.id );
                    if( !can_intersect( ray, aabb ) )
                    {
                        continue;
                    }
                    const auto result =
                        count_real_intersections_with_boundaries(
                            ray, brep_.surface( surface.id ).mesh(), aabb );
                    if( !result )
                    {
                        could_determine = false;
                        break;
                    }
                    const auto [nb_current_intersections, on_border] =
                        result.value();
                    if( on_border )
                    {
                        return { RayTracingResult::POSITION::on_border };
                    }
                    nb_intersections += nb_current_intersections;
                }
                if( could_determine )
                {
                    return { ( nb_intersections % 2 == 1 )
                                 ? geode::RayTracingResult::POSITION::inside
                                 : geode::RayTracingResult::POSITION::outside };
                }
            }
            throw OpenGeodeModelException{ point,
                OpenGeodeException::TYPE::internal,
                "Cannot determine if the point is inside the block or not "
                "(ambiguous intersection with rays)." };
        }

        std::optional< uuid > block_containing_point( const Point3D& point )
        {
            for( const auto& block : brep_.blocks() )
            {
                if( is_point_inside_block( point, block ) )
                {
                    return block.id();
                }
            }
            return std::nullopt;
        }

        void prepare( const Block3D& block )
        {
            for( const auto& surface : brep_.boundaries( block ) )
            {
                surface_aabb( surface.id() );
            }
        }

    private:
        const AABBTree3D& surface_aabb( const uuid& surface_id )
        {
            const auto it = aabb_trees_.find( surface_id );
            if( it != aabb_trees_.end() )
            {
                return it->second;
            }
            return aabb_trees_
                .emplace( surface_id,
                    create_aabb_tree( brep_.surface( surface_id ).mesh() ) )
                .first->second;
        }

    private:
        const BRep& brep_;
        absl::flat_hash_map< uuid, AABBTree3D > aabb_trees_;
    };

    BRepRayTracing::BRepRayTracing( const BRep& brep ) : impl_{ brep } {}

    BRepRayTracing::~BRepRayTracing() = default;

    void BRepRayTracing::prepare( const Block3D& block )
    {
        impl_->prepare( block );
    }

    auto BRepRayTracing::find_intersections_with_boundaries(
        const InfiniteLine3D& infinite_line, const Block3D& block )
        -> BoundarySurfaceIntersections
    {
        return impl_->find_intersections_with_boundaries(
            infinite_line, block );
    }

    RayTracingResult BRepRayTracing::is_point_inside_block(
        const Point3D& point, const Block3D& block )
    {
        return impl_->is_point_inside_block( point, block );
    }

    std::optional< uuid > BRepRayTracing::block_containing_point(
        const Point3D& point )
    {
        return impl_->block_containing_point( point );
    }

    RayTracingResult is_point_inside_closed_surface( const Point3D& point,
        const SurfaceMesh3D& surface,
        const AABBTree3D& surface_aabb )
    {
        if( surface_aabb.nb_bboxes() == 0
            || !surface_aabb.bounding_box().contains( point ) )
        {
            return { RayTracingResult::POSITION::outside };
        }
        for( const auto& direction : ::directions_3D() )
        {
            const Ray3D ray{ direction, point };
            const auto result = count_real_intersections_with_boundaries(
                ray, surface, surface_aabb );
            if( !result )
            {
                continue;
            }
            const auto [nb_intersections, on_border] = result.value();
            if( on_border )
            {
                return { RayTracingResult::POSITION::on_border };
            }
            return { ( nb_intersections % 2 == 1 )
                         ? geode::RayTracingResult::POSITION::inside
                         : geode::RayTracingResult::POSITION::outside };
        }
        throw OpenGeodeModelException{ point,
            OpenGeodeException::TYPE::internal,
            "Cannot determine if the point is inside the closed surface 3D or "
            "not (ambiguous intersection with rays)." };
    }
} // namespace geode
