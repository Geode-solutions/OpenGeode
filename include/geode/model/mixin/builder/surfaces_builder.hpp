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

#include <geode/mesh/builder/mesh_builder_factory.hpp>
#include <geode/mesh/core/mesh_id.hpp>

#include <geode/model/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Surface );
    FORWARD_DECLARATION_DIMENSION_CLASS( Surfaces );
    FORWARD_DECLARATION_DIMENSION_CLASS( SurfaceMesh );
    FORWARD_DECLARATION_DIMENSION_CLASS( SurfaceMeshBuilder );

    struct uuid;

    namespace detail
    {
        class InputFiles;
    } // namespace detail
} // namespace geode

namespace geode
{
    /*!
     * Builder modifying the Surfaces of a model, in particular their meshes
     */
    template < index_t dimension >
    class SurfacesBuilder
    {
    public:
        void load_surfaces( std::string_view directory );

        void load_surfaces( const detail::InputFiles& files );

        /*!
         * Get a pointer to the builder of a Surface mesh
         * @param[in] surface Surface component to get the builder of
         */
        template < typename Mesh = SurfaceMesh< dimension > >
        [[nodiscard]] std::unique_ptr< typename Mesh::Builder >
            surface_mesh_builder( const Surface< dimension >& surface )
        {
            auto& mesh =
                surfaces_
                    .modifiable_surface( surface.id(),
                        typename Surface< dimension >::SurfacesBuilderKey{} )
                    .modifiable_mesh(
                        typename Surface< dimension >::SurfacesBuilderKey{} );
            return MeshBuilderFactory::create_mesh_builder<
                typename Mesh::Builder >( dynamic_cast< Mesh& >( mesh ) );
        }

        /*!
         * Set the name of the surface and of its mesh
         */
        void set_surface_name(
            const Surface< dimension >& surface, std::string_view name );

        void set_surface_active(
            const Surface< dimension >& surface, bool active );

        [[nodiscard]] std::unique_ptr< SurfaceMesh< dimension > >
            steal_surface_mesh( const Surface< dimension >& surface );

        template < template < typename > class Attribute, typename T >
        void create_surfaces_attribute( std::string_view attribute_name,
            const uuid& attribute_id,
            AttributeValues< T > default_values,
            AttributeProperties properties )
        {
            for( const auto& surface : surfaces_.surfaces() )
            {
                surface.mesh()
                    .polygon_attribute_manager()
                    .template create_attribute< Attribute, T >( attribute_name,
                        attribute_id, default_values, properties );
            }
        }

    protected:
        explicit SurfacesBuilder( Surfaces< dimension >& surfaces )
            : surfaces_( surfaces )
        {
        }

        [[nodiscard]] const uuid& create_surface();

        [[nodiscard]] const uuid& create_surface( const MeshImpl& impl );

        void create_surface( uuid surface_id );

        void create_surface( uuid surface_id, const MeshImpl& impl );

        void delete_surface( const Surface< dimension >& surface );

        void set_surface_mesh(
            const uuid& id, std::unique_ptr< SurfaceMesh< dimension > > mesh );

        [[nodiscard]] SurfaceMesh< dimension >& modifiable_surface_mesh(
            const uuid& id );

    private:
        Surfaces< dimension >& surfaces_;
    };
    ALIAS_2D_AND_3D( SurfacesBuilder );
} // namespace geode
