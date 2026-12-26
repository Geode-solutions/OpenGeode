# Copyright (c) 2019 - 2026 Geode-solutions
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

add_geode_library(
    NAME geometry
    FOLDER "geode/geometry"
    SOURCES
        "aabb.cpp"
        "angle.cpp"
        "barycentric_coordinates.cpp"
        "basic_objects/circle.cpp"
        "basic_objects/cylinder.cpp"
        "basic_objects/ellipse.cpp"
        "basic_objects/infinite_line.cpp"
        "basic_objects/plane.cpp"
        "basic_objects/polygon.cpp"
        "basic_objects/segment.cpp"
        "basic_objects/sphere.cpp"
        "basic_objects/tetrahedron.cpp"
        "basic_objects/triangle.cpp"
        "bitsery_input.cpp"
        "bitsery_output.cpp"
        "bounding_box.cpp"
        "common.cpp"
        "coordinate_system.cpp"
        "distance.cpp"
        "dynamic_nn_search.cpp"
        "frame.cpp"
        "frame_transform.cpp"
        "information.cpp"
        "intersection.cpp"
        "intersection_detection.cpp"
        "is_point_inside.cpp"
        "mensuration.cpp"
        "nn_search.cpp"
        "normal_frame_transform.cpp"
        "octree.cpp"
        "perpendicular.cpp"
        "points_sort.cpp"
        "position.cpp"
        "detail/predicates.cpp"
        "point.cpp"
        "projection.cpp"
        "quality.cpp"
        "radial_sort.cpp"
        "rotation.cpp"
        "sign.cpp"
        "square_matrix.cpp"
    PUBLIC_HEADERS
        "aabb.hpp"
        "angle.hpp"
        "barycentric_coordinates.hpp"
        "basic_objects/circle.hpp"
        "basic_objects/cylinder.hpp"
        "basic_objects/ellipse.hpp"
        "basic_objects/infinite_line.hpp"
        "basic_objects/plane.hpp"
        "basic_objects/polygon.hpp"
        "basic_objects/segment.hpp"
        "basic_objects/sphere.hpp"
        "basic_objects/tetrahedron.hpp"
        "basic_objects/triangle.hpp"
        "bitsery_archive.hpp"
        "bounding_box.hpp"
        "common.hpp"
        "coordinate_system.hpp"
        "distance.hpp"
        "dynamic_nn_search.hpp"
        "frame.hpp"
        "frame_transform.hpp"
        "information.hpp"
        "intersection.hpp"
        "intersection_detection.hpp"
        "is_point_inside.hpp"
        "mensuration.hpp"
        "nn_search.hpp"
        "normal_frame_transform.hpp"
        "octree.hpp"
        "perpendicular.hpp"
        "point.hpp"
        "points_sort.hpp"
        "position.hpp"
        "projection.hpp"
        "quality.hpp"
        "radial_sort.hpp"
        "rotation.hpp"
        "sign.hpp"
        "vector.hpp"
        "square_matrix.hpp"
    ADVANCED_HEADERS
        "detail/aabb_impl.hpp"
        "detail/bitsery_archive.hpp"
        "detail/finite_points.hpp"
        "detail/predicates.hpp"
    INTERNAL_HEADERS
        "internal/intersection_from_sides.hpp"
        "internal/position_from_sides.hpp"
        "internal/triangle_frame.hpp"
    SKIP_UNITY
        "detail/predicates.cpp"
        "position.cpp"
    PUBLIC_DEPENDENCIES
        Bitsery::bitsery
        Threads::Threads
        ${PROJECT_NAME}::basic
    PRIVATE_DEPENDENCIES
        Async++
        earcut_hpp::earcut_hpp
        nanoflann::nanoflann
)

# Exact predicates rely on exact floating-point rounding of each operation:
# forbid contraction of a*b+c into fused multiply-add instructions.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set_source_files_properties(
        "${PROJECT_SOURCE_DIR}/src/geode/geometry/detail/predicates.cpp"
        PROPERTIES
            COMPILE_OPTIONS "-ffp-contract=off"
    )
endif()
