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

#include <string>

#include "../../basic/factory.hpp"
#include "../../common.hpp"
#include "../../doc.hpp"
#include "../../docstrings.hpp"

#include <geode/mesh/core/polygonal_surface.hpp>
#include <geode/mesh/io/polygonal_surface_input.hpp>
#include <geode/mesh/io/polygonal_surface_output.hpp>

#define PYTHON_POLYGONAL_SURFACE_IO( dimension )                               \
    const auto save##dimension =                                               \
        "save_polygonal_surface" + std::to_string( dimension ) + "D";          \
    module.def( save##dimension.c_str(), &save_polygonal_surface< dimension >, \
        pybind11::arg( "polygonal_surface" ), pybind11::arg( "filename" ),     \
        pybind11::call_guard< pybind11::gil_scoped_release >(),                \
        DOC( geode, save_polygonal_surface ) );                                \
    const auto load##dimension =                                               \
        "load_polygonal_surface" + std::to_string( dimension ) + "D";          \
    module.def( load##dimension.c_str(),                                       \
        static_cast< std::vector< std::unique_ptr<                             \
            PolygonalSurface< dimension > > > ( * )( std::string_view ) >(     \
            &load_polygonal_surface< dimension > ),                            \
        pybind11::arg( "filename" ),                                           \
        pybind11::call_guard< pybind11::gil_scoped_release >(),                \
        DOC( geode,                                                            \
            load_polygonal_surface__filename ) "\n\nopengeode.load("           \
                                               "PolygonalSurface" #dimension   \
                                               "D, filename) loads the only "  \
                                               "object of the file "           \
                                               "directly" );                   \
    const auto priority##dimension = "polygonal_surface_object_priority"       \
                                     + std::to_string( dimension ) + "D";      \
    module.def( priority##dimension.c_str(),                                   \
        &polygonal_surface_object_priority< dimension >,                       \
        pybind11::arg( "filename" ),                                           \
        pybind11::call_guard< pybind11::gil_scoped_release >(),                \
        DOC( geode, polygonal_surface_object_priority ) );                     \
    const auto loadable##dimension =                                           \
        "is_polygonal_surface_loadable" + std::to_string( dimension ) + "D";   \
    module.def( loadable##dimension.c_str(),                                   \
        &is_polygonal_surface_loadable< dimension >,                           \
        pybind11::arg( "filename" ),                                           \
        pybind11::call_guard< pybind11::gil_scoped_release >(),                \
        DOC( geode, is_polygonal_surface_loadable ) );                         \
    const auto check##dimension = "polygonal_surface_additional_files"         \
                                  + std::to_string( dimension ) + "D";         \
    module.def( check##dimension.c_str(),                                      \
        &polygonal_surface_additional_files< dimension >,                      \
        pybind11::arg( "filename" ),                                           \
        pybind11::call_guard< pybind11::gil_scoped_release >(),                \
        DOC( geode, polygonal_surface_additional_files ) );                    \
    const auto saveable##dimension =                                           \
        "is_polygonal_surface_saveable" + std::to_string( dimension ) + "D";   \
    module.def( saveable##dimension.c_str(),                                   \
        &is_polygonal_surface_saveable< dimension >,                           \
        pybind11::arg( "polygonal_surface" ), pybind11::arg( "filename" ),     \
        pybind11::call_guard< pybind11::gil_scoped_release >(),                \
        DOC( geode, is_polygonal_surface_saveable ) );                         \
    PYTHON_FACTORY_CLASS( PolygonalSurfaceInputFactory##dimension##D );        \
    PYTHON_FACTORY_CLASS( PolygonalSurfaceOutputFactory##dimension##D )

namespace geode
{
    void define_polygonal_surface_io( pybind11::module& module )
    {
        PYTHON_POLYGONAL_SURFACE_IO( 2 );
        PYTHON_POLYGONAL_SURFACE_IO( 3 );
    }
} // namespace geode
