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
    FORWARD_DECLARATION_DIMENSION_CLASS( TetrahedralSolid );
} // namespace geode

namespace geode
{
    /*!
     * Load the tetrahedral solid objects of the file, with the given data
     * structure, and return them
     *
     * The adequate loader is called depending on the filename extension.
     * @param[in] impl Data structure implementation.
     * @param[in] filename Path to the file to load.
     * @return All the objects held by the file (load_one extracts the only
     * one).
     * @exception OpenGeodeException if the file cannot be read
     */
    template < index_t dimension >
    [[nodiscard]] std::vector<
        std::unique_ptr< TetrahedralSolid< dimension > > >
        load_tetrahedral_solid(
            const MeshImpl& impl, std::string_view filename );

    /*!
     * Load the tetrahedral solid objects of the file, with the default data
     * structure, and return them
     *
     * The adequate loader is called depending on the filename extension.
     * @param[in] filename Path to the file to load.
     * @return All the objects held by the file (load_one extracts the only
     * one).
     * @exception OpenGeodeException if the file cannot be read
     */
    template < index_t dimension >
    [[nodiscard]] std::vector<
        std::unique_ptr< TetrahedralSolid< dimension > > >
        load_tetrahedral_solid( std::string_view filename );

    template < index_t dimension >
    class TetrahedralSolidInput
        : public Input< std::unique_ptr< TetrahedralSolid< dimension > >,
              MeshImpl >
    {
    protected:
        explicit TetrahedralSolidInput( std::string_view filename )
            : Input< std::unique_ptr< TetrahedralSolid< dimension > >,
                  MeshImpl >{ filename }
        {
        }
    };
    ALIAS_3D( TetrahedralSolidInput );

    /*!
     * Return the additional files used when loading the file
     * @exception OpenGeodeException if no loader handles the file
     */
    template < index_t dimension >
    [[nodiscard]] AdditionalFiles tetrahedral_solid_additional_files(
        std::string_view filename );

    /*!
     * Return a Percentage of how well the file can be loaded as a tetrahedral
     * solid, 0 if it cannot
     */
    template < index_t dimension >
    [[nodiscard]] Percentage is_tetrahedral_solid_loadable(
        std::string_view filename );

    /*!
     * Return the priority of the loader chosen for the file, used to select the
     * geode object type when several can load it
     * @exception OpenGeodeException if no loader handles the file
     */
    template < index_t dimension >
    [[nodiscard]] index_t tetrahedral_solid_object_priority(
        std::string_view filename );

    template < index_t dimension >
    using TetrahedralSolidInputFactory = Factory< std::string,
        TetrahedralSolidInput< dimension >,
        std::string_view >;
    ALIAS_3D( TetrahedralSolidInputFactory );
} // namespace geode
