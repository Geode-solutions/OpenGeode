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

#pragma once

#include <typeinfo>

#include <pybind11/pybind11.h>

#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/graph.hpp>
#include <geode/mesh/core/hybrid_solid.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/core/polygonal_surface.hpp>
#include <geode/mesh/core/polyhedral_solid.hpp>
#include <geode/mesh/core/regular_grid_solid.hpp>
#include <geode/mesh/core/regular_grid_surface.hpp>
#include <geode/mesh/core/solid_mesh.hpp>
#include <geode/mesh/core/surface_mesh.hpp>
#include <geode/mesh/core/tetrahedral_solid.hpp>
#include <geode/mesh/core/triangulated_surface.hpp>
#include <geode/mesh/core/vertex_set.hpp>

// pybind11 gives a returned base pointer its dynamic type only when that exact
// type is bound. The dynamic types of the meshes are the unbound
// implementations (OpenGeodeTetrahedralSolid3D, ...): these hooks return the
// most derived bound interface instead (TetrahedralSolid3D, ...).
// Every translation unit casting these types must see these specializations:
// include this header through common.hpp.

namespace geode::detail
{
    template < typename Derived, typename Base >
    bool try_downcast_to_bound(
        const Base* src, const std::type_info*& type, const void*& result )
    {
        const auto* derived = dynamic_cast< const Derived* >( src );
        if( derived == nullptr )
        {
            return false;
        }
        type = &typeid( Derived );
        result = derived;
        return true;
    }

    /*!
     * Body of a pybind11::polymorphic_type_hook< Base >: keep the dynamic
     * type of src if it is bound (e.g. a deeper class bound by a downstream
     * module), otherwise return the first of Derived (ordered most derived
     * first) that src is, otherwise use the default pybind11 behavior.
     */
    template < typename Base, typename... Derived >
    struct PolymorphicDowncastHook
    {
        static const void* get( const Base* src, const std::type_info*& type )
        {
            using DefaultHook = pybind11::polymorphic_type_hook_base< Base >;
            if( src == nullptr
                || pybind11::detail::get_type_info( typeid( *src ) ) )
            {
                return DefaultHook::get( src, type );
            }
            const void* result{ nullptr };
            if( ( try_downcast_to_bound< Derived >( src, type, result )
                    || ... ) )
            {
                return result;
            }
            return DefaultHook::get( src, type );
        }
    };
} // namespace geode::detail

namespace pybind11
{
    template <>
    struct polymorphic_type_hook< geode::SolidMesh3D >
        : geode::detail::PolymorphicDowncastHook< geode::SolidMesh3D,
              geode::TetrahedralSolid3D,
              geode::PolyhedralSolid3D,
              geode::HybridSolid3D,
              geode::RegularGrid3D >
    {
    };
    template <>
    struct polymorphic_type_hook< geode::SurfaceMesh2D >
        : geode::detail::PolymorphicDowncastHook< geode::SurfaceMesh2D,
              geode::TriangulatedSurface2D,
              geode::PolygonalSurface2D,
              geode::RegularGrid2D >
    {
    };
    template <>
    struct polymorphic_type_hook< geode::SurfaceMesh3D >
        : geode::detail::PolymorphicDowncastHook< geode::SurfaceMesh3D,
              geode::TriangulatedSurface3D,
              geode::PolygonalSurface3D >
    {
    };
    template <>
    struct polymorphic_type_hook< geode::Graph >
        : geode::detail::PolymorphicDowncastHook< geode::Graph,
              geode::EdgedCurve1D,
              geode::EdgedCurve2D,
              geode::EdgedCurve3D >
    {
    };
    template <>
    struct polymorphic_type_hook< geode::VertexSet >
        : geode::detail::PolymorphicDowncastHook< geode::VertexSet,
              geode::TetrahedralSolid3D,
              geode::PolyhedralSolid3D,
              geode::HybridSolid3D,
              geode::RegularGrid3D,
              geode::TriangulatedSurface2D,
              geode::PolygonalSurface2D,
              geode::RegularGrid2D,
              geode::TriangulatedSurface3D,
              geode::PolygonalSurface3D,
              geode::EdgedCurve1D,
              geode::EdgedCurve2D,
              geode::EdgedCurve3D,
              geode::PointSet1D,
              geode::PointSet2D,
              geode::PointSet3D,
              geode::SolidMesh3D,
              geode::SurfaceMesh2D,
              geode::SurfaceMesh3D,
              geode::Graph >
    {
    };
} // namespace pybind11
