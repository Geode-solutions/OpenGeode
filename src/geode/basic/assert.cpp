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

#include <geode/basic/assert.hpp>

#include <cassert>

#include <geode/basic/library.hpp>
#include <geode/basic/logger.hpp>

namespace
{
    void log_current_exception()
    {
        try
        {
            throw;
        }
        catch( const geode::OperationCancelled& cancelled )
        {
            geode::Logger::info( cancelled.what() );
        }
        catch( const std::exception& exception )
        {
            geode::Logger::critical( geode::exception_string( exception ) );
        }
        catch( ... )
        {
            geode::Logger::critical( "Unknown exception" );
        }
    }
} // namespace

namespace geode
{
    OpenGeodeException::OpenGeodeException( const OpenGeodeException& other )
        : std::runtime_error{ other },
          type_{ other.type_ },
          project_{ other.project_ },
          library_{ other.library_ },
          data_{ other.data_ },
          parent_{ other.parent_ ? std::make_unique< OpenGeodeException >(
                                       *other.parent_ )
                                 : nullptr }
    {
    }

    OpenGeodeException& OpenGeodeException::operator=(
        const OpenGeodeException& other )
    {
        *this = OpenGeodeException{ other };
        return *this;
    }

    OpenGeodeException::~OpenGeodeException() noexcept = default;

    std::string_view OpenGeodeException::type_name() const
    {
        if( type_ == geode::OpenGeodeException::TYPE::data )
        {
            return "Data";
        }
        if( type_ == geode::OpenGeodeException::TYPE::internal )
        {
            return "Internal";
        }
        if( type_ == geode::OpenGeodeException::TYPE::result )
        {
            return "Result";
        }
        return "unknown";
    }

    std::string OpenGeodeException::string() const
    {
        return absl::StrCat( "OpenGeodeException of type ", type_name(),
            " from project ", project(), " and library ", library(), ": ",
            what() );
    }

    std::string OpenGeodeException::full_string() const
    {
        auto result = string();
        const auto* current = this;
        while( current->has_parent() )
        {
            current = &current->parent();
            absl::StrAppend( &result, "\nFrom: ", current->string() );
        }
        return result;
    }

    std::string exception_string( const std::exception& exception )
    {
        if( const auto* opengeode_exception =
                dynamic_cast< const OpenGeodeException* >( &exception ) )
        {
            return opengeode_exception->full_string();
        }
        return absl::StrCat( "std::exception: ", exception.what() );
    }

    int geode_lippincott()
    {
        try
        {
            log_current_exception();
        }
        catch( ... )
        {
            // Logging failed, nothing else can be done
        }
        return 1;
    }
} // namespace geode
