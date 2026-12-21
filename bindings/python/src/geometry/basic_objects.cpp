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

#include "../common.hpp"
#include "../doc.hpp"
#include "../docstrings.hpp"

#include <geode/basic/range.hpp>

#include <geode/geometry/basic_objects/circle.hpp>
#include <geode/geometry/basic_objects/cylinder.hpp>
#include <geode/geometry/basic_objects/infinite_line.hpp>
#include <geode/geometry/basic_objects/plane.hpp>
#include <geode/geometry/basic_objects/segment.hpp>
#include <geode/geometry/basic_objects/sphere.hpp>
#include <geode/geometry/basic_objects/tetrahedron.hpp>
#include <geode/geometry/basic_objects/triangle.hpp>
#include <geode/geometry/bounding_box.hpp>
#include <geode/geometry/information.hpp>
#include <geode/geometry/point.hpp>

namespace
{
    // RefPoint-based objects (Segment, Triangle...) only reference their
    // points: return copies so the Python points do not alias the object
    // storage (which may live in a mesh).
    template < typename Object >
    auto owned_vertices( const Object& object )
    {
        const auto& vertices = object.vertices();
        std::array< geode::Point< Object::dim >,
            std::tuple_size_v< std::decay_t< decltype( vertices ) > > >
            result;
        for( const auto vertex : geode::LIndices{ vertices } )
        {
            result[vertex] = vertices[vertex];
        }
        return result;
    }
} // namespace

#define PYTHON_SEGMENT( dimension )                                            \
    const auto segment##dimension =                                            \
        "Segment" + std::to_string( dimension ) + "D";                         \
    pybind11::class_< Segment##dimension##D >(                                 \
        module, segment##dimension.c_str(), DOC( geode, Segment ) )            \
        .def(                                                                  \
            "__repr__",                                                        \
            []( const Segment##dimension##D& object ) {                        \
                const auto& vertices = object.vertices();                      \
                return python_call_repr( "Segment" #dimension "D",             \
                    { python_repr( geode::Point< dimension >{ vertices[0] } ), \
                        python_repr(                                           \
                            geode::Point< dimension >{ vertices[1] } ) } );    \
            },                                                                 \
            "Return an unambiguous description of the segment: its type and "  \
            "its two end points" )                                             \
        .def( pybind11::init< const Point< dimension >&,                       \
                  const Point< dimension >& >(),                               \
            pybind11::keep_alive< 1, 2 >(), pybind11::keep_alive< 1, 3 >(),    \
            pybind11::arg( "point0" ), pybind11::arg( "point1" ),              \
            DOC( geode, Segment,                                               \
                Segment ) " The points are kept alive by the segment" )        \
        .def( "direction", &Segment##dimension##D::direction,                  \
            DOC( geode, GenericSegment,                                        \
                direction ) " Raise an error if the segment is too short" )    \
        .def( "barycenter", &Segment##dimension##D::barycenter,                \
            DOC( geode, GenericSegment, barycenter ) )                         \
        .def( "length", &Segment##dimension##D::length,                        \
            DOC( geode, GenericSegment, length ) )                             \
        .def( "vertices", &owned_vertices< Segment##dimension##D >,            \
            "Return copies of the two end points" )                            \
        .def( "bounding_box", &Segment##dimension##D::bounding_box,            \
            DOC( geode, GenericSegment, bounding_box ) )

#define PYTHON_INFINITE_LINE( dimension )                                      \
    const auto line##dimension =                                               \
        "InfiniteLine" + std::to_string( dimension ) + "D";                    \
    pybind11::class_< InfiniteLine##dimension##D >(                            \
        module, line##dimension.c_str(), DOC( geode, InfiniteLine ) )          \
        .def(                                                                  \
            "__repr__",                                                        \
            []( const InfiniteLine##dimension##D& object ) {                   \
                return python_call_repr( "InfiniteLine" #dimension "D",        \
                    { "direction=" + python_repr( object.direction() ),        \
                        "origin=" + python_repr( object.origin() ) } );        \
            },                                                                 \
            "Return an unambiguous description of the line: its type, its "    \
            "direction and its origin" )                                       \
        .def( pybind11::init< const Vector< dimension >&,                      \
                  const Point< dimension >& >(),                               \
            pybind11::keep_alive< 1, 3 >(), pybind11::arg( "direction" ),      \
            pybind11::arg( "origin" ),                                         \
            DOC( geode, InfiniteLine,                                          \
                InfiniteLine__direction_origin ) " The origin is kept alive "  \
                                                 "by the line" )               \
        .def( pybind11::init< const Segment< dimension >& >(),                 \
            pybind11::keep_alive< 1, 2 >(), pybind11::arg( "segment" ),        \
            DOC( geode, InfiniteLine,                                          \
                InfiniteLine__segment ) " The segment is kept alive by the "   \
                                        "line" )                               \
        .def( "origin", &InfiniteLine##dimension##D::origin,                   \
            DOC( geode, GenericLine, origin ) )                                \
        .def( "direction", &InfiniteLine##dimension##D::direction,             \
            DOC( geode, GenericLine, direction ) )

#define PYTHON_TRIANGLE( dimension )                                           \
    const auto triangle##dimension =                                           \
        "Triangle" + std::to_string( dimension ) + "D";                        \
    define_string_representation(                                              \
        pybind11::class_< Triangle##dimension##D >(                            \
            module, triangle##dimension.c_str(), DOC( geode, Triangle ) ),     \
        []( const Triangle##dimension##D& triangle ) {                         \
            const auto& vertices = triangle.vertices();                        \
            return python_call_repr( "Triangle" #dimension "D",                \
                { python_repr( geode::Point< dimension >{ vertices[0] } ),     \
                    python_repr( geode::Point< dimension >{ vertices[1] } ),   \
                    python_repr(                                               \
                        geode::Point< dimension >{ vertices[2] } ) } );        \
        } )                                                                    \
        .def( pybind11::init< const Point< dimension >&,                       \
                  const Point< dimension >&, const Point< dimension >& >(),    \
            pybind11::keep_alive< 1, 2 >(), pybind11::keep_alive< 1, 3 >(),    \
            pybind11::keep_alive< 1, 4 >(), pybind11::arg( "point0" ),         \
            pybind11::arg( "point1" ), pybind11::arg( "point2" ),              \
            DOC( geode, Triangle,                                              \
                Triangle ) " The points are kept alive by the triangle" )      \
        .def( "vertices", &owned_vertices< Triangle##dimension##D >,           \
            "Return copies of the three vertices" )                            \
        .def( "bounding_box", &Triangle##dimension##D::bounding_box,           \
            DOC( geode, GenericTriangle, bounding_box ) )                      \
        .def( "minimum_height", &Triangle##dimension##D::minimum_height,       \
            DOC( geode, GenericTriangle, minimum_height ) )                    \
        .def( "is_degenerated", &Triangle##dimension##D::is_degenerated,       \
            DOC( geode, GenericTriangle, is_degenerated ) )                    \
        .def( "longest_edge_index",                                            \
            &Triangle##dimension##D::longest_edge_index,                       \
            DOC( geode, GenericTriangle, longest_edge_index ) )                \
        .def( "smallest_edge_index",                                           \
            &Triangle##dimension##D::smallest_edge_index,                      \
            DOC( geode, GenericTriangle, smallest_edge_index ) )               \
        .def( "barycenter", &Triangle##dimension##D::barycenter,               \
            DOC( geode, GenericTriangle, barycenter ) )

#define PYTHON_SPHERE( dimension )                                             \
    const auto sphere##dimension =                                             \
        "Sphere" + std::to_string( dimension ) + "D";                          \
    pybind11::class_< Sphere##dimension##D >(                                  \
        module, sphere##dimension.c_str(), DOC( geode, Sphere ) )              \
        .def(                                                                  \
            "__repr__",                                                        \
            []( const Sphere##dimension##D& object ) {                         \
                return python_call_repr( "Sphere" #dimension "D",              \
                    { "origin=" + python_repr( object.origin() ),              \
                        "radius=" + python_repr( object.radius() ) } );        \
            },                                                                 \
            "Return an unambiguous description of the sphere: its type, its "  \
            "center and its radius" )                                          \
        .def( pybind11::init< const Point< dimension >&, double >(),           \
            pybind11::keep_alive< 1, 2 >(), pybind11::arg( "origin" ),         \
            pybind11::arg( "radius" ),                                         \
            DOC( geode, Sphere,                                                \
                Sphere ) " The center is kept alive by the sphere" )           \
        .def( "origin", &Sphere##dimension##D::origin,                         \
            DOC( geode, GenericSphere, origin ) )                              \
        .def( "radius", &Sphere##dimension##D::radius,                         \
            DOC( geode, GenericSphere, radius ) )                              \
        .def( "bounding_box", &Sphere##dimension##D::bounding_box,             \
            DOC( geode, GenericSphere, bounding_box ) )

#define PYTHON_RAY( dimension )                                                \
    const auto ray##dimension = "Ray" + std::to_string( dimension ) + "D";     \
    pybind11::class_< Ray##dimension##D >(                                     \
        module, ray##dimension.c_str(), DOC( geode, Ray ) )                    \
        .def(                                                                  \
            "__repr__",                                                        \
            []( const Ray##dimension##D& object ) {                            \
                return python_call_repr( "Ray" #dimension "D",                 \
                    { "direction=" + python_repr( object.direction() ),        \
                        "origin=" + python_repr( object.origin() ) } );        \
            },                                                                 \
            "Return an unambiguous description of the ray: its type, its "     \
            "direction and its origin" )                                       \
        .def( pybind11::init< const Vector< dimension >&,                      \
                  const Point< dimension >& >(),                               \
            pybind11::keep_alive< 1, 3 >(), pybind11::arg( "direction" ),      \
            pybind11::arg( "origin" ),                                         \
            DOC( geode, Ray, Ray__direction_origin ) " The origin is kept "    \
                                                     "alive by the ray" )      \
        .def( pybind11::init< const Segment< dimension >& >(),                 \
            pybind11::keep_alive< 1, 2 >(), pybind11::arg( "segment" ),        \
            DOC( geode, Ray,                                                   \
                Ray__segment ) " The segment is kept alive by the ray" )       \
        .def( "origin", &Ray##dimension##D::origin,                            \
            DOC( geode, GenericLine, origin ) )                                \
        .def( "direction", &Ray##dimension##D::direction,                      \
            DOC( geode, GenericLine, direction ) )

#define PYTHON_BOUNDING_BOX_AND_BASIC_OBJECTS( dimension )                     \
    const auto bbox##dimension =                                               \
        "BoundingBox" + std::to_string( dimension ) + "D";                     \
    auto pybbox##dimension =                                                   \
        module.attr( bbox##dimension.c_str() )                                 \
            .cast< pybind11::class_< BoundingBox##dimension##D > >();          \
    pybbox##dimension.def( "intersects_ray",                                   \
        static_cast< bool ( BoundingBox##dimension##D::* )(                    \
            const Ray< dimension >& ) const >(                                 \
            &BoundingBox##dimension##D::intersects ),                          \
        pybind11::arg( "ray" ), DOC( geode, BoundingBox, intersects__ray ) );  \
    pybbox##dimension.def( "intersects_infinite_line",                         \
        static_cast< bool ( BoundingBox##dimension##D::* )(                    \
            const InfiniteLine< dimension >& ) const >(                        \
            &BoundingBox##dimension##D::intersects ),                          \
        pybind11::arg( "line" ),                                               \
        DOC( geode, BoundingBox, intersects__line ) );                         \
    pybbox##dimension.def( "intersects_segment",                               \
        static_cast< bool ( BoundingBox##dimension##D::* )(                    \
            const Segment< dimension >& ) const >(                             \
            &BoundingBox##dimension##D::intersects ),                          \
        pybind11::arg( "segment" ),                                            \
        DOC( geode, BoundingBox, intersects__segment ) )

namespace geode
{
    void define_basic_objects( pybind11::module& module )
    {
        pybind11::class_< Plane >( module, "Plane", DOC( geode, Plane ) )
            .def(
                "__repr__",
                []( const Plane& object ) {
                    return python_call_repr( "Plane",
                        { "normal=" + python_repr( object.normal() ),
                            "origin=" + python_repr( object.origin() ) } );
                },
                "Return an unambiguous description of the plane: its type, its "
                "normal and its origin" )
            .def( pybind11::init< const Vector3D&, const Point3D& >(),
                pybind11::keep_alive< 1, 3 >(), pybind11::arg( "normal" ),
                pybind11::arg( "origin" ),
                DOC( geode, Plane,
                    Plane ) " The point is kept alive by the plane" )
            .def( "plane_constant", &Plane::plane_constant,
                DOC( geode, GenericPlane, plane_constant ) )
            .def( "origin", &Plane::origin, DOC( geode, GenericPlane, origin ) )
            .def(
                "normal", &Plane::normal, DOC( geode, GenericPlane, normal ) );

        pybind11::class_< Tetrahedron >(
            module, "Tetrahedron", DOC( geode, Tetrahedron ) )
            .def(
                "__repr__",
                []( const Tetrahedron& object ) {
                    const auto& vertices = object.vertices();
                    return python_call_repr( "Tetrahedron",
                        { python_repr( Point3D{ vertices[0] } ),
                            python_repr( Point3D{ vertices[1] } ),
                            python_repr( Point3D{ vertices[2] } ),
                            python_repr( Point3D{ vertices[3] } ) } );
                },
                "Return an unambiguous description of the tetrahedron: its "
                "type and its four vertices" )
            .def( pybind11::init< const Point3D&, const Point3D&,
                      const Point3D&, const Point3D& >(),
                pybind11::keep_alive< 1, 2 >(), pybind11::keep_alive< 1, 3 >(),
                pybind11::keep_alive< 1, 4 >(), pybind11::keep_alive< 1, 5 >(),
                pybind11::arg( "point0" ), pybind11::arg( "point1" ),
                pybind11::arg( "point2" ), pybind11::arg( "point3" ),
                DOC( geode, Tetrahedron,
                    Tetrahedron ) " The points are kept alive by the "
                                  "tetrahedron" )
            .def( "vertices", &owned_vertices< Tetrahedron >,
                "Return copies of the four vertices" )
            .def( "bounding_box", &Tetrahedron::bounding_box,
                DOC( geode, GenericTetrahedron, bounding_box ) );

        pybind11::class_< Circle >( module, "Circle", DOC( geode, Circle ) )
            .def(
                "__repr__",
                []( const Circle& object ) {
                    return python_call_repr( "Circle",
                        { "plane=" + python_repr( object.plane() ),
                            "radius=" + python_repr( object.radius() ) } );
                },
                "Return an unambiguous description of the circle: its type, "
                "its supporting plane and its radius" )
            .def( pybind11::init< const Plane&, double >(),
                pybind11::keep_alive< 1, 2 >(), pybind11::arg( "plane" ),
                pybind11::arg( "radius" ),
                DOC( geode, Circle,
                    Circle ) " The plane is kept alive by the circle" )
            .def( "plane", &Circle::plane, pybind11::keep_alive< 0, 1 >(),
                DOC( geode, GenericCircle, plane ) )
            .def(
                "radius", &Circle::radius, DOC( geode, GenericCircle, radius ) )
            .def( "bounding_box", &Circle::bounding_box,
                DOC( geode, GenericCircle, bounding_box ) );

        pybind11::native_enum< SIDE >(
            module, "Side", "enum.Enum", DOC( geode, SIDE ) )
            .value( "positive", SIDE::positive )
            .value( "negative", SIDE::negative )
            .value( "zero", SIDE::zero )
            .finalize();

        pybind11::native_enum< POSITION >(
            module, "Position", "enum.Enum", DOC( geode, POSITION ) )
            .value( "outside", POSITION::outside )
            .value( "inside", POSITION::inside )
            .value( "vertex0", POSITION::vertex0 )
            .value( "vertex1", POSITION::vertex1 )
            .value( "vertex2", POSITION::vertex2 )
            .value( "vertex3", POSITION::vertex3 )
            .value( "edge0", POSITION::edge0 )
            .value( "edge1", POSITION::edge1 )
            .value( "edge2", POSITION::edge2 )
            .value( "edge01", POSITION::edge01 )
            .value( "edge02", POSITION::edge02 )
            .value( "edge03", POSITION::edge03 )
            .value( "edge12", POSITION::edge12 )
            .value( "edge13", POSITION::edge13 )
            .value( "edge23", POSITION::edge23 )
            .value( "facet0", POSITION::facet0 )
            .value( "facet1", POSITION::facet1 )
            .value( "facet2", POSITION::facet2 )
            .value( "facet3", POSITION::facet3 )
            .value( "parallel", POSITION::parallel )
            .finalize();

        PYTHON_SEGMENT( 1 );
        PYTHON_SEGMENT( 2 );
        PYTHON_SEGMENT( 3 );
        PYTHON_INFINITE_LINE( 2 );
        PYTHON_INFINITE_LINE( 3 );
        PYTHON_SPHERE( 2 );
        PYTHON_SPHERE( 3 );
        PYTHON_RAY( 2 );
        PYTHON_RAY( 3 );
        PYTHON_TRIANGLE( 2 );
        PYTHON_TRIANGLE( 3 )
            .def( "normal",
                static_cast< std::optional< Vector3D > ( Triangle< 3 >::* )()
                        const >( &Triangle3D::normal ),
                DOC( geode, GenericTriangle, normal ) )
            .def( "plane",
                static_cast< std::optional< Plane > ( Triangle< 3 >::* )()
                        const >( &Triangle3D::plane ),
                pybind11::keep_alive< 0, 1 >(),
                DOC( geode, GenericTriangle, plane ) );

        pybind11::class_< Cylinder >(
            module, "Cylinder", DOC( geode, Cylinder ) )
            .def(
                "__repr__",
                []( const Cylinder& object ) {
                    return python_call_repr( "Cylinder",
                        { "axis=" + python_repr( object.axis() ),
                            "radius=" + python_repr( object.radius() ) } );
                },
                "Return an unambiguous description of the cylinder: its type, "
                "its axis and its radius" )
            .def( pybind11::init< Segment3D, double >(),
                pybind11::keep_alive< 1, 2 >(), pybind11::arg( "axis" ),
                pybind11::arg( "radius" ),
                DOC( geode, Cylinder,
                    Cylinder ) " The axis is kept alive by the cylinder" )
            .def( "axis", &Cylinder::axis, pybind11::keep_alive< 0, 1 >(),
                DOC( geode, Cylinder, axis ) )
            .def( "radius", &Cylinder::radius, DOC( geode, Cylinder, radius ) );
        PYTHON_BOUNDING_BOX_AND_BASIC_OBJECTS( 2 );
        PYTHON_BOUNDING_BOX_AND_BASIC_OBJECTS( 3 );
    }
} // namespace geode
