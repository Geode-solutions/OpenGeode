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
    FORWARD_DECLARATION_DIMENSION_CLASS( TriangulatedSurface );
} // namespace geode

namespace geode
{
    /*!
     * API function for loading an TriangulatedSurface.
     * The adequate loader is called depending on the filename extension.
     * @param[in] impl Data structure implementation.
     * @param[in] filename Path to the file to load.
     * @return All the objects held by the file (geode::load_one extracts
     * the only one).
     */
    template < index_t dimension >
    [[nodiscard]] std::vector<
        std::unique_ptr< TriangulatedSurface< dimension > > >
        load_triangulated_surface(
            const MeshImpl& impl, std::string_view filename );

    /*!
     * API function for loading an TriangulatedSurface.
     * The adequate loader is called depending on the filename extension.
     * Default data structure implémentation is used.
     * @param[in] filename Path to the file to load.
     * @return All the objects held by the file (geode::load_one extracts
     * the only one).
     */
    template < index_t dimension >
    [[nodiscard]] std::vector<
        std::unique_ptr< TriangulatedSurface< dimension > > >
        load_triangulated_surface( std::string_view filename );

    template < index_t dimension >
    class TriangulatedSurfaceInput
        : public Input< std::unique_ptr< TriangulatedSurface< dimension > >,
              MeshImpl >
    {
    protected:
        explicit TriangulatedSurfaceInput( std::string_view filename )
            : Input< std::unique_ptr< TriangulatedSurface< dimension > >,
                  MeshImpl >{ filename }
        {
        }
    };
    ALIAS_2D_AND_3D( TriangulatedSurfaceInput );

    template < index_t dimension >
    [[nodiscard]]
    AdditionalFiles triangulated_surface_additional_files(
        std::string_view filename );

    template < index_t dimension >
    [[nodiscard]] Percentage is_triangulated_surface_loadable(
        std::string_view filename );

    template < index_t dimension >
    [[nodiscard]] index_t triangulated_surface_object_priority(
        std::string_view filename );

    template < index_t dimension >
    using TriangulatedSurfaceInputFactory = Factory< std::string,
        TriangulatedSurfaceInput< dimension >,
        std::string_view >;
    ALIAS_2D_AND_3D( TriangulatedSurfaceInputFactory );
} // namespace geode
