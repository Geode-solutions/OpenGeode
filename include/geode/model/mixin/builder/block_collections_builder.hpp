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

#include <geode/model/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( BlockCollection );
    FORWARD_DECLARATION_DIMENSION_CLASS( BlockCollections );

    struct uuid;

    namespace detail
    {
        class InputFiles;
    } // namespace detail
} // namespace geode

namespace geode
{
    /*!
     * Builder modifying the BlockCollections of a model
     */
    template < index_t dimension >
    class BlockCollectionsBuilder
    {
    public:
        void load_block_collections( std::string_view directory );

        void load_block_collections( const detail::InputFiles& files );

        /*!
         * Set the name of the block collection
         */
        void set_block_collection_name(
            const BlockCollection< dimension >& block_collection,
            std::string_view name );

        void set_block_collection_active(
            const BlockCollection< dimension >& block_collection, bool active );

    protected:
        explicit BlockCollectionsBuilder(
            BlockCollections< dimension >& collections )
            : block_collections_( collections )
        {
        }

        [[nodiscard]] const uuid& create_block_collection();

        void create_block_collection( uuid block_collection_id );

        void delete_block_collection(
            const BlockCollection< dimension >& collection );

    private:
        BlockCollections< dimension >& block_collections_;
    };
    ALIAS_2D_AND_3D( BlockCollectionsBuilder );
} // namespace geode
