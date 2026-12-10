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

#include <absl/container/inlined_vector.h>
#include <absl/types/span.h>

#include <geode/basic/pimpl.hpp>

#include <geode/geometry/frame.hpp>

namespace geode
{
    namespace detail
    {
        /*!
         * Merge the colocated vertices of several meshes into a new mesh.
         * CRSs: the merged mesh keeps the CRSs common to every merged mesh
         * with at least one vertex (same name, same dimension); a merged
         * vertex takes the CRS values of its first source vertex (see
         * vertex_origins). The merged points (main active CRS of the merged
         * mesh) are the points of the source meshes in their main active CRS.
         * If every merged mesh has the same main active CRS S named
         * otherwise than the merged mesh main active CRS T ("points"), S is
         * copied and becomes the merged main active CRS, and T takes the
         * values of the source CRSs named T if they are common (it keeps the
         * merged points otherwise). If the merged meshes disagree on their
         * main active CRS, T stays active with the merged points and no
         * source CRS named T is copied (see
         * internal::copy_common_coordinate_reference_systems).
         */
        template < typename Mesh >
        class VertexMerger
        {
        public:
            using Builder = typename Mesh::Builder;

            struct VertexOrigin
            {
                VertexOrigin( index_t mesh_in, index_t vertex_in )
                    : mesh( mesh_in ), vertex( vertex_in )
                {
                }

                index_t mesh;
                index_t vertex;
            };
            using VertexOrigins = absl::InlinedVector< VertexOrigin, 1 >;

            [[nodiscard]] index_t vertex_in_merged(
                index_t mesh, index_t vertex ) const;

            [[nodiscard]] const VertexOrigins& vertex_origins(
                index_t vertex ) const;

        protected:
            VertexMerger(
                absl::Span< const std::reference_wrapper< const Mesh > >
                    meshes );

            VertexMerger( VertexMerger&& ) noexcept;
            ~VertexMerger();

            [[nodiscard]] absl::Span<
                const std::reference_wrapper< const Mesh > >
                meshes() const;

            [[nodiscard]] const Mesh& mesh() const;

            [[nodiscard]] std::unique_ptr< Mesh > steal_mesh();

            [[nodiscard]] Builder& builder();

            void create_points( double epsilon );

            void create_points( const Frame< Mesh::dim >& epsilons_frame );

        private:
            IMPLEMENTATION_MEMBER( impl_ );
        };
    } // namespace detail
} // namespace geode
