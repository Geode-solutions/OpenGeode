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

#include <geode/model/representation/io/geode/geode_wire_output.hpp>

#include <filesystem>
#include <string>
#include <vector>

#include <async++.h>

#include <geode/basic/uuid.hpp>
#include <geode/basic/zip_file.hpp>

#include <geode/model/representation/core/wire.hpp>

namespace geode
{
    void OpenGeodeWireOutput::save_wire_files(
        const Wire& wire, std::string_view directory ) const
    {
        const detail::ScopedLoggerLevel scoped_level{ Logger::LEVEL::warning };
        async::parallel_invoke(
            [&directory, &wire] {
                wire.save_identifier( directory );
            },
            [&directory, &wire] {
                wire.save_relationships( directory );
            },
            [&directory, &wire] {
                wire.save_unique_vertices( directory );
            },
            [&directory, &wire] {
                wire.save_corners( directory );
                wire.save_lines( directory );
            },
            [&directory, &wire] {
                wire.save_model_boundaries( directory );
                wire.save_corner_collections( directory );
                wire.save_line_collections( directory );
            } );
    }

    void OpenGeodeWireOutput::archive_wire_files(
        const ZipFile& zip_writer ) const
    {
        for( const auto& file :
            std::filesystem::directory_iterator( zip_writer.directory() ) )
        {
            zip_writer.archive_file( file.path().string() );
        }
    }

    std::vector< std::string > OpenGeodeWireOutput::write(
        const Wire& wire ) const
    {
        ZipFile zip_writer{ filename(), uuid{}.string() };
        save_wire_files( wire, zip_writer.directory() );
        archive_wire_files( zip_writer );
        zip_writer.finalize();
        return { to_string( filename() ) };
    }
} // namespace geode
