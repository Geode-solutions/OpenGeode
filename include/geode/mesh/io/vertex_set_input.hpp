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

#pragma once

#include <string_view>

#include <geode/basic/factory.hpp>
#include <geode/basic/input.hpp>

#include <geode/mesh/common.hpp>
#include <geode/mesh/core/mesh_id.hpp>

namespace geode
{
    class VertexSet;
} // namespace geode

namespace geode
{
    /*!
     * Load the vertex set objects of the file, with the given data structure,
     * and return them
     *
     * The adequate loader is called depending on the filename extension.
     * @param[in] impl Data structure implementation.
     * @param[in] filename Path to the file to load.
     * @return All the objects held by the file (load_one extracts the only
     * one).
     * @exception OpenGeodeException if the file cannot be read
     */
    [[nodiscard]] std::vector< std::unique_ptr< VertexSet > > opengeode_mesh_api
        load_vertex_set( const MeshImpl& impl, std::string_view filename );

    /*!
     * Load the vertex set objects of the file, with the default data structure,
     * and return them
     *
     * The adequate loader is called depending on the filename extension.
     * @param[in] filename Path to the file to load.
     * @return All the objects held by the file (load_one extracts the only
     * one).
     * @exception OpenGeodeException if the file cannot be read
     */
    [[nodiscard]] std::vector< std::unique_ptr< VertexSet > >
        opengeode_mesh_api load_vertex_set( std::string_view filename );

    class VertexSetInput
        : public Input< std::unique_ptr< VertexSet >, MeshImpl >
    {
    protected:
        explicit VertexSetInput( std::string_view filename )
            : Input< std::unique_ptr< VertexSet >, MeshImpl >{ filename }
        {
        }
    };

    /*!
     * Return the additional files used when loading the file
     * @exception OpenGeodeException if no loader handles the file
     */
    [[nodiscard]] AdditionalFiles opengeode_mesh_api
        vertex_set_additional_files( std::string_view filename );

    /*!
     * Return a Percentage of how well the file can be loaded as a vertex set, 0
     * if it cannot
     */
    [[nodiscard]] Percentage opengeode_mesh_api is_vertex_set_loadable(
        std::string_view filename );

    /*!
     * Return the priority of the loader chosen for the file, used to select the
     * geode object type when several can load it
     * @exception OpenGeodeException if no loader handles the file
     */
    [[nodiscard]] index_t opengeode_mesh_api vertex_set_object_priority(
        std::string_view filename );

    using VertexSetInputFactory =
        Factory< std::string, VertexSetInput, std::string_view >;
} // namespace geode
