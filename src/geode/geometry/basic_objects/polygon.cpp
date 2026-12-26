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

#include <geode/geometry/basic_objects/polygon.hpp>

#include <limits>
#include <optional>

#include <mapbox/earcut.hpp>

#include <geode/basic/logger.hpp>

#include <absl/algorithm/container.h>

#include <geode/geometry/barycentric_coordinates.hpp>
#include <geode/geometry/basic_objects/infinite_line.hpp>
#include <geode/geometry/basic_objects/plane.hpp>
#include <geode/geometry/basic_objects/segment.hpp>
#include <geode/geometry/basic_objects/triangle.hpp>
#include <geode/geometry/bounding_box.hpp>
#include <geode/geometry/distance.hpp>
#include <geode/geometry/information.hpp>
#include <geode/geometry/sign.hpp>

namespace mapbox::util
{
    template < std::size_t coord, geode::index_t dimension >
    struct nth< coord, geode::Point< dimension > >
    {
        static auto get( const geode::Point< dimension >& point )
        {
            return point.value( coord );
        };
    };

    template < std::size_t coord, geode::index_t dimension >
    struct nth< coord, geode::RefPoint< dimension > >
    {
        static auto get( const geode::RefPoint< dimension >& point )
        {
            return point.get().value( coord );
        };
    };
} // namespace mapbox::util

namespace
{
    template < typename Polygons >
    std::vector< std::array< geode::index_t, 3 > > earcut_triangles(
        const Polygons& polygons )
    {
        const auto new_triangles = mapbox::earcut< geode::index_t >( polygons );
        const auto nb_new_triangles = new_triangles.size() / 3;
        std::vector< std::array< geode::index_t, 3 > > result;
        result.reserve( nb_new_triangles );
        for( const auto trgl : geode::Range{ nb_new_triangles } )
        {
            const auto cur_trgl = 3 * trgl;
            result.emplace_back( std::array{ new_triangles[cur_trgl],
                new_triangles[cur_trgl + 1], new_triangles[cur_trgl + 2] } );
        }
        return result;
    }

    template < typename PointType >
    std::vector< std::array< geode::index_t, 3 > > triangulate_polygon(
        const geode::GenericPolygon< PointType, 2 >& polygon )
    {
        return earcut_triangles( std::array< std::vector< PointType >, 1 >{
            { polygon.vertices() } } );
    }

    template < typename PointType >
    std::vector< std::array< geode::index_t, 3 > > triangulate_along_axis(
        const geode::GenericPolygon< PointType, 3 >& polygon,
        geode::local_index_t axis_to_remove )
    {
        const auto& vertices = polygon.vertices();
        std::array< absl::FixedArray< geode::Point2D >, 1 > polygons{
            absl::FixedArray< geode::Point2D >( vertices.size() )
        };
        for( const auto v : geode::LIndices{ vertices } )
        {
            const geode::Point3D& point = vertices[v];
            polygons[0][v] = point.project_point( axis_to_remove );
        }
        return earcut_triangles( polygons );
    }

    template < typename PointType >
    std::vector< std::array< geode::index_t, 3 > > triangulate_in_plane(
        const geode::GenericPolygon< PointType, 3 >& polygon,
        const geode::Vector3D& normal )
    {
        const auto& vertices = polygon.vertices();
        const auto first_axis =
            normal
                .cross( geode::Vector3D{
                    { normal.most_meaningful_axis() == 0 ? 0. : 1.,
                        normal.most_meaningful_axis() == 0 ? 1. : 0., 0. } } )
                .normalize();
        const auto second_axis = normal.cross( first_axis );
        const geode::Point3D& origin = vertices.front();
        std::array< absl::FixedArray< geode::Point2D >, 1 > polygons{
            absl::FixedArray< geode::Point2D >( vertices.size() )
        };
        for( const auto v : geode::LIndices{ vertices } )
        {
            const geode::Vector3D from_origin{ origin, vertices[v] };
            polygons[0][v] = geode::Point2D{ { from_origin.dot( first_axis ),
                from_origin.dot( second_axis ) } };
        }
        return earcut_triangles( polygons );
    }

    // Removing an axis keeps the coordinates exact: the axes are tried from
    // the most meaningful component of the normal while the projection of a
    // non planar polygon folds it (earcut then misses triangles). The
    // projection on the polygon plane is the last resort.
    template < typename PointType >
    std::vector< std::array< geode::index_t, 3 > > triangulate_polygon(
        const geode::GenericPolygon< PointType, 3 >& polygon )
    {
        const auto expected_nb_triangles = polygon.nb_vertices() - 2;
        const auto normal =
            polygon.normal().value_or( geode::Vector3D{ { 0, 0, 1 } } );
        std::array< geode::local_index_t, 3 > axes{ 0, 1, 2 };
        absl::c_stable_sort( axes, [&normal]( geode::local_index_t axis0,
                                       geode::local_index_t axis1 ) {
            return std::fabs( normal.value( axis0 ) )
                   > std::fabs( normal.value( axis1 ) );
        } );
        auto result = triangulate_along_axis( polygon, axes[0] );
        if( result.size() == expected_nb_triangles )
        {
            return result;
        }
        for( const auto axis : { axes[1], axes[2] } )
        {
            auto other = triangulate_along_axis( polygon, axis );
            if( other.size() == expected_nb_triangles )
            {
                return other;
            }
        }
        auto in_plane = triangulate_in_plane( polygon, normal );
        if( in_plane.size() == expected_nb_triangles )
        {
            return in_plane;
        }
        return result;
    }

    // Flips the triangulation if more triangles vote for the opposite
    // orientation than for the expected one. vote( triangle ) returns nullopt
    // for no vote, true for the expected orientation. Without any vote (or on
    // a tie), earcut order is kept.
    template < typename Vote >
    void reoriente_from_votes(
        std::vector< std::array< geode::index_t, 3 > >& triangles,
        const Vote& vote )
    {
        geode::index_t nb_same_orientation{ 0 };
        geode::index_t nb_opposite_orientation{ 0 };
        for( const auto& triangle : triangles )
        {
            const auto same_orientation = vote( triangle );
            if( !same_orientation )
            {
                continue;
            }
            if( same_orientation.value() )
            {
                nb_same_orientation++;
            }
            else
            {
                nb_opposite_orientation++;
            }
        }
        if( nb_opposite_orientation <= nb_same_orientation )
        {
            return;
        }
        for( auto& triangle : triangles )
        {
            std::swap( triangle[1], triangle[2] );
        }
    }

    template < typename PointType >
    void reoriente_triangulation(
        const geode::GenericPolygon< PointType, 2 >& polygon,
        std::vector< std::array< geode::index_t, 3 > >& triangles )
    {
        // Earcut orients its triangles regardless of the polygon orientation.
        // Degenerated triangles do not vote.
        const auto& vertices = polygon.vertices();
        const auto polygon_sign = geode::polygon_area_sign(
            geode::Polygon2D{ std::vector< geode::RefPoint2D >(
                vertices.begin(), vertices.end() ) } );
        if( polygon_sign == geode::SIGN::zero )
        {
            return;
        }
        reoriente_from_votes( triangles,
            [&vertices, polygon_sign](
                const std::array< geode::index_t, 3 >& triangle )
                -> std::optional< bool > {
                const geode::Triangle2D geometry{ vertices[triangle[0]],
                    vertices[triangle[1]], vertices[triangle[2]] };
                if( geometry.is_degenerated() )
                {
                    return std::nullopt;
                }
                return geode::triangle_area_sign( geometry ) == polygon_sign;
            } );
    }

    template < typename PointType >
    void reoriente_triangulation(
        const geode::GenericPolygon< PointType, 3 >& polygon,
        std::vector< std::array< geode::index_t, 3 > >& triangles )
    {
        const auto normal =
            polygon.normal().value_or( geode::Vector3D{ { 0, 0, 1 } } );
        // Triangles without a normal (collinear points) do not vote
        reoriente_from_votes( triangles,
            [&polygon, &normal](
                const std::array< geode::index_t, 3 >& triangle )
                -> std::optional< bool > {
                const auto& vertices = polygon.vertices();
                const auto triangle_normal =
                    geode::Triangle< 3 >{ vertices[triangle[0]],
                        vertices[triangle[1]], vertices[triangle[2]] }
                        .normal();
                if( !triangle_normal )
                {
                    return std::nullopt;
                }
                return triangle_normal->dot( normal ) > 0;
            } );
    }

    // The rounding of the cross products, proportional to the squared length,
    // tilts the plane by more than GLOBAL_EPSILON at the end of the polygon
    bool does_rounding_move_plane( double double_area2, double max_length2 )
    {
        const auto rounding =
            std::numeric_limits< double >::epsilon() * max_length2;
        return rounding * rounding * max_length2
               > geode::GLOBAL_EPSILON * geode::GLOBAL_EPSILON * double_area2;
    }

    // Twice the vector area of a long flat polygon. The vectors from the first
    // vertex to the others are nearly parallel: the rounding of their cross
    // products, proportional to the squared length, would tilt the normal along
    // the polygon. Each vector is split into its part along the length and the
    // remaining one, which is small: the former only contributes orthogonally
    // to the length.
    template < typename PointType >
    geode::Vector3D flat_polygon_double_area(
        const geode::GenericPolygon< PointType, 3 >& polygon )
    {
        const auto& vertices = polygon.vertices();
        const geode::Point3D& origin = vertices[0];
        geode::Vector3D length_direction;
        for( const geode::Point3D& vertex : vertices )
        {
            const geode::Vector3D from_origin{ origin, vertex };
            if( from_origin.length2() > length_direction.length2() )
            {
                length_direction = from_origin;
            }
        }
        length_direction = length_direction.normalize();
        geode::Vector3D across_sum;
        geode::Vector3D along_sum;
        double previous_abscissa{ 0 };
        geode::Vector3D previous;
        for( const geode::Point3D& vertex : vertices )
        {
            const geode::Vector3D from_origin{ origin, vertex };
            const auto abscissa = from_origin.dot( length_direction );
            const auto current = from_origin - length_direction * abscissa;
            across_sum += current * previous_abscissa - previous * abscissa;
            along_sum += previous.cross( current );
            previous_abscissa = abscissa;
            previous = current;
        }
        return length_direction.cross( across_sum ) + along_sum;
    }
} // namespace

namespace geode
{
    template < typename PointType, index_t dimension >
    GenericPolygon< PointType, dimension >::GenericPolygon(
        std::vector< PointType > vertices ) noexcept
        : vertices_{ std::move( vertices ) }
    {
    }

    template < typename PointType, index_t dimension >
    GenericPolygon< PointType, dimension >::GenericPolygon(
        const GenericPolygon< PointType, dimension >& ) noexcept = default;

    template < typename PointType, index_t dimension >
    GenericPolygon< PointType, dimension >&
        GenericPolygon< PointType, dimension >::operator=(
            const GenericPolygon< PointType, dimension >& ) noexcept = default;

    template < typename PointType, index_t dimension >
    GenericPolygon< PointType, dimension >::GenericPolygon(
        GenericPolygon< PointType, dimension >&& ) noexcept = default;

    template < typename PointType, index_t dimension >
    GenericPolygon< PointType, dimension >&
        GenericPolygon< PointType, dimension >::operator=(
            GenericPolygon< PointType, dimension >&& ) noexcept = default;

    template < typename PointType, index_t dimension >
    Point< dimension >
        GenericPolygon< PointType, dimension >::barycenter() const
    {
        Point< dimension > barycenter;
        for( const auto& point : vertices_ )
        {
            barycenter += point;
        }
        return barycenter / nb_vertices();
    }

    template < typename PointType, index_t dimension >
    template < index_t T >
    std::enable_if_t< T == 3, std::optional< Vector3D > >
        GenericPolygon< PointType, dimension >::normal() const
    {
        if( nb_vertices() < 3 )
        {
            return std::nullopt;
        }
        // Area-weighted sum of the fan triangle normals (twice the polygon
        // vector area), robust to concave polygons.
        const Point3D& point0 = vertices_[0];
        Vector3D previous{ point0, vertices_[1] };
        auto max_length2 = previous.length2();
        Vector3D normal;
        for( const auto v : Range{ 2, nb_vertices() } )
        {
            const Vector3D current{ point0, vertices_[v] };
            max_length2 = std::max( max_length2, current.length2() );
            normal += previous.cross( current );
            previous = current;
        }
        auto length2 = normal.length2();
        if( does_rounding_move_plane( length2, max_length2 ) )
        {
            normal = flat_polygon_double_area( *this );
            length2 = normal.length2();
        }
        // |normal| is twice the area: compare the corresponding height
        // against GLOBAL_EPSILON
        if( length2 <= GLOBAL_EPSILON * GLOBAL_EPSILON * max_length2 )
        {
            return std::nullopt;
        }
        return normal / std::sqrt( length2 );
    }

    template < typename PointType, index_t dimension >
    template < index_t T >
    std::enable_if_t< T == 3, std::optional< Plane > >
        GenericPolygon< PointType, dimension >::plane() const
    {
        if( const auto polygon_normal = this->normal() )
        {
            return std::optional< Plane >{ std::in_place,
                polygon_normal.value(), vertices_[0] };
        }
        return std::nullopt;
    }

    template < typename PointType, index_t dimension >
    template < index_t T >
    std::enable_if_t< T == 3, std::optional< OwnerPlane > >
        GenericPolygon< PointType, dimension >::owner_plane() const
    {
        if( const auto polygon_normal = this->normal() )
        {
            return std::optional< OwnerPlane >{ std::in_place,
                polygon_normal.value(), vertices_[0] };
        }
        return std::nullopt;
    }

    template < typename PointType, index_t dimension >
    void GenericPolygon< PointType, dimension >::set_point(
        index_t vertex, PointType point )
    {
        vertices_[vertex] = point;
    }

    template < typename PointType, index_t dimension >
    const std::vector< PointType >&
        GenericPolygon< PointType, dimension >::vertices() const
    {
        return vertices_;
    }

    template < typename PointType, index_t dimension >
    BoundingBox< dimension >
        GenericPolygon< PointType, dimension >::bounding_box() const
    {
        BoundingBox< dimension > bbox;
        for( const auto& point : vertices_ )
        {
            bbox.add_point( point );
        }
        return bbox;
    }

    template < typename PointType, index_t dimension >
    index_t GenericPolygon< PointType, dimension >::nb_vertices() const
    {
        return vertices_.size();
    }

    template < typename PointType, index_t dimension >
    std::vector< std::array< index_t, 3 > >
        GenericPolygon< PointType, dimension >::triangulate() const
    {
        auto result = triangulate_polygon( *this );
        reoriente_triangulation( *this, result );
        return result;
    }

    template < typename PointType, index_t dimension >
    double GenericPolygon< PointType, dimension >::minimum_height() const
    {
        const auto nb_vertices = vertices_.size();
        double max_length{ 0. };
        geode::index_t max_length_edge{ 0 };
        for( const auto e : geode::Range{ nb_vertices } )
        {
            const geode::Point< dimension >& point0 = vertices_[e];
            const geode::Point< dimension >& point1 =
                vertices_[e == nb_vertices - 1 ? 0 : e + 1];
            const auto cur_length =
                geode::point_point_distance( point0, point1 );
            if( cur_length > max_length )
            {
                max_length = cur_length;
                max_length_edge = e;
            }
        }
        if( max_length < GLOBAL_EPSILON )
        {
            return max_length;
        }
        const auto next =
            max_length_edge + 1 == nb_vertices ? 0 : max_length_edge + 1;
        const geode::InfiniteLine< dimension > line{
            geode::Segment< dimension >{
                vertices_[max_length_edge], vertices_[next] }
        };
        double max_distance{ 0. };
        for( const auto vertex : geode::Range{ nb_vertices } )
        {
            if( vertex == max_length_edge || vertex == next )
            {
                continue;
            }
            const geode::Point< dimension >& point = vertices_[vertex];
            max_distance = std::max(
                max_distance, geode::point_line_distance( point, line ) );
        }
        return max_distance;
    }

    template < typename PointType, index_t dimension >
    bool GenericPolygon< PointType, dimension >::is_degenerated() const
    {
        return minimum_height() < GLOBAL_EPSILON;
    }

    template < typename PointType, index_t dimension >
    std::string GenericPolygon< PointType, dimension >::string() const
    {
        std::string result{ "[" };
        for( const Point< dimension >& point : vertices_ )
        {
            absl::StrAppend( &result, point.string(), ", " );
        }
        result.pop_back();
        result.pop_back();
        result += "]";
        return result;
    }

    template < index_t dimension >
    OwnerPolygon< dimension >::OwnerPolygon(
        std::vector< Point< dimension > > vertices ) noexcept
        : Base{ std::move( vertices ) }
    {
    }
    template < index_t dimension >
    OwnerPolygon< dimension >::OwnerPolygon(
        const OwnerPolygon< dimension >& ) noexcept = default;
    template < index_t dimension >
    OwnerPolygon< dimension >& OwnerPolygon< dimension >::operator=(
        const OwnerPolygon< dimension >& ) noexcept = default;
    template < index_t dimension >
    OwnerPolygon< dimension >::OwnerPolygon(
        OwnerPolygon< dimension >&& ) noexcept = default;
    template < index_t dimension >
    OwnerPolygon< dimension >& OwnerPolygon< dimension >::operator=(
        OwnerPolygon< dimension >&& ) noexcept = default;

    template < index_t dimension >
    Polygon< dimension >::Polygon(
        std::vector< RefPoint< dimension > > vertices ) noexcept
        : Base{ std::move( vertices ) }
    {
    }
    template < index_t dimension >
    Polygon< dimension >::Polygon(
        const Polygon< dimension >& ) noexcept = default;
    template < index_t dimension >
    Polygon< dimension >& Polygon< dimension >::operator=(
        const Polygon< dimension >& ) noexcept = default;
    template < index_t dimension >
    Polygon< dimension >::Polygon( Polygon< dimension >&& ) noexcept = default;
    template < index_t dimension >
    Polygon< dimension >& Polygon< dimension >::operator=(
        Polygon< dimension >&& ) noexcept = default;

    template class opengeode_geometry_api GenericPolygon< Point< 2 >, 2 >;
    template class opengeode_geometry_api GenericPolygon< Point< 3 >, 3 >;
    template class opengeode_geometry_api GenericPolygon< RefPoint< 2 >, 2 >;
    template class opengeode_geometry_api GenericPolygon< RefPoint< 3 >, 3 >;
    template class opengeode_geometry_api OwnerPolygon< 2 >;
    template class opengeode_geometry_api OwnerPolygon< 3 >;
    template class opengeode_geometry_api Polygon< 2 >;
    template class opengeode_geometry_api Polygon< 3 >;

    template opengeode_geometry_api std::optional< Vector3D >
        GenericPolygon< Point< 3 >, 3 >::normal< 3 >() const;
    template opengeode_geometry_api std::optional< Plane >
        GenericPolygon< Point< 3 >, 3 >::plane< 3 >() const;
    template opengeode_geometry_api std::optional< OwnerPlane >
        GenericPolygon< Point< 3 >, 3 >::owner_plane< 3 >() const;

    template opengeode_geometry_api std::optional< Vector3D >
        GenericPolygon< RefPoint< 3 >, 3 >::normal< 3 >() const;
    template opengeode_geometry_api std::optional< Plane >
        GenericPolygon< RefPoint< 3 >, 3 >::plane< 3 >() const;
    template opengeode_geometry_api std::optional< OwnerPlane >
        GenericPolygon< RefPoint< 3 >, 3 >::owner_plane< 3 >() const;
} // namespace geode
