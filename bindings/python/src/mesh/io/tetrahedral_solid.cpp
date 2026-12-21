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

#include <geode/mesh/core/tetrahedral_solid.hpp>
#include <geode/mesh/io/tetrahedral_solid_input.hpp>
#include <geode/mesh/io/tetrahedral_solid_output.hpp>

#define PYTHON_TETRAHEDRAL_SOLID_IO( dimension )                               \
    const auto save##dimension =                                               \
        "save_tetrahedral_solid" + std::to_string( dimension ) + "D";          \
    module.def( save##dimension.c_str(), &save_tetrahedral_solid< dimension >, \
        pybind11::arg( "tetrahedral_solid" ), pybind11::arg( "filename" ),     \
        pybind11::call_guard< pybind11::gil_scoped_release >(),                \
        DOC( geode, save_tetrahedral_solid ) );                                \
    const auto load##dimension =                                               \
        "load_tetrahedral_solid" + std::to_string( dimension ) + "D";          \
    module.def( load##dimension.c_str(),                                       \
        static_cast< std::vector< std::unique_ptr<                             \
            TetrahedralSolid< dimension > > > ( * )( std::string_view ) >(     \
            &load_tetrahedral_solid< dimension > ),                            \
        pybind11::arg( "filename" ),                                           \
        pybind11::call_guard< pybind11::gil_scoped_release >(),                \
        DOC( geode,                                                            \
            load_tetrahedral_solid__filename ) "\n\nopengeode.load("           \
                                               "TetrahedralSolid" #dimension   \
                                               "D, filename) loads the only "  \
                                               "object of the file "           \
                                               "directly" );                   \
    const auto priority##dimension = "tetrahedral_solid_object_priority"       \
                                     + std::to_string( dimension ) + "D";      \
    module.def( priority##dimension.c_str(),                                   \
        &tetrahedral_solid_object_priority< dimension >,                       \
        pybind11::arg( "filename" ),                                           \
        pybind11::call_guard< pybind11::gil_scoped_release >(),                \
        DOC( geode, tetrahedral_solid_object_priority ) );                     \
    const auto loadable##dimension =                                           \
        "is_tetrahedral_solid_loadable" + std::to_string( dimension ) + "D";   \
    module.def( loadable##dimension.c_str(),                                   \
        &is_tetrahedral_solid_loadable< dimension >,                           \
        pybind11::arg( "filename" ),                                           \
        pybind11::call_guard< pybind11::gil_scoped_release >(),                \
        DOC( geode, is_tetrahedral_solid_loadable ) );                         \
    const auto check##dimension = "tetrahedral_solid_additional_files"         \
                                  + std::to_string( dimension ) + "D";         \
    module.def( check##dimension.c_str(),                                      \
        &tetrahedral_solid_additional_files< dimension >,                      \
        pybind11::arg( "filename" ),                                           \
        pybind11::call_guard< pybind11::gil_scoped_release >(),                \
        DOC( geode, tetrahedral_solid_additional_files ) );                    \
    const auto saveable##dimension =                                           \
        "is_tetrahedral_solid_saveable" + std::to_string( dimension ) + "D";   \
    module.def( saveable##dimension.c_str(),                                   \
        &is_tetrahedral_solid_saveable< dimension >,                           \
        pybind11::arg( "tetrahedral_solid" ), pybind11::arg( "filename" ),     \
        pybind11::call_guard< pybind11::gil_scoped_release >(),                \
        DOC( geode, is_tetrahedral_solid_saveable ) );                         \
    PYTHON_FACTORY_CLASS( TetrahedralSolidInputFactory##dimension##D );        \
    PYTHON_FACTORY_CLASS( TetrahedralSolidOutputFactory##dimension##D )

namespace geode
{
    void define_tetrahedral_solid_io( pybind11::module& module )
    {
        PYTHON_TETRAHEDRAL_SOLID_IO( 3 );
    }
} // namespace geode
