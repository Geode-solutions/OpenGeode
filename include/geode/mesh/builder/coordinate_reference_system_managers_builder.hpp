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

#include <geode/basic/pimpl.hpp>

#include <geode/mesh/common.hpp>

namespace geode
{
    class AttributeManager;
    FORWARD_DECLARATION_DIMENSION_CLASS( CoordinateReferenceSystemManagers );
    FORWARD_DECLARATION_DIMENSION_CLASS(
        CoordinateReferenceSystemManagerBuilder );
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    ALIAS_1D_AND_2D_AND_3D( CoordinateReferenceSystemManagerBuilder );
} // namespace geode

namespace geode
{
    /*!
     * Builder to modify the coordinate reference system managers of a mesh
     */
    template < index_t dimension >
    class CoordinateReferenceSystemManagersBuilder
    {
    public:
        /*!
         * Build the builder of coordinate reference system managers
         */
        explicit CoordinateReferenceSystemManagersBuilder(
            CoordinateReferenceSystemManagers< dimension >& crs_managers )
            : crs_managers_( crs_managers )
        {
        }

        /*!
         * Return the builder of the 1D coordinate reference system manager
         */
        [[nodiscard]] CoordinateReferenceSystemManagerBuilder1D
            coordinate_reference_system_manager_builder1D();

        /*!
         * Return the builder of the 2D coordinate reference system manager
         */
        [[nodiscard]] CoordinateReferenceSystemManagerBuilder2D
            coordinate_reference_system_manager_builder2D();

        /*!
         * Return the builder of the 3D coordinate reference system manager
         */
        [[nodiscard]] CoordinateReferenceSystemManagerBuilder3D
            coordinate_reference_system_manager_builder3D();

        /*!
         * Return the builder of the coordinate reference system manager with
         * the dimension of the mesh
         */
        [[nodiscard]] CoordinateReferenceSystemManagerBuilder< dimension >
            main_coordinate_reference_system_manager_builder();

        /*!
         * Set the coordinates of an existing vertex in the active coordinate
         * reference system
         * @param[in] vertex The vertex, in [0, nb_vertices()-1].
         * @param[in] point The vertex coordinates
         */
        void set_point( index_t vertex, Point< dimension > point );

    protected:
        /*!
         * Copy the 1D, 2D and 3D CRS managers: every CRS, its name, its points
         * and the active CRS of each manager. A CRS already registered with the
         * same name is kept and gets the copied points, a CRS absent from the
         * copied managers is deleted. A copied CRS stores its points in the
         * given vertex attribute manager: in the attribute with the same id if
         * it exists (a transferable attribute already copied), otherwise in a
         * new attribute with the same name. Each copied CRS keeps its dynamic
         * type (see AttributeCoordinateReferenceSystem::clone). A CRS to
         * copy that is not an AttributeCoordinateReferenceSystem (and not
         * already registered with the same name) is skipped with a warning,
         * and is not made active.
         * @param[in] crs_managers The CRS managers to copy, of a mesh with the
         * same number of vertices.
         * @param[in] vertex_attribute_manager The vertex attribute manager of
         * the mesh being built.
         */
        void copy_coordinate_reference_systems(
            const CoordinateReferenceSystemManagers< dimension >& crs_managers,
            AttributeManager& vertex_attribute_manager );

    private:
        CoordinateReferenceSystemManagers< dimension >& crs_managers_;
    };
    ALIAS_1D_AND_2D_AND_3D( CoordinateReferenceSystemManagersBuilder );
} // namespace geode
