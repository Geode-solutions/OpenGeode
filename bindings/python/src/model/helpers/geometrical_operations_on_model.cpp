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

#include <pybind11/functional.h>

#include <geode/model/helpers/geometrical_operations_on_model.hpp>
#include <geode/model/representation/builder/brep_builder.hpp>
#include <geode/model/representation/builder/section_builder.hpp>
#include <geode/model/representation/core/brep.hpp>
#include <geode/model/representation/core/section.hpp>

namespace
{
    /*!
     * Return the builder after checking that it modifies the model (the
     * `_model` remembered by its constructor): the builder of another model
     * would modify the meshes of that model with the vertices of this one.
     */
    template < typename Builder, typename Model >
    Builder& checked_model_builder( std::string_view name,
        const Model& model,
        const geode::TypedObject< Builder >& builder )
    {
        if( pybind11::hasattr( builder, "_model" )
            && builder.attr( "_model" ).template cast< const Model* >()
                   != &model )
        {
            throw pybind11::value_error( absl::StrCat(
                "[", name, "] builder is not a builder of the model" ) );
        }
        return builder.template cast< Builder& >();
    }

    /*!
     * Wrap a C++ function taking (model, builder, parameter): check the
     * builder, then call the function without the GIL.
     */
    template < typename Model, typename Builder, typename Parameter >
    auto released_model_function( std::string_view name,
        void ( *function )( const Model&, Builder&, const Parameter& ) )
    {
        return [name, function]( const Model& model,
                   const geode::TypedObject< Builder >& builder,
                   const Parameter& parameter ) {
            auto& model_builder = checked_model_builder( name, model, builder );
            const pybind11::gil_scoped_release release;
            function( model, model_builder, parameter );
        };
    }
} // namespace

namespace geode
{
    void define_geometrical_operations_on_model( pybind11::module& module )
    {
        module
            .def(
                "transform_brep",
                []( const BRep& model,
                    const TypedObject< BRepBuilder >& builder,
                    const std::function< Point3D( const Point3D& ) >&
                        transform ) {
                    transform_brep( model,
                        checked_model_builder(
                            "transform_brep", model, builder ),
                        transform );
                },
                pybind11::arg( "model" ), pybind11::arg( "builder" ),
                pybind11::arg( "transform" ),
                "Move every vertex of every component mesh of the BRep to the "
                "Point3D returned by transform, called with a copy of its "
                "point. transform is called once per unique vertex (on the "
                "point of its first component mesh vertex, unique vertices "
                "without component mesh vertex are skipped) and the result is "
                "set to all its component mesh vertices, which stay together; "
                "it is called once per component mesh vertex without unique "
                "vertex. An exception raised by transform is propagated and "
                "may leave the model partially transformed (the model is "
                "unchanged if it is raised on the point of a unique vertex), a "
                "result that is not a Point3D raises a RuntimeError. "
                "Only the active coordinate reference system of each component "
                "mesh is read and modified (the other ones are not moved). "
                "The coordinate system of a RegularGrid block mesh is rebuilt "
                "from the new points of its grid vertex 0 (origin) and of the "
                "next grid vertex along each direction, so transform must be "
                "affine for these meshes. Raise a ValueError if builder is not "
                "a builder of the model" )
            .def( "translate_brep",
                released_model_function(
                    "translate_brep", &geode::translate_brep ),
                pybind11::arg( "model" ), pybind11::arg( "builder" ),
                pybind11::arg( "translation" ),
                "Translate every vertex of every component mesh of the BRep "
                "by the translation vector, keeping together the component "
                "mesh vertices of each unique vertex. Only the active "
                "coordinate reference system of each component mesh is moved. "
                "Raise a ValueError if "
                "builder is not a builder of the model" )
            .def( "rescale_brep",
                released_model_function( "rescale_brep", &geode::rescale_brep ),
                pybind11::arg( "model" ), pybind11::arg( "builder" ),
                pybind11::arg( "scale" ),
                "Multiply the coordinates of every vertex of every component "
                "mesh of the BRep by the scale factor of the matching axis "
                "(scale: 3 floats), keeping together the component mesh "
                "vertices of each unique vertex. Only the active coordinate "
                "reference system of each component mesh is moved. Raise a "
                "ValueError if "
                "builder is not a builder of the model" )
            .def(
                "transform_section",
                []( const Section& model,
                    const TypedObject< SectionBuilder >& builder,
                    const std::function< Point2D( const Point2D& ) >&
                        transform ) {
                    transform_section( model,
                        checked_model_builder(
                            "transform_section", model, builder ),
                        transform );
                },
                pybind11::arg( "model" ), pybind11::arg( "builder" ),
                pybind11::arg( "transform" ),
                "Move every vertex of every component mesh of the Section to "
                "the Point2D returned by transform, called with a copy of its "
                "point. transform is called once per unique vertex (on the "
                "point of its first component mesh vertex, unique vertices "
                "without component mesh vertex are skipped) and the result is "
                "set to all its component mesh vertices, which stay together; "
                "it is called once per component mesh vertex without unique "
                "vertex. An exception raised by transform is propagated and "
                "may leave the model partially transformed (the model is "
                "unchanged if it is raised on the point of a unique vertex), a "
                "result that is not a Point2D raises a RuntimeError. "
                "Only the active coordinate reference system of each component "
                "mesh is read and modified (the other ones are not moved). "
                "The coordinate system of a RegularGrid surface mesh is "
                "rebuilt from the new points of its grid vertex 0 (origin) and "
                "of the next grid vertex along each direction, so transform "
                "must be affine for these meshes. Raise a ValueError if "
                "builder is not a builder of the model" )
            .def( "translate_section",
                released_model_function(
                    "translate_section", &geode::translate_section ),
                pybind11::arg( "model" ), pybind11::arg( "builder" ),
                pybind11::arg( "translation" ),
                "Translate every vertex of every component mesh of the "
                "Section by the translation vector, keeping together the "
                "component mesh vertices of each unique vertex. Only the "
                "active coordinate reference system of each component mesh is "
                "moved. Raise a "
                "ValueError if builder is not a builder of the model" )
            .def( "rescale_section",
                released_model_function(
                    "rescale_section", &geode::rescale_section ),
                pybind11::arg( "model" ), pybind11::arg( "builder" ),
                pybind11::arg( "scale" ),
                "Multiply the coordinates of every vertex of every component "
                "mesh of the Section by the scale factor of the matching axis "
                "(scale: 2 floats), keeping together the component mesh "
                "vertices of each unique vertex. Only the active coordinate "
                "reference system of each component mesh is moved. Raise a "
                "ValueError if "
                "builder is not a builder of the model" );
    }
} // namespace geode
