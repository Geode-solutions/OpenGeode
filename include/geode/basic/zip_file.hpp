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

#include <string_view>

#include <absl/types/span.h>

#include <geode/basic/common.hpp>

#include <geode/basic/pimpl.hpp>

namespace geode
{
    class opengeode_basic_api ZipFile
    {
    public:
        ZipFile(
            std::string_view file, std::string_view archive_temp_filename );
        ~ZipFile();

        void archive_files( absl::Span< const std::string_view > files ) const;

        void archive_file( std::string_view file ) const;

        /*!
         * Archive all the files present in the ZipFile directory.
         */
        void archive_directory() const;

        [[nodiscard]] std::string directory() const;

        /*!
         * Write the archive to its final location.
         * Called by the destructor if not done before, unless an exception is
         * being thrown, in which case the archive is discarded and any
         * existing file is left untouched.
         * @exception OpenGeodeException if the archive cannot be written.
         */
        void finalize();

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };

    class opengeode_basic_api UnzipFile
    {
    public:
        UnzipFile(
            std::string_view file, std::string_view unarchive_temp_filename );
        ~UnzipFile();

        void extract_all() const;

        [[nodiscard]] std::string directory() const;

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };

    [[nodiscard]] bool opengeode_basic_api is_zip_file( std::string_view file );
} // namespace geode