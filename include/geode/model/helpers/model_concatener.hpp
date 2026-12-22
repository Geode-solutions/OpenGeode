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

#include <geode/basic/pimpl.hpp>

#include <geode/model/representation/core/mapping.hpp>

namespace geode
{
    class BRep;
    class Section;
} // namespace geode

namespace geode
{
    /*!
     * Add the content of other models to a model (BRepConcatener,
     * SectionConcatener)
     */
    template < typename Model >
    class ModelConcatener
    {
    public:
        /*!
         * Build a concatener adding to the model
         */
        explicit ModelConcatener( Model& model );

        ~ModelConcatener();

        /*!
         * Copy all the components of other_model into the model with new uuids,
         * together with their geometry and relationships, and return the
         * ModelCopyMapping from the uuids of other_model to the new ones
         * @param[in] other_model The model to copy. It must not be the model
         * itself.
         * @return The mapping from the components of other_model to their
         * copies.
         * @exception OpenGeodeException if other_model is the model itself
         * (data error)
         */
        ModelCopyMapping concatenate( const Model& other_model );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };

    using BRepConcatener = ModelConcatener< BRep >;
    using SectionConcatener = ModelConcatener< Section >;
} // namespace geode