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

#include <string>
#include <string_view>
#include <vector>

#include <geode/basic/factory.hpp>
#include <geode/basic/output.hpp>

#include <geode/mesh/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( HybridSolid );
} // namespace geode

namespace geode
{
    /*!
     * Save the hybrid solid in the file, whose extension selects the format,
     * and return the list of the written files
     * @param[in] hybrid_solid HybridSolid to save.
     * @param[in] filename Path to the file where save the HybridSolid.
     * @exception OpenGeodeException if the format is not supported or the file
     * cannot be written
     * @exception OperationCancelled if a cancellation has been requested:
     * the save stops at a progress step and may leave an incomplete file.
     */
    template < index_t dimension >
    std::vector< std::string > save_hybrid_solid(
        const HybridSolid< dimension >& hybrid_solid,
        std::string_view filename );

    template < index_t dimension >
    class HybridSolidOutput : public Output< HybridSolid< dimension > >
    {
        OPENGEODE_TEMPLATE_ASSERT_3D( dimension );

    protected:
        explicit HybridSolidOutput( std::string_view filename )
            : Output< HybridSolid< dimension > >{ filename }
        {
        }
    };
    ALIAS_3D( HybridSolidOutput );

    /*!
     * Return true if the hybrid solid can be saved in the file format given by
     * the filename
     */
    template < index_t dimension >
    [[nodiscard]] bool is_hybrid_solid_saveable(
        const HybridSolid< dimension >& hybrid_solid,
        std::string_view filename );

    template < index_t dimension >
    using HybridSolidOutputFactory = Factory< std::string,
        HybridSolidOutput< dimension >,
        std::string_view >;
    ALIAS_3D( HybridSolidOutputFactory );
} // namespace geode
