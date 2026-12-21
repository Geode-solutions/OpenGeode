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

#include <array>
#include <optional>
#include <vector>

#include <absl/container/inlined_vector.h>

#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/pimpl.hpp>
#include <geode/basic/range.hpp>

#include <geode/geometry/bounding_box.hpp>
#include <geode/geometry/common.hpp>
#include <geode/geometry/point.hpp>

namespace geode
{
    class AttributeManager;
} // namespace geode

namespace geode
{
    /*!
     * Adaptive octree (quadtree in 2D) covering an axis-aligned box. The box is
     * split into a grid of root cells (along each axis, round( side / smallest
     * side ) cells, at least 1), then each leaf can be refined into NB_CHILDREN
     * children. Cells have stable indices: roots first (axis 0 varying
     * fastest), then children appended by blocks of NB_CHILDREN each time a
     * leaf is refined; there is no coarsening. Each cell has an integer anchor
     * (its minimal corner) on the finest lattice: a cell at level L spans
     * 2^(max_depth() - L) lattice units along each axis
     *
     * The root cell length along an axis is side / nb, nb being the number
     * of root cells along this axis, so that the root cells fit the box
     * exactly and have an aspect ratio in [1, 2). All cells (roots, internal
     * cells and leaves) share the same indexing: root cells take indices 0 to
     * nb_roots - 1 in row-major order. Within a block of children, bit d of
     * the local child index (0 to NB_CHILDREN - 1) is set when the child is in
     * the upper half of its parent along axis d.
     *
     * The lattice uses B bits per axis: B = 21 in 3D and B = 31 in 2D, so that
     * the 64-bit locational code holds 1 sentinel bit plus B bits per axis.
     * The root grid uses root_bits = ceil( log2( max number of root cells
     * along an axis ) ) of these bits, so max_depth() = B - root_bits.
     * @note The finest cell size is about the largest domain side times
     * 2^-B, B being the number of bits per axis of the lattice (21 in 3D, 31
     * in 2D). Refining a cell at max_depth() throws. This structure bounds the
     * resolution, not the memory: refining everywhere down to max_depth() is
     * not possible in practice.
     */
    template < index_t dimension >
    class Octree
    {
        OPENGEODE_DISABLE_COPY( Octree );

    public:
        static constexpr index_t NB_CHILDREN{ 1u << dimension };
        /*!
         * Number of children of a cell touching one of its faces.
         */
        static constexpr index_t NB_FACE_CHILDREN{ 1u << ( dimension - 1 ) };

        /*!
         * With an axis, one of the 2 * dimension faces of a cell: the face of
         * minimal (lower) or maximal (upper) coordinate along the axis
         *
         * face_neighbor_leaves( cell, axis, side ) uses it to select the face
         * whose neighbors are returned: lower gives the leaves on the side of
         * decreasing coordinates, upper on the side of increasing coordinates.
         * Looping over every axis and both sides visits all the face neighbors
         * of a cell, e.g. to propagate values between adjacent leaves.
         */
        enum struct FACE_SIDE
        {
            lower,
            upper
        };

        /*!
         * Adjacency enforced by balance(): faces (leaves sharing a face, an
         * edge in 2D) or full (leaves sharing a face, an edge or a vertex)
         *
         * faces bounds the level jump across faces only, which is enough for
         * algorithms walking from leaf to leaf through faces:
         * face_neighbor_leaves() of a leaf then returns at most
         * NB_FACE_CHILDREN finer leaves. full also bounds the level jump along
         * edges and at vertices, for algorithms using these neighbors too.
         */
        enum struct BALANCE_TYPE
        {
            faces,
            full
        };

        /*!
         * Leaves returned by face_neighbor_leaves(), inline up to the
         * NB_FACE_CHILDREN finer leaves of a one-level-finer neighbor.
         */
        using FaceNeighbors = absl::InlinedVector< index_t, NB_FACE_CHILDREN >;

        /*!
         * Root cells returned by root_cells_intersecting(), inline up to
         * NB_CHILDREN cells (a box straddling one root corner).
         */
        using RootCells = absl::InlinedVector< index_t, NB_CHILDREN >;

        /*!
         * Create an empty octree (no cell)
         */
        Octree();

        /*!
         * Creates an octree covering the given box with only root cells.
         * @exception OpenGeodeException if a box side is smaller than or
         * equal to GLOBAL_EPSILON, or if the box is too elongated for the
         * lattice (max_depth() would be lower than 1).
         */
        explicit Octree( const BoundingBox< dimension >& bbox );
        Octree( Octree&& other ) noexcept;
        ~Octree();

        Octree& operator=( Octree&& other ) noexcept;

        /*!
         * Return the maximal level a cell can have (roots are at level 0)
         */
        [[nodiscard]] local_index_t max_depth() const;

        /*!
         * Return the number of cells, roots and refined cells included
         */
        [[nodiscard]] index_t nb_cells() const;

        /*!
         * Return the number of root cells along each axis
         */
        [[nodiscard]] const std::array< index_t, dimension >&
            nb_root_cells() const;

        [[nodiscard]] bool is_leaf( index_t cell ) const;

        [[nodiscard]] local_index_t level( index_t cell ) const;

        /*!
         * Parent cell, std::nullopt for a root cell.
         */
        [[nodiscard]] std::optional< index_t > parent( index_t cell ) const;

        /*!
         * Index of the first child, std::nullopt for a leaf.
         * The NB_CHILDREN children are contiguous: their indices are
         * [first_child, first_child + NB_CHILDREN). Bit d of
         * ( child - first_child ) is set when the child is in the upper half
         * of the cell along axis d.
         */
        [[nodiscard]] std::optional< index_t > children( index_t cell ) const;

        /*!
         * Bounding box of the cell. Coordinates are computed from lattice
         * values only, hence cells sharing a face have exactly the same face
         * coordinates. Faces on the domain upper border are exactly at the
         * input bounding box max.
         */
        [[nodiscard]] BoundingBox< dimension > cell_bounding_box(
            index_t cell ) const;

        [[nodiscard]] Point< dimension > cell_center( index_t cell ) const;

        /*!
         * Cell length along each axis: root cell length / 2^level.
         */
        [[nodiscard]] std::array< double, dimension > cell_lengths(
            index_t cell ) const;

        /*!
         * Minimal corner of the cell in the finest lattice.
         */
        [[nodiscard]] const std::array< index_t, dimension >& cell_anchor(
            index_t cell ) const;

        /*!
         * Return the cell with the given level and anchor, std::nullopt if it
         * does not exist (not created, level above max_depth(), anchor outside
         * the domain or not aligned on the cell size of this level)
         * @return std::nullopt if such a cell does not exist (not created,
         * level above max_depth(), anchor outside the domain or not aligned
         * on the cell size of this level).
         */
        [[nodiscard]] std::optional< index_t > cell( local_index_t level,
            const std::array< index_t, dimension >& anchor ) const;

        /*!
         * Return all the leaf cells, sorted by cell index
         */
        [[nodiscard]] std::vector< index_t > leaves() const;

        /*!
         * Leaf cells of the subtree of the given cell (the cell itself if
         * it is a leaf), in depth-first order, children in index order.
         */
        [[nodiscard]] std::vector< index_t > leaves( index_t cell ) const;

        /*!
         * Return the domain covered by the root cells: exactly the bounding box
         * given at construction
         */
        [[nodiscard]] BoundingBox< dimension > domain_bounding_box() const;

        /*!
         * Return the leaf containing the point, std::nullopt if the point is
         * outside domain_bounding_box() (no tolerance). Cells are closed: on a
         * face shared by several leaves, the leaf on the upper side is
         * returned, except on the domain upper border
         *
         * When the point lies on a face, edge or corner shared by several
         * leaves, the leaf on the upper side along each such axis is returned,
         * unless the point is on the upper border of the domain, in which case
         * the last leaf along this axis is returned.
         * @return std::nullopt if the point is outside domain_bounding_box()
         * (BoundingBox::contains semantics, no tolerance).
         */
        [[nodiscard]] std::optional< index_t > leaf_containing(
            const Point< dimension >& point ) const;

        /*!
         * Finds the root cells whose box intersects the given box.
         * Boxes are considered as closed (BoundingBox::intersects semantics,
         * no tolerance): a root touching the box only on a face, an edge or
         * a corner is returned. The cost is proportional to the number of
         * returned roots, not to the total number of roots.
         * @pre The box coordinates are finite (no NaN nor infinity).
         * @return Root cell indices in increasing order (row-major, axis 0
         * varying fastest). Empty if the box does not intersect
         * domain_bounding_box() or if the octree is empty.
         */
        [[nodiscard]] RootCells root_cells_intersecting(
            const BoundingBox< dimension >& box ) const;

        /*!
         * Depth-first traversal of the tree, starting from the roots in index
         * order, children in index order.
         * @param[in] filter Functor called on each visited cell as
         * bool filter( index_t cell, const BoundingBox< dimension >& box );
         * if it returns false, the cell and its subtree are skipped.
         * @param[in] action Functor called on each leaf accepted by the
         * filter as void action( index_t leaf ).
         */
        template < typename Filter, typename Action >
        void traverse( Filter&& filter, Action&& action ) const;

        /*!
         * Splits a leaf into NB_CHILDREN children, appended at the end of
         * the cell vector. All cell attribute values of the leaf are copied
         * to its children.
         * @return Index of the first child.
         * @exception OpenGeodeException if the cell is not a leaf or is
         * already at max_depth().
         */
        index_t refine( index_t leaf );

        /*!
         * Leaves sharing a part (with positive measure) of the given face of
         * the cell, found by lattice lookups only (no geometry).
         * The cell may be a leaf or an internal cell: in both cases, the
         * returned leaves are outside the cell and touch the given face:
         * - the same-size leaf on the other side of the face if it exists,
         * - else the coarser leaf containing the neighboring region if this
         * region is not refined down to the cell level,
         * - else all the finer leaves (at any depth) touching the face, in
         * depth-first order, children in index order.
         * @return Empty on the domain border.
         */
        [[nodiscard]] FaceNeighbors face_neighbor_leaves(
            index_t cell, local_index_t axis, FACE_SIDE side ) const;

        /*!
         * Refine leaves until any two adjacent leaves (adjacency given by type)
         * differ by at most one level. Existing indices are unchanged, new
         * cells inherit attribute values as in refine(); the result is
         * deterministic
         *
         * This is a 2:1 balance: only coarser leaves are refined, never
         * coarsened, and new cells are appended. Leaves are processed in a FIFO
         * queue seeded in index order, hence the determinism.
         */
        void balance( BALANCE_TYPE type );

        /*!
         * Return the manager of the attributes on all the cells (refined cells
         * included); refine() copies the values of a leaf to its children
         */
        [[nodiscard]] AttributeManager& cell_attribute_manager() const;

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& serializer );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_2D_AND_3D( Octree );
} // namespace geode

namespace geode
{
    template < index_t dimension >
    template < typename Filter, typename Action >
    void Octree< dimension >::traverse( Filter&& filter, Action&& action ) const
    {
        if( nb_cells() == 0 )
        {
            return;
        }
        index_t nb_roots{ 1 };
        for( const auto nb : nb_root_cells() )
        {
            nb_roots *= nb;
        }
        std::vector< index_t > to_visit;
        to_visit.reserve( nb_roots );
        for( const auto root : Range{ nb_roots } )
        {
            to_visit.push_back( nb_roots - 1 - root );
        }
        while( !to_visit.empty() )
        {
            const auto cell = to_visit.back();
            to_visit.pop_back();
            if( !filter( cell, cell_bounding_box( cell ) ) )
            {
                continue;
            }
            const auto first_child = children( cell );
            if( !first_child )
            {
                action( cell );
                continue;
            }
            for( const auto child : Range{ NB_CHILDREN } )
            {
                to_visit.push_back(
                    first_child.value() + NB_CHILDREN - 1 - child );
            }
        }
    }
} // namespace geode
