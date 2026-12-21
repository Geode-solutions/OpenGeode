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

#include <array>
#include <functional>

#include <geode/geometry/point.hpp>
#include <geode/geometry/vector.hpp>

#include <geode/model/common.hpp>

namespace geode
{
    class BRep;
    class BRepBuilder;
    class Section;
    class SectionBuilder;
} // namespace geode

namespace geode
{
    /*!
     * Apply a geometric transformation to every vertex of every component mesh
     * of a BRep. The transformation is evaluated once per unique vertex, so
     * all the component mesh vertices sharing a unique vertex stay at the same
     * position. Component mesh vertices without unique vertex are transformed
     * independently.
     * Only the active coordinate reference system of each component mesh is
     * read and modified: the other coordinate reference systems of the meshes
     * are not moved.
     * The coordinate system of a RegularGrid block mesh is rebuilt from
     * its moved vertices: its origin is the new point of the grid vertex 0 and
     * each direction goes from this origin to the new point of the next grid
     * vertex along this direction. The transformation must therefore be
     * affine for these meshes, otherwise the grid no longer matches its
     * vertices.
     * If transform throws, the exception is propagated. The transformations
     * of all the unique vertices are computed before any mesh is modified, so
     * the BRep is unchanged if transform throws on a unique vertex point;
     * it may be partially transformed if transform throws on a component mesh
     * vertex without unique vertex.
     * @param[in] brep The BRep to transform.
     * @param[in] builder The builder of the BRep.
     * @param[in] transform Function returning the new position of a point.
     */
    void opengeode_model_api transform_brep( const BRep& brep,
        BRepBuilder& builder,
        const std::function< Point3D( const Point3D& ) >& transform );

    /*!
     * Translate every vertex of every component mesh of the BRep by the
     * translation vector, keeping together the component mesh vertices of each
     * unique vertex (see transform_brep). Only the active coordinate reference
     * system of each component mesh is read and modified: the other coordinate
     * reference systems of the meshes are not moved.
     * @param[in] brep The BRep to translate.
     * @param[in] builder The builder of the BRep.
     * @param[in] translation The translation vector.
     */
    void opengeode_model_api translate_brep(
        const BRep& brep, BRepBuilder& builder, const Vector3D& translation );

    /*!
     * Multiply the coordinates of every vertex of every component mesh of the
     * BRep by the scale factor of the matching axis (scale: 3 floats), keeping
     * together the component mesh vertices of each unique vertex (see
     * transform_brep). Only the active coordinate reference system of each
     * component mesh is read and modified: the other coordinate reference
     * systems of the meshes are not moved.
     * @param[in] brep The BRep to rescale.
     * @param[in] builder The builder of the BRep.
     * @param[in] scale The scale factor of each axis.
     */
    void opengeode_model_api rescale_brep( const BRep& brep,
        BRepBuilder& builder,
        const std::array< double, 3 >& scale );

    /*!
     * Apply a geometric transformation to every vertex of every component mesh
     * of a Section. The transformation is evaluated once per unique vertex, so
     * all the component mesh vertices sharing a unique vertex stay at the same
     * position. Component mesh vertices without unique vertex are transformed
     * independently.
     * Only the active coordinate reference system of each component mesh is
     * read and modified: the other coordinate reference systems of the meshes
     * are not moved.
     * The coordinate system of a RegularGrid surface mesh is rebuilt from
     * its moved vertices: its origin is the new point of the grid vertex 0 and
     * each direction goes from this origin to the new point of the next grid
     * vertex along this direction. The transformation must therefore be
     * affine for these meshes, otherwise the grid no longer matches its
     * vertices.
     * If transform throws, the exception is propagated. The transformations
     * of all the unique vertices are computed before any mesh is modified, so
     * the Section is unchanged if transform throws on a unique vertex point;
     * it may be partially transformed if transform throws on a component mesh
     * vertex without unique vertex.
     * @param[in] section The Section to transform.
     * @param[in] builder The builder of the Section.
     * @param[in] transform Function returning the new position of a point.
     */
    void opengeode_model_api transform_section( const Section& section,
        SectionBuilder& builder,
        const std::function< Point2D( const Point2D& ) >& transform );

    /*!
     * Translate every vertex of every component mesh of the Section by the
     * translation vector, keeping together the component mesh vertices of each
     * unique vertex (see transform_section). Only the active coordinate
     * reference system of each component mesh is read and modified: the other
     * coordinate reference systems of the meshes are not moved.
     * @param[in] section The Section to translate.
     * @param[in] builder The builder of the Section.
     * @param[in] translation The translation vector.
     */
    void opengeode_model_api translate_section( const Section& section,
        SectionBuilder& builder,
        const Vector2D& translation );

    /*!
     * Multiply the coordinates of every vertex of every component mesh of the
     * Section by the scale factor of the matching axis (scale: 2 floats),
     * keeping together the component mesh vertices of each unique vertex (see
     * transform_section). Only the active coordinate reference system of each
     * component mesh is read and modified: the other coordinate reference
     * systems of the meshes are not moved.
     * @param[in] section The Section to rescale.
     * @param[in] builder The builder of the Section.
     * @param[in] scale The scale factor of each axis.
     */
    void opengeode_model_api rescale_section( const Section& section,
        SectionBuilder& builder,
        const std::array< double, 2 >& scale );
} // namespace geode
