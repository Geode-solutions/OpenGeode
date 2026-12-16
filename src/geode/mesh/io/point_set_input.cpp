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

#include <geode/mesh/io/point_set_input.hpp>

#include <string_view>

#include <absl/strings/str_cat.h>

#include <geode/basic/detail/geode_input_impl.hpp>
#include <geode/basic/logger.hpp>

#include <geode/mesh/core/mesh_factory.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/io/vertex_set_input.hpp>

namespace geode
{
    template < index_t dimension >
    std::vector< std::unique_ptr< PointSet< dimension > > > load_point_set(
        const MeshImpl& impl, std::string_view filename )
    {
        const auto type = absl::StrCat( "PointSet", dimension, "D" );
        try
        {
            auto point_sets = detail::geode_object_input_impl<
                PointSetInputFactory< dimension > >( type, filename, impl );
            for( const auto& point_set : point_sets )
            {
                Logger::info(
                    type, " has: ", point_set->nb_vertices(), " vertices" );
            }
            return point_sets;
        }
        catch( const std::exception& exception )
        {
            detail::throw_geode_object_input_exception< OpenGeodeMeshException,
                PointSetInputFactory< dimension >, VertexSetInputFactory >(
                type, filename, exception, "VertexSet" );
        }
    }

    template < index_t dimension >
    std::vector< std::unique_ptr< PointSet< dimension > > > load_point_set(
        std::string_view filename )
    {
        return load_point_set< dimension >(
            MeshFactory::default_impl(
                PointSet< dimension >::type_name_static() ),
            filename );
    }

    template < index_t dimension >
    AdditionalFiles point_set_additional_files( std::string_view filename )
    {
        const auto input = detail::geode_object_input_reader<
            PointSetInputFactory< dimension > >( filename );
        return input->additional_files();
    }

    template < index_t dimension >
    Percentage is_point_set_loadable( std::string_view filename )
    {
        try
        {
            const auto input = detail::geode_object_input_reader<
                PointSetInputFactory< dimension > >( filename );
            return input->is_loadable();
        }
        catch( const std::exception& )
        {
            return Percentage{ 0 };
        }
    }

    template < index_t dimension >
    index_t point_set_object_priority( std::string_view filename )
    {
        const auto input = detail::geode_object_input_reader<
            PointSetInputFactory< dimension > >( filename );
        return input->object_priority();
    }

    template std::vector< std::unique_ptr< PointSet< 1 > > >
        opengeode_mesh_api load_point_set( const MeshImpl&, std::string_view );
    template std::vector< std::unique_ptr< PointSet< 2 > > >
        opengeode_mesh_api load_point_set( const MeshImpl&, std::string_view );
    template std::vector< std::unique_ptr< PointSet< 3 > > >
        opengeode_mesh_api load_point_set( const MeshImpl&, std::string_view );
    template std::vector< std::unique_ptr< PointSet< 1 > > >
        opengeode_mesh_api load_point_set( std::string_view );
    template std::vector< std::unique_ptr< PointSet< 2 > > >
        opengeode_mesh_api load_point_set( std::string_view );
    template std::vector< std::unique_ptr< PointSet< 3 > > >
        opengeode_mesh_api load_point_set( std::string_view );
    template AdditionalFiles opengeode_mesh_api point_set_additional_files< 1 >(
        std::string_view );
    template AdditionalFiles opengeode_mesh_api point_set_additional_files< 2 >(
        std::string_view );
    template AdditionalFiles opengeode_mesh_api point_set_additional_files< 3 >(
        std::string_view );
    template Percentage opengeode_mesh_api is_point_set_loadable< 1 >(
        std::string_view );
    template Percentage opengeode_mesh_api is_point_set_loadable< 2 >(
        std::string_view );
    template Percentage opengeode_mesh_api is_point_set_loadable< 3 >(
        std::string_view );
    template index_t opengeode_mesh_api point_set_object_priority< 1 >(
        std::string_view );
    template index_t opengeode_mesh_api point_set_object_priority< 2 >(
        std::string_view );
    template index_t opengeode_mesh_api point_set_object_priority< 3 >(
        std::string_view );
} // namespace geode
