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

#include <geode/image/io/raster_image_input.hpp>

#include <string_view>

#include <absl/strings/str_cat.h>

#include <geode/basic/detail/geode_input_impl.hpp>

#include <geode/image/core/raster_image.hpp>

namespace geode
{
    template < index_t dimension >
    std::vector< RasterImage< dimension > > load_raster_image(
        std::string_view filename )
    {
        const auto type = absl::StrCat( "RasterImage", dimension, "D" );
        try
        {
            auto rasters = detail::geode_object_input_impl<
                RasterImageInputFactory< dimension > >( type, filename );
            for( const auto& raster : rasters )
            {
                Logger::info( type, " has: ", raster.nb_cells(), " cells" );
            }
            return rasters;
        }
        catch( const std::exception& exception )
        {
            detail::throw_geode_object_input_exception< OpenGeodeImageException,
                RasterImageInputFactory< dimension > >(
                type, filename, exception );
        }
    }

    template < index_t dimension >
    AdditionalFiles raster_image_additional_files( std::string_view filename )
    {
        const auto input = detail::geode_object_input_reader<
            RasterImageInputFactory< dimension > >( filename );
        return input->additional_files();
    }

    template < index_t dimension >
    Percentage is_raster_image_loadable( std::string_view filename )
    {
        try
        {
            const auto input = detail::geode_object_input_reader<
                RasterImageInputFactory< dimension > >( filename );
            return input->is_loadable();
        }
        catch( const std::exception& )
        {
            return Percentage{ 0 };
        }
    }

    template < index_t dimension >
    index_t raster_image_object_priority( std::string_view filename )
    {
        const auto input = detail::geode_object_input_reader<
            RasterImageInputFactory< dimension > >( filename );
        return input->object_priority();
    }

    template std::vector< RasterImage< 1 > >
        opengeode_image_api load_raster_image( std::string_view );
    template std::vector< RasterImage< 2 > >
        opengeode_image_api load_raster_image( std::string_view );
    template std::vector< RasterImage< 3 > >
        opengeode_image_api load_raster_image( std::string_view );

    template AdditionalFiles opengeode_image_api
        raster_image_additional_files< 1 >( std::string_view );
    template AdditionalFiles opengeode_image_api
        raster_image_additional_files< 2 >( std::string_view );
    template AdditionalFiles opengeode_image_api
        raster_image_additional_files< 3 >( std::string_view );

    template Percentage opengeode_image_api is_raster_image_loadable< 1 >(
        std::string_view );
    template Percentage opengeode_image_api is_raster_image_loadable< 2 >(
        std::string_view );
    template Percentage opengeode_image_api is_raster_image_loadable< 3 >(
        std::string_view );

    template index_t opengeode_image_api raster_image_object_priority< 1 >(
        std::string_view );
    template index_t opengeode_image_api raster_image_object_priority< 2 >(
        std::string_view );
    template index_t opengeode_image_api raster_image_object_priority< 3 >(
        std::string_view );
} // namespace geode
