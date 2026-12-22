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
#include <string_view>
#include <vector>

#include <absl/algorithm/container.h>

#include <geode/basic/common.hpp>
#include <geode/basic/io.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/percentage.hpp>

namespace geode
{
    /*!
     * File used together with a main file when loading it
     */
    struct AdditionalFile
    {
        /*!
         * Describe an additional file by its name and whether it is missing on
         * disk
         */
        AdditionalFile( std::string filename_in, bool is_missing_in )
            : filename{ std::move( filename_in ) }, is_missing{ is_missing_in }
        {
        }

        /*!
         * Path of the file
         */
        std::string filename;
        /*!
         * true if the file does not exist
         */
        bool is_missing;
    };

    /*!
     * Optional and mandatory additional files of a file format
     */
    struct AdditionalFiles
    {
        /*!
         * Return true if at least one additional file, optional or mandatory,
         * is missing
         */
        [[nodiscard]] bool has_additional_files() const
        {
            const auto check_missing = []( const auto& file ) {
                return file.is_missing;
            };
            return absl::c_find_if( optional_files, check_missing )
                       != optional_files.end()
                   || absl::c_find_if( mandatory_files, check_missing )
                          != mandatory_files.end();
        }

        /*!
         * Additional files which can be absent
         */
        std::vector< AdditionalFile > optional_files;
        /*!
         * Additional files required to load the main file
         */
        std::vector< AdditionalFile > mandatory_files;
    };

    template < typename Object, typename... Args >
    class Input : public IOFile
    {
    public:
        using InputData = Object;

        [[nodiscard]] virtual AdditionalFiles additional_files() const = 0;

        [[nodiscard]] virtual index_t object_priority() const = 0;

        [[nodiscard]] virtual Percentage is_loadable() const = 0;

        [[nodiscard]] virtual std::vector< Object > read(
            const Args&... args ) = 0;

        /*!
         * Read the objects from the content of the file, already in memory
         * (e.g. an entry of an archive), instead of opening the file: the
         * filename only names the content in messages.
         * @param[out] objects Receives the objects read (only when returning
         * true).
         * @return false if this input can only read files: the caller then
         * calls read() on a file holding the content.
         */
        [[nodiscard]] virtual bool read_bytes( ByteSpan /*content*/,
            std::vector< Object >& /*objects*/,
            const Args&... /*args*/ )
        {
            return false;
        }

        ~Input()
        {
            if( inspect_required_ )
            {
                geode::Logger::warning(
                    "[Input] The file loader notified INCONSISTENCIES in the "
                    "given data file. In consequence, the loaded structure is "
                    "likely BROKEN, and there is NO GUARANTEE that any further "
                    "operation will work on it without repairing it first. We "
                    "highly recommend inspecting the data to make sure these "
                    "inconsistencies do not impact your following work. To do "
                    "so, you can for example use the Open-Source "
                    "OpenGeode-Inspector or the online free tool: "
                    "https://geode-solutions.com/tools/validity_checker" );
            }
        }

    protected:
        explicit Input( std::string_view filename ) : IOFile( filename ) {}

        void need_to_inspect_result()
        {
            inspect_required_ = true;
        }

    private:
        bool inspect_required_{ false };
    };

    /*!
     * Extract the single object loaded from a file.
     * @param[in] objects Objects returned by a load function.
     * @param[in] filename Path to the loaded file, used in the error message.
     * @exception OpenGeodeException if the file does not hold exactly one
     * object.
     */
    template < typename Object >
    [[nodiscard]] Object load_one(
        std::vector< Object >&& objects, std::string_view filename )
    {
        OpenGeodeBasicException::check_exception( objects.size() == 1, nullptr,
            OpenGeodeException::TYPE::data, "[load_one] File \"", filename,
            "\" holds ", objects.size(), " objects, expected exactly one" );
        return std::move( objects.front() );
    }
} // namespace geode
