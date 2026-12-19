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

#include <geode/model/representation/io/geode/geode_brep_output.hpp>

#include <string>
#include <vector>

#include <async++.h>

#include <geode/basic/progress_logger.hpp>
#include <geode/basic/uuid.hpp>
#include <geode/basic/zip_file.hpp>

#include <geode/model/representation/core/brep.hpp>

namespace geode
{
    void OpenGeodeBRepOutput::archive_brep_files(
        const ZipFile& zip_writer ) const
    {
        zip_writer.archive_directory();
    }

    void OpenGeodeBRepOutput::save_brep_files(
        const BRep& brep, std::string_view directory ) const
    {
        const detail::ScopedLoggerLevel scoped_level{ Logger::LEVEL::warning };
        // One step per task of the parallel_invoke below: keep them in sync
        constexpr index_t NB_FILE_GROUPS{ 13 };
        ProgressLogger logger{ Logger::LEVEL::debug, "Saving model components",
            NB_FILE_GROUPS };
        async::parallel_invoke(
            [&directory, &brep, &logger] {
                brep.save_identifier( directory );
                logger.increment();
            },
            [&directory, &brep, &logger] {
                brep.save_relationships( directory );
                logger.increment();
            },
            [&directory, &brep, &logger] {
                brep.save_unique_vertices( directory );
                logger.increment();
            },
            [&directory, &brep, &logger] {
                brep.save_physical_properties( directory );
                logger.increment();
            },
            [&directory, &brep, &logger] {
                brep.save_corners( directory );
                logger.increment();
            },
            [&directory, &brep, &logger] {
                brep.save_lines( directory );
                logger.increment();
            },
            [&directory, &brep, &logger] {
                brep.save_surfaces( directory );
                logger.increment();
            },
            [&directory, &brep, &logger] {
                brep.save_blocks( directory );
                logger.increment();
            },
            [&directory, &brep, &logger] {
                brep.save_model_boundaries( directory );
                logger.increment();
            },
            [&directory, &brep, &logger] {
                brep.save_corner_collections( directory );
                logger.increment();
            },
            [&directory, &brep, &logger] {
                brep.save_line_collections( directory );
                logger.increment();
            },
            [&directory, &brep, &logger] {
                brep.save_surface_collections( directory );
                logger.increment();
            },
            [&directory, &brep, &logger] {
                brep.save_block_collections( directory );
                logger.increment();
            } );
    }

    std::vector< std::string > OpenGeodeBRepOutput::write(
        const BRep& brep ) const
    {
        ZipFile zip_writer{ filename(), uuid{}.string() };
        save_brep_files( brep, zip_writer.directory() );
        archive_brep_files( zip_writer );
        zip_writer.finalize();
        return { to_string( filename() ) };
    }
} // namespace geode
