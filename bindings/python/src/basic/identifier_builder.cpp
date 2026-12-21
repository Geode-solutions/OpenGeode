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

#include "../common.hpp"
#include "../doc.hpp"
#include "../docstrings.hpp"

#include <geode/basic/identifier.hpp>
#include <geode/basic/identifier_builder.hpp>
#include <geode/basic/uuid.hpp>

namespace geode
{
    void define_identifier_builder( pybind11::module& module )
    {
        pybind11::class_< IdentifierBuilder >(
            module, "IdentifierBuilder", DOC( geode, IdentifierBuilder ) )
            .def( pybind11::init< Identifier& >(),
                pybind11::keep_alive< 1, 2 >(), pybind11::arg( "identifier" ),
                DOC( geode, IdentifierBuilder,
                    IdentifierBuilder ) " The identifier is kept alive by the "
                                        "builder" )
            .def( "set_id", &IdentifierBuilder::set_id,
                pybind11::arg( "unique_id" ),
                DOC( geode, IdentifierBuilder, set_id ) )
            .def( "set_name", &IdentifierBuilder::set_name,
                pybind11::arg( "name" ),
                DOC( geode, IdentifierBuilder, set_name ) );
    }
} // namespace geode
