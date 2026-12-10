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
#include <pybind11/iostream.h>

#include <geode/model/common.hpp>

namespace geode
{
    void define_component_type( pybind11::module& );
    void define_component( pybind11::module& );
    void define_component_mesh_element( pybind11::module& );
    void define_component_registry( pybind11::module& );
    void define_block( pybind11::module& );
    void define_blocks( pybind11::module& );
    void define_corner( pybind11::module& );
    void define_corners( pybind11::module& );
    void define_line( pybind11::module& );
    void define_lines( pybind11::module& );
    void define_model_boundary( pybind11::module& );
    void define_model_boundaries( pybind11::module& );
    void define_corner_collection( pybind11::module& );
    void define_corner_collections( pybind11::module& );
    void define_line_collection( pybind11::module& );
    void define_line_collections( pybind11::module& );
    void define_surface_collection( pybind11::module& );
    void define_surface_collections( pybind11::module& );
    void define_block_collection( pybind11::module& );
    void define_block_collections( pybind11::module& );
    void define_surface( pybind11::module& );
    void define_surfaces( pybind11::module& );
    void define_physical_properties( pybind11::module& );
    void define_relationships( pybind11::module& );
    void define_vertex_identifier( pybind11::module& );
    void define_topology( pybind11::module& );

    void define_blocks_builder( pybind11::module& );
    void define_component_registry_builder( pybind11::module& );
    void define_corners_builder( pybind11::module& );
    void define_lines_builder( pybind11::module& );
    void define_model_boundaries_builder( pybind11::module& );
    void define_corner_collections_builder( pybind11::module& );
    void define_line_collections_builder( pybind11::module& );
    void define_surface_collections_builder( pybind11::module& );
    void define_block_collections_builder( pybind11::module& );
    void define_surfaces_builder( pybind11::module& );
    void define_physical_properties_builder( pybind11::module& );
    void define_relationships_builder( pybind11::module& );
    void define_vertex_identifier_builder( pybind11::module& );
    void define_topology_builder( pybind11::module& );

    void define_brep( pybind11::module& );
    void define_external_time_series( pybind11::module& );
    void define_section( pybind11::module& );
    void define_wire( pybind11::module& );
    void define_copy_mapping( pybind11::module& );
    void define_model_generic_mapping( pybind11::module& );
    void define_model_mappings( pybind11::module& );

    void define_brep_builder( pybind11::module& );
    void define_section_builder( pybind11::module& );
    void define_wire_builder( pybind11::module& );

    void define_brep_io( pybind11::module& );
    void define_external_time_series_io( pybind11::module& );
    void define_section_io( pybind11::module& );
    void define_wire_io( pybind11::module& );

    void define_convert_brep_section( pybind11::module& );
    void define_convert_model_meshes( pybind11::module& );
    void define_convert_to_mesh( pybind11::module& );
    void define_convert_to_wire( pybind11::module& );
    void define_convert_to_section( pybind11::module& );
    void define_component_mesh_point3d( pybind11::module& );
    void define_component_mensurations( pybind11::module& );
    void define_geometrical_operations_on_model( pybind11::module& );
    void define_component_mesh_polygons( pybind11::module& );
    void define_model_component_filter( pybind11::module& );
    void define_model_concatener( pybind11::module& );
    void define_model_coordinate_reference_system( pybind11::module& );
    void define_model_ray_tracing( pybind11::module& );
    void define_simplicial_brep_creator( pybind11::module& );
} // namespace geode

PYBIND11_MODULE( opengeode_py_model, module )
{
    geode::import_binding_dependency( module, "opengeode_py_basic" );
    geode::import_binding_dependency( module, "opengeode_py_geometry" );
    geode::import_binding_dependency( module, "opengeode_py_mesh" );
    pybind11::add_ostream_redirect( module );
    module.doc() =
        "Models of OpenGeode: BRep (3D), Section (2D) and Wire (1D), the "
        "boundary "
        "representations made of Corners, Lines, Surfaces and Blocks, with "
        "their ModelBoundaries and collections, the relationships between "
        "components (boundary/incidence, internal/embedding, "
        "item/collection) and the unique vertices identifying the vertices "
        "of the component meshes. A model is modified only through its "
        "builder (BRepBuilder, SectionBuilder, WireBuilder). The module also "
        "provides the "
        "functions loading and saving models (load_brep, save_section, "
        "load_wire...), "
        "converting them (convert_brep_into_section, convert_brep_into_solid, "
        "...), measuring components (block_volume, surface_area3D...), "
        "moving models (translate_brep, rescale_section, transform_brep...), "
        "locating points (BRepRayTracing) and the helpers on the coordinate "
        "reference systems. Call OpenGeodeModelLibrary.initialize() before "
        "using the module.";
    geode::define_library< geode::OpenGeodeModelLibrary >( module,
        "OpenGeodeModelLibrary", "Initialization of the model module",
        "Initialize the model module and the modules it depends on; call "
        "it before using models" );
    geode::define_component_type( module );
    geode::define_component( module );
    geode::define_component_mesh_element( module );
    geode::define_component_registry( module );
    geode::define_block( module );
    geode::define_blocks( module );
    geode::define_corner( module );
    geode::define_corners( module );
    geode::define_line( module );
    geode::define_lines( module );
    geode::define_model_boundary( module );
    geode::define_model_boundaries( module );
    geode::define_corner_collection( module );
    geode::define_corner_collections( module );
    geode::define_line_collection( module );
    geode::define_line_collections( module );
    geode::define_surface_collection( module );
    geode::define_surface_collections( module );
    geode::define_block_collection( module );
    geode::define_block_collections( module );
    geode::define_surface( module );
    geode::define_surfaces( module );
    geode::define_physical_properties( module );
    geode::define_relationships( module );
    geode::define_vertex_identifier( module );
    geode::define_topology( module );

    geode::define_blocks_builder( module );
    geode::define_component_registry_builder( module );
    geode::define_corners_builder( module );
    geode::define_lines_builder( module );
    geode::define_model_boundaries_builder( module );
    geode::define_corner_collections_builder( module );
    geode::define_line_collections_builder( module );
    geode::define_surface_collections_builder( module );
    geode::define_block_collections_builder( module );
    geode::define_surfaces_builder( module );
    geode::define_physical_properties_builder( module );
    geode::define_relationships_builder( module );
    geode::define_vertex_identifier_builder( module );
    geode::define_topology_builder( module );

    geode::define_brep( module );
    geode::define_external_time_series( module );
    geode::define_section( module );
    geode::define_wire( module );
    geode::define_copy_mapping( module );
    geode::define_model_generic_mapping( module );
    geode::define_model_mappings( module );

    geode::define_brep_builder( module );
    geode::define_section_builder( module );
    geode::define_wire_builder( module );

    geode::define_brep_io( module );
    geode::define_external_time_series_io( module );
    geode::define_section_io( module );
    geode::define_wire_io( module );

    geode::define_convert_brep_section( module );
    geode::define_convert_model_meshes( module );
    geode::define_convert_to_mesh( module );
    geode::define_convert_to_wire( module );
    geode::define_convert_to_section( module );
    geode::define_component_mesh_point3d( module );
    geode::define_component_mensurations( module );
    geode::define_geometrical_operations_on_model( module );
    geode::define_component_mesh_polygons( module );
    geode::define_model_component_filter( module );
    geode::define_model_concatener( module );
    geode::define_model_coordinate_reference_system( module );
    geode::define_model_ray_tracing( module );
    geode::define_simplicial_brep_creator( module );

    geode::document_missing_constructors( module );
}