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

#include <geode/basic/percentage.hpp>

namespace
{
    template < typename Compare >
    void define_comparison( pybind11::class_< geode::Percentage >& percentage,
        const char* name,
        Compare compare,
        const char* doc )
    {
        percentage
            .def(
                name,
                [compare]( const geode::Percentage& self,
                    const geode::Percentage& other ) {
                    return compare( self.value(), other.value() );
                },
                pybind11::arg( "other" ), pybind11::is_operator(), doc )
            .def(
                name,
                [compare]( const geode::Percentage& self, double other ) {
                    return compare( self.value(), other );
                },
                pybind11::arg( "other" ), pybind11::is_operator(), doc );
    }
} // namespace

namespace geode
{
    void define_percentage( pybind11::module& module )
    {
        pybind11::class_< Percentage > percentage( module, "Percentage",
            DOC( geode,
                Percentage ) " A Percentage is falsy at 0 and truthy above (if "
                             "is_brep_loadable(filename): ...), converts to "
                             "float and "
                             "compares by value with another Percentage or a "
                             "number. It is "
                             "mutable (set_value), hence unhashable" );
        define_string_representation( percentage,
            []( const Percentage& self ) {
                return python_call_repr(
                    "Percentage", { python_repr( self.value() ) } );
            } )
            .def( pybind11::init< double >(), pybind11::arg( "value" ),
                DOC( geode, Percentage,
                    Percentage ) " (raise an OpenGeodeDataError outside)" )
            .def( "value", &Percentage::value, DOC( geode, Percentage, value ) )
            .def( "set_value", &Percentage::set_value, pybind11::arg( "value" ),
                DOC( geode, Percentage,
                    set_value ) " (raise an OpenGeodeDataError outside, "
                                "keeping the previous value)" )
            .def(
                "__bool__",
                []( const Percentage& self ) {
                    return self.value() > 0;
                },
                "Return True if the value is above 0" )
            .def(
                "__float__",
                []( const Percentage& self ) {
                    return self.value();
                },
                "Return the value in [0, 1]" );
        define_comparison(
            percentage, "__eq__",
            []( double lhs, double rhs ) {
                return lhs == rhs;
            },
            "Return True if the values are equal (False for an object that "
            "does not convert to float)" );
        define_comparison(
            percentage, "__ne__",
            []( double lhs, double rhs ) {
                return lhs != rhs;
            },
            "Return True if the values differ (True for an object that does "
            "not convert to float)" );
        define_comparison(
            percentage, "__lt__",
            []( double lhs, double rhs ) {
                return lhs < rhs;
            },
            "Compare the values (TypeError for an object that does not convert "
            "to float, or an int too large for a float)" );
        define_comparison(
            percentage, "__le__",
            []( double lhs, double rhs ) {
                return lhs <= rhs;
            },
            "Compare the values (TypeError for an object that does not convert "
            "to float, or an int too large for a float)" );
        define_comparison(
            percentage, "__gt__",
            []( double lhs, double rhs ) {
                return lhs > rhs;
            },
            "Compare the values (TypeError for an object that does not convert "
            "to float, or an int too large for a float)" );
        define_comparison(
            percentage, "__ge__",
            []( double lhs, double rhs ) {
                return lhs >= rhs;
            },
            "Compare the values (TypeError for an object that does not convert "
            "to float, or an int too large for a float)" );
    }
} // namespace geode
