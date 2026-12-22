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
    FORWARD_DECLARATION_DIMENSION_CLASS( LineCollection );
    FORWARD_DECLARATION_DIMENSION_CLASS( LineCollections );

    struct uuid;

    namespace detail
    {
        class InputFiles;
    } // namespace detail
} // namespace geode

namespace geode
{
    /*!
     * Builder modifying the LineCollections of a model
     */
    template < index_t dimension >
    class LineCollectionsBuilder
    {
    public:
        void load_line_collections( std::string_view directory );

        void load_line_collections( const detail::InputFiles& files );

        /*!
         * Set the name of the line collection
         */
        void set_line_collection_name(
            const LineCollection< dimension >& line_collection,
            std::string_view name );

        void set_line_collection_active(
            const LineCollection< dimension >& line_collection, bool active );

    protected:
        explicit LineCollectionsBuilder(
            LineCollections< dimension >& collections )
            : line_collections_( collections )
        {
        }

        [[nodiscard]] const uuid& create_line_collection();

        void create_line_collection( uuid line_collection_id );

        void delete_line_collection(
            const LineCollection< dimension >& collection );

    private:
        LineCollections< dimension >& line_collections_;
    };
    ALIAS_1D_AND_2D_AND_3D( LineCollectionsBuilder );
} // namespace geode
