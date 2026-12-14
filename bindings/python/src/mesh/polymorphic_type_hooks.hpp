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

#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/builder/graph_builder.hpp>
#include <geode/mesh/builder/hybrid_solid_builder.hpp>
#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/builder/polygonal_surface_builder.hpp>
#include <geode/mesh/builder/polyhedral_solid_builder.hpp>
#include <geode/mesh/builder/regular_grid_solid_builder.hpp>
#include <geode/mesh/builder/regular_grid_surface_builder.hpp>
#include <geode/mesh/builder/solid_mesh_builder.hpp>
#include <geode/mesh/builder/surface_mesh_builder.hpp>
#include <geode/mesh/builder/tetrahedral_solid_builder.hpp>
#include <geode/mesh/builder/triangulated_surface_builder.hpp>
#include <geode/mesh/builder/vertex_set_builder.hpp>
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
// most derived bound interface instead (TetrahedralSolid3D, ...), and the
// same for their builders (TetrahedralSolidBuilder3D, ...).
// Every translation unit casting these types must see these specializations:
// include this header through common.hpp.

namespace geode::detail
{
    template < bool SameAddressOnly, typename Derived, typename Base >
    bool try_downcast_to_bound(
        const Base* src, const std::type_info*& type, const void*& result )
    {
        const auto* derived = dynamic_cast< const Derived* >( src );
        if( derived == nullptr )
        {
            return false;
        }
        if constexpr( SameAddressOnly )
        {
            if( static_cast< const void* >( derived )
                != static_cast< const void* >( src ) )
            {
                return false;
            }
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
     * With SameAddressOnly, a Derived whose subobject is not at the address
     * of src is skipped.
     */
    template < bool SameAddressOnly, typename Base, typename... Derived >
    struct DowncastHookImplementation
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
            if( ( try_downcast_to_bound< SameAddressOnly, Derived >(
                      src, type, result )
                    || ... ) )
            {
                return result;
            }
            return DefaultHook::get( src, type );
        }
    };

    /*!
     * Hook of the classes bound with pybind11::smart_holder (meshes): any
     * pointer adjustment is supported.
     */
    template < typename Base, typename... Derived >
    struct PolymorphicDowncastHook
        : DowncastHookImplementation< false, Base, Derived... >
    {
    };

    /*!
     * Hook of the classes bound with the default std::unique_ptr holder
     * (builders): pybind11 moves a returned std::unique_ptr< Base > into the
     * holder of the Derived class unchanged, which is only valid if the Base
     * subobject is at the address of the Derived object. Any other Derived is
     * skipped: the builder is then returned as a less derived type.
     */
    template < typename Base, typename... Derived >
    struct UniquePtrDowncastHook
        : DowncastHookImplementation< true, Base, Derived... >
    {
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

    template <>
    struct polymorphic_type_hook< geode::SolidMeshBuilder3D >
        : geode::detail::UniquePtrDowncastHook< geode::SolidMeshBuilder3D,
              geode::TetrahedralSolidBuilder3D,
              geode::PolyhedralSolidBuilder3D,
              geode::HybridSolidBuilder3D,
              geode::RegularGridBuilder3D >
    {
    };
    template <>
    struct polymorphic_type_hook< geode::SurfaceMeshBuilder2D >
        : geode::detail::UniquePtrDowncastHook< geode::SurfaceMeshBuilder2D,
              geode::TriangulatedSurfaceBuilder2D,
              geode::PolygonalSurfaceBuilder2D,
              geode::RegularGridBuilder2D >
    {
    };
    template <>
    struct polymorphic_type_hook< geode::SurfaceMeshBuilder3D >
        : geode::detail::UniquePtrDowncastHook< geode::SurfaceMeshBuilder3D,
              geode::TriangulatedSurfaceBuilder3D,
              geode::PolygonalSurfaceBuilder3D >
    {
    };
    template <>
    struct polymorphic_type_hook< geode::GraphBuilder >
        : geode::detail::UniquePtrDowncastHook< geode::GraphBuilder,
              geode::EdgedCurveBuilder1D,
              geode::EdgedCurveBuilder2D,
              geode::EdgedCurveBuilder3D >
    {
    };
    template <>
    struct polymorphic_type_hook< geode::VertexSetBuilder >
        : geode::detail::UniquePtrDowncastHook< geode::VertexSetBuilder,
              geode::TetrahedralSolidBuilder3D,
              geode::PolyhedralSolidBuilder3D,
              geode::HybridSolidBuilder3D,
              geode::RegularGridBuilder3D,
              geode::TriangulatedSurfaceBuilder2D,
              geode::PolygonalSurfaceBuilder2D,
              geode::RegularGridBuilder2D,
              geode::TriangulatedSurfaceBuilder3D,
              geode::PolygonalSurfaceBuilder3D,
              geode::EdgedCurveBuilder1D,
              geode::EdgedCurveBuilder2D,
              geode::EdgedCurveBuilder3D,
              geode::PointSetBuilder1D,
              geode::PointSetBuilder2D,
              geode::PointSetBuilder3D,
              geode::SolidMeshBuilder3D,
              geode::SurfaceMeshBuilder2D,
              geode::SurfaceMeshBuilder3D,
              geode::GraphBuilder >
    {
    };
} // namespace pybind11
