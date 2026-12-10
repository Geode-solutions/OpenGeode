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

#include <geode/model/helpers/component_mesh_point3d.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/core/coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/core/surface_mesh.hpp>

#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/surface.hpp>

namespace
{
    template < typename Mesh >
    [[nodiscard]] geode::Point3D mesh_vertex_point3d(
        const Mesh& mesh, geode::index_t vertex )
    {
        geode::OpenGeodeModelException::check_exception(
            vertex < mesh.nb_vertices(), nullptr,
            geode::OpenGeodeException::TYPE::data,
            "[component_mesh_vertex_point3d] Vertex ", vertex,
            " is out of range [0, ", mesh.nb_vertices(), ")" );
        const auto& crs_manager = mesh.coordinate_reference_system_manager3D();
        geode::OpenGeodeModelException::check_exception(
            !crs_manager.active_coordinate_reference_system_name().empty(),
            nullptr, geode::OpenGeodeException::TYPE::data,
            "[component_mesh_vertex_point3d] The component mesh has no active "
            "3D CRS" );
        return crs_manager.active_coordinate_reference_system().point( vertex );
    }
} // namespace

namespace geode
{
    Point3D component_mesh_vertex_point3d(
        const Corner1D& corner, index_t vertex )
    {
        return mesh_vertex_point3d( corner.mesh(), vertex );
    }

    Point3D component_mesh_vertex_point3d( const Line1D& line, index_t vertex )
    {
        return mesh_vertex_point3d( line.mesh(), vertex );
    }

    Point3D component_mesh_vertex_point3d(
        const Corner2D& corner, index_t vertex )
    {
        return mesh_vertex_point3d( corner.mesh(), vertex );
    }

    Point3D component_mesh_vertex_point3d( const Line2D& line, index_t vertex )
    {
        return mesh_vertex_point3d( line.mesh(), vertex );
    }

    Point3D component_mesh_vertex_point3d(
        const Surface2D& surface, index_t vertex )
    {
        return mesh_vertex_point3d( surface.mesh(), vertex );
    }
} // namespace geode
