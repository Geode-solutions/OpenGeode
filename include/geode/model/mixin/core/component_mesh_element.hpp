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

#include <geode/mesh/core/mesh_element.hpp>

#include <geode/model/common.hpp>
#include <geode/model/mixin/core/component_type.hpp>

namespace geode
{
    /*!
     * Identify an element (an edge, a polygon, a polyhedron...) of the mesh of
     * a model component by the component and the element index in its mesh
     */
    struct ComponentMeshElement
    {
        /*!
         * Build an identifier with an undefined ComponentID (type 'undefined'
         * and a newly generated uuid) and an invalid index (NO_ID)
         */
        ComponentMeshElement() = default;

        /*!
         * Build the identifier of the element element_id of the mesh of the
         * component
         */
        ComponentMeshElement(
            ComponentID component_id_in, index_t element_id_in )
            : component_id( std::move( component_id_in ) ),
              element_id( element_id_in )
        {
        }

        /*!
         * Return the MeshElement of this element: the uuid of the component
         * (also the uuid of its mesh) and the element index
         */
        [[nodiscard]] MeshElement mesh_element() const
        {
            return { component_id.id, element_id };
        }

        [[nodiscard]] bool operator==( const ComponentMeshElement& other ) const
        {
            return component_id == other.component_id
                   && element_id == other.element_id;
        }

        [[nodiscard]] bool operator!=( const ComponentMeshElement& other ) const
        {
            return component_id != other.component_id
                   || element_id != other.element_id;
        }

        template < typename Archive >
        void serialize( Archive& serializer )
        {
            serializer.ext(
                *this, Growable< Archive, ComponentMeshElement >{
                           { []( Archive& archive, ComponentMeshElement& cme ) {
                               archive.object( cme.component_id );
                               archive.value4b( cme.element_id );
                           } } } );
        }

        [[nodiscard]] std::string string() const
        {
            return absl::StrCat(
                "[", component_id.string(), " ", element_id, "]" );
        }

        /*!
         * Component whose mesh holds the element
         */
        ComponentID component_id;
        /*!
         * Index of the element in the mesh of the component
         */
        index_t element_id{ NO_ID };
    };
} // namespace geode

namespace std
{
    template <>
    struct opengeode_model_api hash< geode::ComponentMeshElement >
    {
        size_t operator()( const geode::ComponentMeshElement& cme ) const;
    };
} // namespace std