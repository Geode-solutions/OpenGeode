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
#include <pybind11/iostream.h>

#include <geode/geometry/common.hpp>

namespace geode
{
    void define_angle( pybind11::module& );
    void define_barycentric( pybind11::module& );
    void define_basic_objects( pybind11::module& );
    void define_bounding_box( pybind11::module& );
    void define_distance( pybind11::module& );
    void define_intersection( pybind11::module& );
    void define_intersection_detection( pybind11::module& );
    void define_mensuration( pybind11::module& );
    void define_nn_search( pybind11::module& );
    void define_octree( pybind11::module& );
    void define_perpendicular( pybind11::module& );
    void define_point( pybind11::module& );
    void define_points_sort( pybind11::module& );
    void define_position( pybind11::module& );
    void define_projection( pybind11::module& );
    void define_quality( pybind11::module& );
    void define_rotation( pybind11::module& );
    void define_sign( pybind11::module& );
    void define_vector( pybind11::module& );
    void define_vector_attributes( pybind11::module& );
    void define_frame( pybind11::module& );
    void define_coordinate_system( pybind11::module& module );
} // namespace geode

PYBIND11_MODULE( opengeode_py_geometry, module )
{
    // Octree returns the AttributeManager of opengeode_py_basic
    geode::import_binding_dependency( module, "opengeode_py_basic" );
    pybind11::add_ostream_redirect( module );
    module.doc() =
        "Geometry of OpenGeode: Point, Vector, Frame, CoordinateSystem, Angle, "
        "BoundingBox, basic objects (Segment, Triangle, Tetrahedron, Plane, "
        "Sphere, Circle, Cylinder, InfiniteLine, Ray), nearest neighbor "
        "search (NNSearch), adaptive octree (Octree) and the geometric "
        "predicates and computations "
        "on them (distance, projection, intersection, position, sign, "
        "mensuration, quality, barycentric coordinates). Functions and "
        "classes depending on the dimension end with 2D or 3D";
    geode::define_library< geode::OpenGeodeGeometryLibrary >( module,
        "OpenGeodeGeometryLibrary",
        "Initialization of the OpenGeode geometry library",
        "Initialize the library: must be called once before using it" );
    geode::define_point( module );
    geode::define_vector( module );
    geode::define_vector_attributes( module );
    geode::define_frame( module );
    geode::define_angle( module );
    geode::define_bounding_box( module );
    geode::define_basic_objects( module );
    geode::define_barycentric( module );
    geode::define_distance( module );
    geode::define_intersection( module );
    geode::define_intersection_detection( module );
    geode::define_mensuration( module );
    geode::define_nn_search( module );
    geode::define_octree( module );
    geode::define_perpendicular( module );
    geode::define_points_sort( module );
    geode::define_position( module );
    geode::define_projection( module );
    geode::define_quality( module );
    geode::define_rotation( module );
    geode::define_sign( module );
    geode::define_coordinate_system( module );

    geode::document_missing_constructors( module );
}