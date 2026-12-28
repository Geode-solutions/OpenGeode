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

#include <optional>
#include <utility>

#include <absl/types/span.h>

#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/passkey.hpp>
#include <geode/basic/pimpl.hpp>

#include <geode/model/common.hpp>
#include <geode/model/mixin/core/component_type.hpp>
#include <geode/model/representation/core/mapping.hpp>

namespace geode
{
    class AttributeManager;
    struct EdgeVertex;
    class RelationshipsBuilder;
    struct uuid;

    namespace detail
    {
        class InputFiles;
    } // namespace detail
} // namespace geode

namespace geode
{
    /*!
     * Relationships between the components of a model, each one linking two
     * components: boundary (a component bounds another one, its dual is
     * incidence), internal (a component lies inside another one without
     * bounding it, its dual is embedding) and item (a component belongs to a
     * collection, its dual is collection). Components are identified by their
     * uuid. Relationships are modified through RelationshipsBuilder
     */
    class opengeode_model_api Relationships
    {
        class Impl;

    public:
        PASSKEY( RelationshipsBuilder, RelationshipsBuilderKey /*key*/ );

    public:
        /*!
         * Range to iterate on all relations of one component
         */
        class opengeode_model_api RelationRangeIterator
        {
        public:
            RelationRangeIterator(
                const Relationships& relationships, const uuid& component_id );
            RelationRangeIterator( RelationRangeIterator&& other ) noexcept;
            RelationRangeIterator( const RelationRangeIterator& other );
            ~RelationRangeIterator();

            [[nodiscard]] bool operator!=(
                const RelationRangeIterator& /*unused*/ ) const;

            void operator++();

            [[nodiscard]] const ComponentID& operator*() const;

        private:
            const Impl* relationships_{ nullptr };
            const EdgeVertex* current_{ nullptr };
            const EdgeVertex* end_{ nullptr };
        };

        class opengeode_model_api RelationRange : public RelationRangeIterator
        {
        public:
            RelationRange(
                const Relationships& relationships, const uuid& component_id )
                : RelationRangeIterator( relationships, component_id )
            {
            }

            [[nodiscard]] const RelationRange& begin() const
            {
                return *this;
            }

            [[nodiscard]] const RelationRange& end() const
            {
                return *this;
            }
        };

        /*!
         * Range to iterate on all boundaries of one component
         */
        class opengeode_model_api BoundaryRangeIterator
        {
        public:
            BoundaryRangeIterator(
                const Relationships& relationships, const uuid& component_id );
            BoundaryRangeIterator( BoundaryRangeIterator&& other ) noexcept;
            BoundaryRangeIterator( const BoundaryRangeIterator& other );
            ~BoundaryRangeIterator();

            [[nodiscard]] bool operator!=(
                const BoundaryRangeIterator& /*unused*/ ) const;

            void operator++();

            [[nodiscard]] const ComponentID& operator*() const;

        private:
            const Impl* relationships_{ nullptr };
            const EdgeVertex* current_{ nullptr };
            const EdgeVertex* end_{ nullptr };
        };

        class opengeode_model_api BoundaryRange : public BoundaryRangeIterator
        {
        public:
            BoundaryRange(
                const Relationships& relationships, const uuid& component_id )
                : BoundaryRangeIterator( relationships, component_id )
            {
            }

            [[nodiscard]] const BoundaryRange& begin() const
            {
                return *this;
            }

            [[nodiscard]] const BoundaryRange& end() const
            {
                return *this;
            }
        };

        /*!
         * Range to iterate on all incidences of one component
         */
        class opengeode_model_api IncidenceRangeIterator
        {
        public:
            IncidenceRangeIterator(
                const Relationships& relationships, const uuid& component_id );
            IncidenceRangeIterator( IncidenceRangeIterator&& other ) noexcept;
            IncidenceRangeIterator( const IncidenceRangeIterator& other );
            ~IncidenceRangeIterator();

            [[nodiscard]] bool operator!=(
                const IncidenceRangeIterator& /*unused*/ ) const;

            void operator++();

            [[nodiscard]] const ComponentID& operator*() const;

        private:
            const Impl* relationships_{ nullptr };
            const EdgeVertex* current_{ nullptr };
            const EdgeVertex* end_{ nullptr };
        };

        class opengeode_model_api IncidenceRange : public IncidenceRangeIterator
        {
        public:
            IncidenceRange(
                const Relationships& relationships, const uuid& component_id )
                : IncidenceRangeIterator( relationships, component_id )
            {
            }

            [[nodiscard]] const IncidenceRange& begin() const
            {
                return *this;
            }

            [[nodiscard]] const IncidenceRange& end() const
            {
                return *this;
            }
        };

        /*!
         * Range to iterate on all internal components of one component
         */
        class opengeode_model_api InternalRangeIterator
        {
        public:
            InternalRangeIterator(
                const Relationships& relationships, const uuid& component_id );
            InternalRangeIterator( InternalRangeIterator&& other ) noexcept;
            InternalRangeIterator( const InternalRangeIterator& other );
            ~InternalRangeIterator();

            [[nodiscard]] bool operator!=(
                const InternalRangeIterator& /*unused*/ ) const;

            void operator++();

            [[nodiscard]] const ComponentID& operator*() const;

        private:
            const Impl* relationships_{ nullptr };
            const EdgeVertex* current_{ nullptr };
            const EdgeVertex* end_{ nullptr };
        };

        class opengeode_model_api InternalRange : public InternalRangeIterator
        {
        public:
            InternalRange(
                const Relationships& relationships, const uuid& component_id )
                : InternalRangeIterator( relationships, component_id )
            {
            }

            [[nodiscard]] const InternalRange& begin() const
            {
                return *this;
            }

            [[nodiscard]] const InternalRange& end() const
            {
                return *this;
            }
        };

        /*!
         * Range to iterate on all embeddings of one component
         */
        class opengeode_model_api EmbeddingRangeIterator
        {
        public:
            EmbeddingRangeIterator(
                const Relationships& relationships, const uuid& component_id );
            EmbeddingRangeIterator( EmbeddingRangeIterator&& other ) noexcept;
            EmbeddingRangeIterator( const EmbeddingRangeIterator& other );
            ~EmbeddingRangeIterator();

            [[nodiscard]] bool operator!=(
                const EmbeddingRangeIterator& /*unused*/ ) const;

            void operator++();

            [[nodiscard]] const ComponentID& operator*() const;

        private:
            const Impl* relationships_{ nullptr };
            const EdgeVertex* current_{ nullptr };
            const EdgeVertex* end_{ nullptr };
        };

        class opengeode_model_api EmbeddingRange : public EmbeddingRangeIterator
        {
        public:
            EmbeddingRange(
                const Relationships& relationships, const uuid& component_id )
                : EmbeddingRangeIterator( relationships, component_id )
            {
            }

            [[nodiscard]] const EmbeddingRange& begin() const
            {
                return *this;
            }

            [[nodiscard]] const EmbeddingRange& end() const
            {
                return *this;
            }
        };

        /*!
         * Range to iterate on all items of one component
         */
        class opengeode_model_api ItemRangeIterator
        {
        public:
            ItemRangeIterator(
                const Relationships& relationships, const uuid& component_id );
            ItemRangeIterator( ItemRangeIterator&& other ) noexcept;
            ItemRangeIterator( const ItemRangeIterator& other );
            ~ItemRangeIterator();

            [[nodiscard]] bool operator!=(
                const ItemRangeIterator& /*unused*/ ) const;

            void operator++();

            [[nodiscard]] const ComponentID& operator*() const;

        private:
            const Impl* relationships_{ nullptr };
            const EdgeVertex* current_{ nullptr };
            const EdgeVertex* end_{ nullptr };
        };

        class opengeode_model_api ItemRange : public ItemRangeIterator
        {
        public:
            ItemRange(
                const Relationships& relationships, const uuid& component_id )
                : ItemRangeIterator( relationships, component_id )
            {
            }

            [[nodiscard]] const ItemRange& begin() const
            {
                return *this;
            }

            [[nodiscard]] const ItemRange& end() const
            {
                return *this;
            }
        };

        /*!
         * Range to iterate on all collections of one component
         */
        class opengeode_model_api CollectionRangeIterator
        {
        public:
            CollectionRangeIterator(
                const Relationships& relationships, const uuid& component_id );
            CollectionRangeIterator( CollectionRangeIterator&& other ) noexcept;
            CollectionRangeIterator( const CollectionRangeIterator& other );
            ~CollectionRangeIterator();

            [[nodiscard]] bool operator!=(
                const CollectionRangeIterator& /*unused*/ ) const;

            void operator++();

            [[nodiscard]] const ComponentID& operator*() const;

        private:
            const Impl* relationships_{ nullptr };
            const EdgeVertex* current_{ nullptr };
            const EdgeVertex* end_{ nullptr };
        };

        class opengeode_model_api CollectionRange
            : public CollectionRangeIterator
        {
        public:
            CollectionRange(
                const Relationships& relationships, const uuid& component_id )
                : CollectionRangeIterator( relationships, component_id )
            {
            }

            [[nodiscard]] const CollectionRange& begin() const
            {
                return *this;
            }

            [[nodiscard]] const CollectionRange& end() const
            {
                return *this;
            }
        };

    public:
        /*!
         * Build empty Relationships
         */
        Relationships();
        Relationships( BITSERY );
        ~Relationships();

        [[nodiscard]] index_t nb_components_with_relations() const;

        [[nodiscard]] const ComponentID& component_with_relation(
            index_t relation_component_id ) const;

        [[nodiscard]] index_t nb_relations( const uuid& component_id ) const;

        [[nodiscard]] RelationRange relations( const uuid& component_id ) const;

        /*!
         * Return the number of boundaries of the component, i.e. of components
         * bounding it (the Corners of a Line, the Lines of a Surface, the
         * Surfaces of a Block); 0 if the uuid has no relationship
         */
        [[nodiscard]] index_t nb_boundaries( const uuid& component_id ) const;

        [[nodiscard]] BoundaryRange boundaries(
            const uuid& component_id ) const;

        /*!
         * Return the number of incidences of the component, i.e. of components
         * that it bounds (the Lines of a Corner, the Surfaces of a Line, the
         * Blocks of a Surface); 0 if the uuid has no relationship
         */
        [[nodiscard]] index_t nb_incidences( const uuid& component_id ) const;

        [[nodiscard]] IncidenceRange incidences(
            const uuid& component_id ) const;

        /*!
         * Return the number of internals of the component, i.e. of components
         * lying inside it without bounding it (a Corner inside a Line or a
         * Surface, a Line inside a Surface or a Block...); 0 if the uuid has no
         * relationship
         */
        [[nodiscard]] index_t nb_internals( const uuid& component_id ) const;

        [[nodiscard]] InternalRange internals( const uuid& component_id ) const;

        /*!
         * Return the number of embeddings of the component, i.e. of components
         * inside which it lies without bounding them; 0 if the uuid has no
         * relationship
         */
        [[nodiscard]] index_t nb_embeddings( const uuid& component_id ) const;

        [[nodiscard]] EmbeddingRange embeddings(
            const uuid& component_id ) const;

        /*!
         * Return the number of items of the collection component (ModelBoundary
         * or xxxCollection); 0 if the uuid has no relationship
         */
        [[nodiscard]] index_t nb_items( const uuid& component_id ) const;

        [[nodiscard]] ItemRange items( const uuid& component_id ) const;

        /*!
         * Return the number of collections (ModelBoundary or xxxCollection) the
         * component is an item of; 0 if the uuid has no relationship
         */
        [[nodiscard]] index_t nb_collections( const uuid& component_id ) const;

        [[nodiscard]] CollectionRange collections(
            const uuid& component_id ) const;

        /*!
         * Return true if the component boundary bounds the component incidence
         * (the order matters: it is false when called the other way round)
         */
        [[nodiscard]] bool is_boundary(
            const uuid& boundary, const uuid& incidence ) const;

        /*!
         * Return true if the component internal lies inside the component
         * embedding without bounding it (the order matters)
         */
        [[nodiscard]] bool is_internal(
            const uuid& internal, const uuid& embedding ) const;

        /*!
         * Return true if the component item belongs to the collection component
         * (the order matters)
         */
        [[nodiscard]] bool is_item(
            const uuid& item, const uuid& collection ) const;

        [[nodiscard]] AttributeManager& relation_attribute_manager() const;

        [[nodiscard]] std::optional< index_t > relation_index(
            const uuid& component_id1, const uuid& component_id2 ) const;

        [[nodiscard]] std::tuple< ComponentID, ComponentID >
            relation_from_index( index_t component_id ) const;

        void save_relationships( std::string_view directory ) const;

    public:
        /*!
         * Remove a component from the set of components registered by the
         * Relationships and all its associated relationships
         * @param[in] component_id Unique index of the component to remove
         */
        void remove_component(
            const uuid& component_id, RelationshipsBuilderKey /*key*/ );

        /*!
         * Remove several components from the set of components registered by
         * the Relationships and all their associated relationships
         * @param[in] component_ids Unique indices of the components to remove
         */
        void remove_components( absl::Span< const uuid > component_ids,
            RelationshipsBuilderKey /*key*/ );

        /*!
         * Add a new relationship of type boundary-incidence between two
         * components
         */
        index_t add_boundary_relation( const ComponentID& boundary,
            const ComponentID& incidence,
            RelationshipsBuilderKey /*key*/ );

        /*!
         * Add a new relationship of type internal-embedding between two
         * components
         */
        index_t add_internal_relation( const ComponentID& internal,
            const ComponentID& embedding,
            RelationshipsBuilderKey /*key*/ );

        /*!
         * Add a new relationship of type item-collection between two components
         */
        index_t add_item_in_collection( const ComponentID& item,
            const ComponentID& collection,
            RelationshipsBuilderKey /*key*/ );

        /*!
         * Remove a relationship between two components
         */
        void remove_relation( const uuid& component_id1,
            const uuid& component_id2,
            RelationshipsBuilderKey /*key*/ );

        /*!
         * Remove the relationships between several pairs of components
         */
        void remove_relations(
            absl::Span< const std::pair< uuid, uuid > > components,
            RelationshipsBuilderKey /*key*/ );

        void copy_relationships( const ModelCopyMapping& mapping,
            const Relationships& relationships,
            RelationshipsBuilderKey /*key*/ );

        void load_relationships(
            const detail::InputFiles& files, RelationshipsBuilderKey /*key*/ );

    protected:
        Relationships( Relationships&& other ) noexcept;
        Relationships& operator=( Relationships&& other ) noexcept;

    private:
        PImpl< Impl > impl_;
    };
} // namespace geode
