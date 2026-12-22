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

#include <geode/basic/attribute_manager.hpp>

#include <geode/mesh/core/mesh_id.hpp>

#include <geode/model/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Corner );
    FORWARD_DECLARATION_DIMENSION_CLASS( Corners );
    FORWARD_DECLARATION_DIMENSION_CLASS( PointSet );
    FORWARD_DECLARATION_DIMENSION_CLASS( PointSetBuilder );

    struct uuid;

    namespace detail
    {
        class InputFiles;
    } // namespace detail
} // namespace geode

namespace geode
{
    /*!
     * Builder modifying the Corners of a model, in particular their meshes
     */
    template < index_t dimension >
    class CornersBuilder
    {
    public:
        void load_corners( std::string_view directory );

        void load_corners( const detail::InputFiles& files );

        /*!
         * Get a pointer to the builder of a Corner mesh
         * @param[in] corner Corner in the model
         */
        [[nodiscard]] std::unique_ptr< PointSetBuilder< dimension > >
            corner_mesh_builder( const Corner< dimension >& corner );

        /*!
         * Set the name of the corner and of its mesh
         */
        void set_corner_name(
            const Corner< dimension >& corner, std::string_view name );

        void set_corner_active(
            const Corner< dimension >& corner, bool active );

        [[nodiscard]] std::unique_ptr< PointSet< dimension > >
            steal_corner_mesh( const Corner< dimension >& corner );

        template < template < typename > class Attribute, typename T >
        void create_corners_attribute( std::string_view attribute_name,
            const uuid& attribute_id,
            AttributeValues< T > default_values,
            AttributeProperties properties )
        {
            for( const auto& corner : corners_.corners() )
            {
                corner.mesh()
                    .vertex_attribute_manager()
                    .template create_attribute< Attribute, T >( attribute_name,
                        attribute_id, default_values, properties );
            }
        }

    protected:
        explicit CornersBuilder( Corners< dimension >& corners )
            : corners_( corners )
        {
        }

        [[nodiscard]] const uuid& create_corner();

        [[nodiscard]] const uuid& create_corner( const MeshImpl& impl );

        void create_corner( uuid corner_id );

        void create_corner( uuid corner_id, const MeshImpl& impl );

        void delete_corner( const Corner< dimension >& corner );

        void set_corner_mesh(
            const uuid& id, std::unique_ptr< PointSet< dimension > > mesh );

        [[nodiscard]] PointSet< dimension >& modifiable_corner_mesh(
            const uuid& id );

    private:
        Corners< dimension >& corners_;
    };
    ALIAS_1D_AND_2D_AND_3D( CornersBuilder );
} // namespace geode
