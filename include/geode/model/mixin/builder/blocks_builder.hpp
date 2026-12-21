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
    FORWARD_DECLARATION_DIMENSION_CLASS( Block );
    FORWARD_DECLARATION_DIMENSION_CLASS( Blocks );
    FORWARD_DECLARATION_DIMENSION_CLASS( SolidMesh );
    FORWARD_DECLARATION_DIMENSION_CLASS( SolidMeshBuilder );

    struct uuid;

    namespace detail
    {
        class InputFiles;
    } // namespace detail
} // namespace geode

namespace geode
{
    /*!
     * Builder modifying the Blocks of a model, in particular their meshes
     */
    template < index_t dimension >
    class BlocksBuilder
    {
    public:
        void load_blocks( std::string_view directory );

        void load_blocks( const detail::InputFiles& files );

        /*!
         * Get a pointer to the builder of a Block mesh
         * @param[in] Block Block component to get the builder of
         */
        template < typename Mesh = SolidMesh< dimension > >
        [[nodiscard]] std::unique_ptr< typename Mesh::Builder >
            block_mesh_builder( const Block< dimension >& block )
        {
            auto& mesh =
                blocks_
                    .modifiable_block( block.id(),
                        typename Block< dimension >::BlocksBuilderKey{} )
                    .modifiable_mesh(
                        typename Block< dimension >::BlocksBuilderKey{} );
            return MeshBuilderFactory::create_mesh_builder<
                typename Mesh::Builder >( dynamic_cast< Mesh& >( mesh ) );
        }

        /*!
         * Set the name of the block and of its mesh
         */
        void set_block_name(
            const Block< dimension >& block, std::string_view name );

        void set_block_active( const Block< dimension >& block, bool active );

        [[nodiscard]] std::unique_ptr< SolidMesh< dimension > >
            steal_block_mesh( const Block< dimension >& block );

        template < template < typename > class Attribute, typename T >
        void create_blocks_attribute( std::string_view attribute_name,
            const uuid& attribute_id,
            AttributeValues< T > default_values,
            AttributeProperties properties )
        {
            for( const auto& block : blocks_.blocks() )
            {
                block.mesh()
                    .polyhedron_attribute_manager()
                    .template create_attribute< Attribute, T >( attribute_name,
                        attribute_id, default_values, properties );
            }
        }

    protected:
        explicit BlocksBuilder( Blocks< dimension >& blocks )
            : blocks_( blocks )
        {
        }

        [[nodiscard]] const uuid& create_block();

        [[nodiscard]] const uuid& create_block( const MeshImpl& impl );

        void create_block( uuid block_id );

        void create_block( uuid block_id, const MeshImpl& impl );

        void delete_block( const Block< dimension >& block );

        void set_block_mesh(
            const uuid& id, std::unique_ptr< SolidMesh< dimension > > mesh );

        [[nodiscard]] SolidMesh< dimension >& modifiable_block_mesh(
            const uuid& id );

    private:
        Blocks< dimension >& blocks_;
    };
    ALIAS_2D_AND_3D( BlocksBuilder );
} // namespace geode
