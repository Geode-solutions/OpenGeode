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

#include <exception>
#include <filesystem>
#include <memory>
#include <string_view>
#include <vector>

#include <absl/strings/ascii.h>
#include <absl/strings/str_cat.h>
#include <absl/strings/str_join.h>

#include <geode/basic/detail/input_files.hpp>
#include <geode/basic/filename.hpp>
#include <geode/basic/identifier.hpp>
#include <geode/basic/identifier_builder.hpp>
#include <geode/basic/io.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/progress_logger.hpp>
#include <geode/basic/timer.hpp>

namespace geode::detail
{
    template < typename Factory >
    [[nodiscard]] std::unique_ptr< typename Factory::BaseClass >
        geode_object_input_reader( std::string_view& filename )
    {
        filename = absl::StripAsciiWhitespace( filename );
        const auto extension = lowercase_extension( filename );
        OpenGeodeBasicException::check_exception(
            Factory::has_creator( extension ), nullptr,
            OpenGeodeException::TYPE::data, "Unknown extension \"", extension,
            "\" for file \"", filename, "\". Available extensions: ",
            absl::StrJoin( Factory::list_creators(), ", " ),
            ". Other formats may be provided by IO libraries, which must be "
            "initialized (or imported in Python) first" );
        return Factory::create(
            extension, expand_predefined_folders( filename ) );
    }

    /*!
     * Load the objects of a file with the input registered for its
     * extension, reported by a debug ProgressLogger "Loading <type>" of one
     * step, completed once the file is read.
     */
    template < typename Factory, typename... Args >
    [[nodiscard]] std::vector< typename Factory::BaseClass::InputData >
        geode_object_input_impl(
            std::string_view type, std::string_view filename, Args... args )
    {
        const Timer timer;
        ProgressLogger logger{ Logger::LEVEL::debug,
            absl::StrCat( "Loading ", type ), 1 };
        auto input = geode_object_input_reader< Factory >( filename );
        OpenGeodeBasicException::check_exception(
            std::filesystem::exists(
                std::filesystem::u8path( to_string( input->filename() ) ) ),
            nullptr, OpenGeodeException::TYPE::data, "[", type, "] File \"",
            filename, "\" does not exist" );
        auto objects = input->read( std::forward< Args >( args )... );
        logger.increment();
        OpenGeodeBasicException::check_exception( !objects.empty(), nullptr,
            OpenGeodeException::TYPE::data, "[", type,
            "] No object found in file \"", filename, "\"" );
        Logger::info( type, " loaded from ", filename, " in ", timer.duration(),
            " (", objects.size(),
            objects.size() == 1 ? " object)" : " objects)" );
        return objects;
    }

    /*!
     * Load the objects of one of the given files with the input registered
     * for its extension: from its content in memory when the input supports
     * it, otherwise from the file on disk (written to a temporary directory
     * if the files are not in a directory).
     */
    template < typename Factory, typename... Args >
    [[nodiscard]] std::vector< typename Factory::BaseClass::InputData >
        geode_object_input_from_files( std::string_view type,
            const InputFiles& files,
            std::string_view name,
            const Args&... args )
    {
        const Timer timer;
        const auto location = files.location( name );
        const auto extension = lowercase_extension( name );
        OpenGeodeBasicException::check_exception(
            Factory::has_creator( extension ), nullptr,
            OpenGeodeException::TYPE::data, "Unknown extension \"", extension,
            "\" for file \"", location, "\". Available extensions: ",
            absl::StrJoin( Factory::list_creators(), ", " ),
            ". Other formats may be provided by IO libraries, which must be "
            "initialized (or imported in Python) first" );
        auto objects = [&] {
            const auto content = files.content( name );
            auto input = Factory::create( extension, location );
            std::vector< typename Factory::BaseClass::InputData > from_bytes;
            if( input->read_bytes( content.span(), from_bytes, args... ) )
            {
                return from_bytes;
            }
            if( const auto path = files.path( name ) )
            {
                return Factory::create( extension, path.value() )
                    ->read( args... );
            }
            const TemporaryFile file{ name, content.span() };
            return Factory::create( extension, file.path() )->read( args... );
        }();
        OpenGeodeBasicException::check_exception( !objects.empty(), nullptr,
            OpenGeodeException::TYPE::data, "[", type,
            "] No object found in file \"", location, "\"" );
        Logger::info( type, " loaded from ", location, " in ", timer.duration(),
            " (", objects.size(),
            objects.size() == 1 ? " object)" : " objects)" );
        return objects;
    }

    template < typename Exception,
        typename Factory,
        typename... ParentFactories,
        typename... ParentTypes >
    [[noreturn]] void throw_geode_object_input_exception( std::string_view type,
        std::string_view filename,
        const std::exception& exception,
        const ParentTypes&... parent_types )
    {
        Logger::error( exception.what() );
        print_available_extensions_if_unknown< Factory, ParentFactories... >(
            type, filename, parent_types... );
        throw Exception{ nullptr, OpenGeodeException::TYPE::data,
            "Cannot load ", type, " from file: ", filename, ": ",
            exception.what() };
    }

    inline void add_to_message( std::string& message,
        geode::index_t nb_components,
        std::string_view component_text )
    {
        if( nb_components > 0 )
        {
            absl::StrAppend( &message, nb_components, component_text );
        }
    }
} // namespace geode::detail
