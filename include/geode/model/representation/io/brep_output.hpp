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

#include <geode/model/common.hpp>

namespace geode
{
    class BRep;
} // namespace geode

namespace geode
{
    /*!
     * Save the BRep in the file, whose extension selects the format, and return
     * the list of the written files
     * @param[in] brep BRep to save.
     * @param[in] filename Path to the file where save the BRep.
     * @exception OpenGeodeException if the format is not supported or the file
     * cannot be written
     * @exception OperationCancelled if a cancellation has been requested:
     * the save stops at a progress step and may leave an incomplete file.
     */
    std::vector< std::string > opengeode_model_api save_brep(
        const BRep& brep, std::string_view filename );

    class BRepOutput : public Output< BRep >
    {
    protected:
        explicit BRepOutput( std::string_view filename )
            : Output< BRep >{ filename }
        {
        }
    };

    /*!
     * Return true if the BRep can be saved in the file format given by the
     * filename
     */
    [[nodiscard]] bool opengeode_model_api is_brep_saveable(
        const BRep& brep, std::string_view filename );

    using BRepOutputFactory =
        Factory< std::string, BRepOutput, std::string_view >;
} // namespace geode
