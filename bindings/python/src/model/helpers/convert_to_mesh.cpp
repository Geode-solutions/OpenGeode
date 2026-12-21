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

#include "../../basic/mapping.hpp"
#include "../../doc.hpp"
#include "../../docstrings.hpp"

#include <geode/model/helpers/convert_to_mesh.hpp>

#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/hybrid_solid.hpp>
#include <geode/mesh/core/polygonal_surface.hpp>
#include <geode/mesh/core/polyhedral_solid.hpp>
#include <geode/mesh/core/tetrahedral_solid.hpp>
#include <geode/mesh/core/triangulated_surface.hpp>

#include <geode/model/mixin/core/block.hpp>
#include <geode/model/representation/core/brep.hpp>
#include <geode/model/representation/core/section.hpp>

namespace geode
{
    void define_convert_to_mesh( pybind11::module& module )
    {
        define_bijective_mapping< MeshElement, index_t >( module,
            "MeshElementToIndexMapping",
            "One-to-one mapping between the elements of the model meshes "
            "(the input, a mesh element being the uuid of a component and an "
            "element index in its mesh) and the indices of the elements of "
            "the output mesh" );
        define_bijective_mapping< index_t >( module, "IndexToIndexMapping",
            "One-to-one mapping between the unique vertices of the model "
            "(the input) and the vertices of the output mesh" );
        pybind11::class_< ModelToMeshMappings >(
            module, "ModelToMeshMappings", DOC( geode, ModelToMeshMappings ) )
            .def_readonly( "corner_vertices_mapping",
                &ModelToMeshMappings::corner_vertices_mapping,
                DOC( geode, ModelToMeshMappings, corner_vertices_mapping ) )
            .def_readonly( "line_edges_mapping",
                &ModelToMeshMappings::line_edges_mapping,
                DOC( geode, ModelToMeshMappings, line_edges_mapping ) )
            .def_readonly( "surface_polygons_mapping",
                &ModelToMeshMappings::surface_polygons_mapping,
                DOC( geode, ModelToMeshMappings, surface_polygons_mapping ) )
            .def_readonly( "solid_polyhedra_mapping",
                &ModelToMeshMappings::solid_polyhedra_mapping,
                DOC( geode, ModelToMeshMappings, solid_polyhedra_mapping ) )
            .def_readonly( "unique_vertices_mapping",
                &ModelToMeshMappings::unique_vertices_mapping,
                DOC( geode, ModelToMeshMappings, unique_vertices_mapping ) );

        module
            .def( "convert_section_into_curve", &convert_section_into_curve,
                pybind11::arg( "section" ),
                pybind11::call_guard< pybind11::gil_scoped_release >(),
                DOC( geode, convert_section_into_curve ) )
            .def( "convert_section_into_surface", &convert_section_into_surface,
                pybind11::arg( "section" ),
                pybind11::call_guard< pybind11::gil_scoped_release >(),
                DOC( geode, convert_section_into_surface ) )
            .def( "convert_brep_into_curve", &convert_brep_into_curve,
                pybind11::arg( "brep" ),
                pybind11::call_guard< pybind11::gil_scoped_release >(),
                DOC( geode, convert_brep_into_curve ) )
            .def( "convert_brep_into_surface", &convert_brep_into_surface,
                pybind11::arg( "brep" ),
                pybind11::call_guard< pybind11::gil_scoped_release >(),
                DOC( geode, convert_brep_into_surface ) )
            .def( "convert_brep_into_solid", &convert_brep_into_solid,
                pybind11::arg( "brep" ),
                pybind11::call_guard< pybind11::gil_scoped_release >(),
                DOC( geode, convert_brep_into_solid ) )
            .def( "convert_block_boundaries_into_surface",
                &convert_block_boundaries_into_surface, pybind11::arg( "brep" ),
                pybind11::arg( "block" ),
                pybind11::call_guard< pybind11::gil_scoped_release >(),
                DOC( geode, convert_block_boundaries_into_surface ) );
    }
} // namespace geode
