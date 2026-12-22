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

#include <memory>
#include <string_view>

#include <geode/basic/pimpl.hpp>

#include <geode/model/common.hpp>

namespace bitsery
{
    class Access;
} // namespace bitsery

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( PointSet );
    ALIAS_3D( PointSet );
    class BRep;
} // namespace geode

namespace geode
{
    /*!
     * Time series computed outside of a BRep (e.g. by a simulator), stored
     * apart from the model and written on it on demand with apply_to()
     *
     * Values are stored as vertex attributes of two point sets: the simulation
     * unique vertices (one point per colocated position) and the simulation
     * cell barycenters. They are matched geometrically with the Block vertices
     * and polyhedra of a BRep when applied. Time series are expected to be
     * created as time step attributes (see create_time_step_attribute of
     * AttributeManager), but any transferable attribute is stored and applied
     * the same way. The native file can be loaded onto a BRep with
     * load_brep_time_series.
     */
    class opengeode_model_api ExternalTimeSeries
    {
        OPENGEODE_DISABLE_COPY( ExternalTimeSeries );

    public:
        /*!
         * Build empty time series
         */
        ExternalTimeSeries();
        ExternalTimeSeries( ExternalTimeSeries&& other ) noexcept;
        ExternalTimeSeries& operator=( ExternalTimeSeries&& other ) noexcept;
        ~ExternalTimeSeries();

        /*!
         * Return the extension of the native file of time series
         */
        [[nodiscard]] static std::string_view native_extension_static()
        {
            return "og_ets";
        }

        /*!
         * Return the extension of the native file of time series
         */
        [[nodiscard]] std::string_view native_extension() const
        {
            return native_extension_static();
        }

        /*!
         * Set the simulation unique vertices, a PointSet3D carrying the vertex
         * values as vertex attributes
         * @exception OpenGeodeException if vertices is nullptr
         */
        void set_unique_vertices( std::unique_ptr< PointSet3D > vertices );

        /*!
         * Set the simulation cell barycenters, a PointSet3D carrying the cell
         * values as vertex attributes
         * @exception OpenGeodeException if barycenters is nullptr
         */
        void set_cell_barycenters( std::unique_ptr< PointSet3D > barycenters );

        /*!
         * Write the transferable attributes on the Block meshes of the BRep:
         * each unique vertex on the closest BRep unique vertex (on all its
         * Block vertices), each cell barycenter on the Block polyhedron with
         * the closest barycenter. The simulation may cover only some Blocks: a
         * Block is represented in the cell barycenters when one of its
         * polyhedra is matched, in the unique vertices when one of its matched
         * vertices belongs to no other Block. Every element of a represented
         * Block must be matched with a point, the other Blocks are left
         * untouched. Several points matched with the same element are accepted
         * with an error log (the closest one is kept). A point set without
         * transferable attribute is not matched. The tolerance bounds the
         * single precision rounding of the largest absolute coordinates of the
         * points (as simulators often store them)
         *
         * Both point sets are matched before any value is written. Attribute
         * ids and properties (time steps included) are kept. A Block time step
         * with the same name and time as an applied one is replaced. Points
         * computed in double precision from rounded coordinates (e.g.
         * barycenters) are accepted, points rounded twice may not be.
         * @exception OpenGeodeException if a point is farther than the
         * tolerance from its closest Block element, if a point is within the
         * tolerance of several Block elements, or if an element of a
         * represented Block is matched with no point. The model is then
         * unchanged.
         */
        void apply_to( BRep& model ) const;

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
} // namespace geode
