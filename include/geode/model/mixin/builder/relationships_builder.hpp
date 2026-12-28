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

#include <utility>

#include <absl/types/span.h>

#include <geode/model/common.hpp>
#include <geode/model/mixin/core/relationships.hpp>

namespace geode::detail
{
    class InputFiles;
} // namespace geode::detail

namespace geode
{
    /*!
     * Builder modifying the Relationships of a model
     */
    class opengeode_model_api RelationshipsBuilder
    {
    public:
        /*!
         * Build a builder of the given Relationships
         */
        explicit RelationshipsBuilder( Relationships& relationships );

        /*!
         * Remove the uuid from the Relationships together with all its
         * relations; nothing happens if it has none. The component itself is
         * not deleted
         * @param[in] component_id Unique index of the component to remove
         */
        void unregister_component( const uuid& component_id );

        /*!
         * Remove several components from the set of components registered by
         * the Relationships and all their associated relationships
         * @param[in] component_ids Unique indices of the components to remove
         */
        void unregister_components( absl::Span< const uuid > component_ids );

        /*!
         * Add a boundary-incidence relation: boundary bounds incidence. Return
         * the index of the relation; if the two components are already related,
         * log a warning and return the index of the existing relation, left
         * unchanged
         */
        index_t add_boundary_relation(
            const ComponentID& boundary, const ComponentID& incidence );

        /*!
         * Add an internal-embedding relation: internal lies inside embedding.
         * Return the index of the relation; if the two components are already
         * related, log a warning and return the index of the existing relation,
         * left unchanged
         */
        index_t add_internal_relation(
            const ComponentID& internal, const ComponentID& embedding );

        /*!
         * Add an item-collection relation: item belongs to collection. Return
         * the index of the relation; if the two components are already related,
         * log a warning and return the index of the existing relation, left
         * unchanged
         */
        index_t add_item_in_collection(
            const ComponentID& item, const ComponentID& collection );

        /*!
         * Remove the relation between the two components, whatever its type and
         * the order of the arguments; nothing happens if they are not related
         */
        void remove_relation(
            const uuid& component_id1, const uuid& component_id2 );

        /*!
         * Remove the relation between the two components of each pair,
         * whatever its type and their order; pairs of components which are not
         * related are ignored. Faster than removing the relations one by one
         * @param[in] components Pairs of unique indices of related components
         */
        void remove_relations(
            absl::Span< const std::pair< uuid, uuid > > components );

        void copy_relationships( const ModelCopyMapping& mapping,
            const Relationships& relationships );

        void load_relationships( std::string_view directory );

        void load_relationships( const detail::InputFiles& files );

    private:
        Relationships& relationships_;
    };
} // namespace geode