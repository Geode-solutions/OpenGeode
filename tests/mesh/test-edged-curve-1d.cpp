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

#include <geode/basic/attribute_manager.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/geode/geode_edged_curve.hpp>
#include <geode/mesh/core/geode/geode_point_set.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/io/edged_curve_input.hpp>
#include <geode/mesh/io/edged_curve_output.hpp>
#include <geode/mesh/io/point_set_input.hpp>
#include <geode/mesh/io/point_set_output.hpp>

#include <geode/tests/common.hpp>

namespace
{
    constexpr auto CRS_NAME = "trajectory";
    constexpr geode::index_t NB_VERTICES = 3;

    const std::array< geode::Point3D, NB_VERTICES >& xyz()
    {
        static const std::array< geode::Point3D, NB_VERTICES > points{
            geode::Point3D{ { 1., 2., 3. } },
            geode::Point3D{ { 4., 5., 6. } },
            geode::Point3D{ { 7., 8., 9. } },
        };
        return points;
    }

    template < typename Mesh, typename Builder >
    void fill_with_trajectory( Mesh& mesh, Builder& builder )
    {
        for( const auto vertex : geode::Range{ NB_VERTICES } )
        {
            builder.create_point(
                geode::Point1D{ { 10. * static_cast< double >( vertex ) } } );
        }
        auto crs_builder =
            builder.coordinate_reference_system_manager_builder3D();
        crs_builder.register_coordinate_reference_system( CRS_NAME,
            std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
                mesh.vertex_attribute_manager(), CRS_NAME ) );
        auto& crs = crs_builder.coordinate_reference_system( CRS_NAME );
        for( const auto vertex : geode::Range{ NB_VERTICES } )
        {
            crs.set_point( vertex, xyz()[vertex] );
        }
        crs_builder.set_active_coordinate_reference_system( CRS_NAME );
    }

    template < typename Mesh >
    void check_trajectory( const Mesh& mesh )
    {
        geode::OpenGeodeMeshException::test(
            mesh.nb_vertices() == NB_VERTICES, "Wrong number of vertices" );
        for( const auto vertex : geode::Range{ NB_VERTICES } )
        {
            geode::OpenGeodeMeshException::test(
                mesh.point( vertex )
                    == geode::Point1D{ { 10.
                                         * static_cast< double >( vertex ) } },
                "Wrong 1D point after reload" );
        }
        const auto& manager = mesh.coordinate_reference_system_manager3D();
        geode::OpenGeodeMeshException::test(
            manager.coordinate_reference_system_exists( CRS_NAME ),
            "Extra 3D CRS should survive the roundtrip" );
        geode::OpenGeodeMeshException::test(
            manager.active_coordinate_reference_system_name() == CRS_NAME,
            "Active 3D CRS should survive the roundtrip" );
        const auto& crs = manager.active_coordinate_reference_system();
        for( const auto vertex : geode::Range{ NB_VERTICES } )
        {
            geode::OpenGeodeMeshException::test(
                crs.point( vertex ).inexact_equal( xyz()[vertex] ),
                "Wrong 3D CRS point after reload" );
        }
    }

    void test_edged_curve_1d()
    {
        auto curve = geode::EdgedCurve1D::create(
            geode::OpenGeodeEdgedCurve1D::impl_name_static() );
        auto builder = geode::EdgedCurveBuilder1D::create( *curve );
        fill_with_trajectory( *curve, *builder );
        builder->create_edge( 0, 1 );
        builder->create_edge( 1, 2 );

        const auto filename =
            absl::StrCat( "test_1d.", curve->native_extension() );
        geode::save_edged_curve( *curve, filename );
        const auto reloaded = geode::load_edged_curve< 1 >( filename );
        geode::OpenGeodeMeshException::test( reloaded.size() == 1,
            "Native EdgedCurve1D file should be loaded as a single curve" );
        const auto& curve2 = *reloaded.front();
        geode::OpenGeodeMeshException::test(
            curve2.nb_edges() == 2, "Wrong number of edges after reload" );
        geode::OpenGeodeMeshException::test(
            curve2.edge_vertex( { 1, 1 } ) == 2,
            "Wrong edge vertex after reload" );
        check_trajectory( curve2 );
    }

    void test_point_set_1d()
    {
        auto point_set = geode::PointSet1D::create(
            geode::OpenGeodePointSet1D::impl_name_static() );
        auto builder = geode::PointSetBuilder1D::create( *point_set );
        fill_with_trajectory( *point_set, *builder );

        const auto filename =
            absl::StrCat( "test_1d.", point_set->native_extension() );
        geode::save_point_set( *point_set, filename );
        const auto reloaded = geode::load_point_set< 1 >( filename );
        geode::OpenGeodeMeshException::test( reloaded.size() == 1,
            "Native PointSet1D file should be loaded as a single PointSet" );
        check_trajectory( *reloaded.front() );
    }
} // namespace

void test()
{
    geode::OpenGeodeMeshLibrary::initialize();
    test_edged_curve_1d();
    test_point_set_1d();
}

OPENGEODE_TEST( "edged-curve-1d" )
