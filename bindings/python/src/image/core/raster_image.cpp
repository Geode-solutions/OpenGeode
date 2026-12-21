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

#include "../../common.hpp"
#include "../../doc.hpp"
#include "../../docstrings.hpp"

#include <geode/image/core/raster_image.hpp>
#include <geode/image/core/rgb_color.hpp>

#define PYTHON_RASTER_IMAGE( dimension )                                       \
    const auto name##dimension =                                               \
        "RasterImage" + std::to_string( dimension ) + "D";                     \
    pybind11::class_< RasterImage##dimension##D, CellArray##dimension##D,      \
        Identifier, pybind11::smart_holder >(                                  \
        module, name##dimension.c_str(), DOC( geode, RasterImage ) )           \
        .def(                                                                  \
            "__repr__",                                                        \
            []( const RasterImage##dimension##D& object ) {                    \
                return identifier_repr( object, python_type_name( object ),    \
                    { { "nb_cells", python_repr( object.nb_cells() ) } } );    \
            },                                                                 \
            "Return an unambiguous description of the image: its type, its "   \
            "id, its name if it has one and its number of cells" )             \
        .def( pybind11::init< std::array< index_t, dimension > >(),            \
            pybind11::arg( "cells_number" ),                                   \
            DOC( geode, RasterImage, RasterImage ) )                           \
        .def( "native_extension",                                              \
            &RasterImage##dimension##D::native_extension,                      \
            DOC( geode, RasterImage, native_extension ) )                      \
        .def(                                                                  \
            "color",                                                           \
            []( const RasterImage##dimension##D& raster, index_t index ) {     \
                check_index( "color", "cell", index, raster.nb_cells() );      \
                return raster.color( index );                                  \
            },                                                                 \
            pybind11::arg( "index" ),                                          \
            "Return the color of the cell with the given cell index. Raise "   \
            "IndexError if the index is not in [0, nb_cells)" )                \
        .def(                                                                  \
            "set_color",                                                       \
            []( RasterImage##dimension##D& raster, index_t index,              \
                RGBColor color ) {                                             \
                check_index( "set_color", "cell", index, raster.nb_cells() );  \
                raster.set_color( index, std::move( color ) );                 \
            },                                                                 \
            pybind11::arg( "index" ), pybind11::arg( "color" ),                \
            "Set the color of the cell with the given cell index. Raise "      \
            "IndexError if the index is not in [0, nb_cells)" )                \
        .def( "clone", &RasterImage##dimension##D::clone,                      \
            DOC( geode, RasterImage, clone ) )

namespace geode
{
    void define_raster_image( pybind11::module& module )
    {
        PYTHON_RASTER_IMAGE( 1 );
        PYTHON_RASTER_IMAGE( 2 );
        PYTHON_RASTER_IMAGE( 3 );
    }
} // namespace geode
