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

#include <any>
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

#include <absl/base/optimization.h>
#include <absl/strings/str_cat.h>

#include <geode/basic/cancellation.hpp>
#include <geode/basic/opengeode_basic_export.hpp>

namespace geode
{
    /*!
     * OpenGeode exception class.
     * Example:
     *       throw OpenGeodeException{ "Error while loading the BRep" };
     *
     *       try {
     *          ...
     *       }
     *       catch( ... )
     *       {
     *           return geode_lippincott();
     *       }
     */
    class opengeode_basic_api OpenGeodeException : public std::runtime_error
    {
    public:
        enum struct TYPE : std::uint8_t
        {
            data,
            internal,
            result
        };

        OpenGeodeException( OpenGeodeException&& ) = default;
        OpenGeodeException& operator=( OpenGeodeException&& ) = default;

        OpenGeodeException& operator=( const OpenGeodeException& );
        OpenGeodeException( const OpenGeodeException& );

        ~OpenGeodeException() noexcept override;

        [[nodiscard]] TYPE type() const
        {
            return type_;
        }

        [[nodiscard]] std::string_view type_name() const;

        [[nodiscard]] std::string_view project() const
        {
            return project_;
        }

        [[nodiscard]] std::string_view library() const
        {
            return library_;
        }

        [[nodiscard]] const std::any& data() const
        {
            return data_;
        }

        [[nodiscard]] bool has_parent() const
        {
            return parent_ != nullptr;
        }

        [[nodiscard]] const OpenGeodeException& parent() const
        {
            if( !parent_ )
            {
                throw std::logic_error{
                    "[OpenGeodeException::parent] No parent exception"
                };
            }
            return *parent_;
        }

        void set_parent( OpenGeodeException&& parent )
        {
            parent_ = std::make_unique< OpenGeodeException >(
                std::forward< OpenGeodeException >( parent ) );
        }

        [[nodiscard]] std::string string() const;

        /*!
         * Return string() followed by one line "From: <parent string()>" per
         * parent exception, from the direct parent to the root cause.
         */
        [[nodiscard]] std::string full_string() const;

    protected:
        template < typename... Args >
        explicit OpenGeodeException( std::string project,
            std::string library,
            std::any data,
            TYPE type,
            const Args&... message )
            : std::runtime_error{ absl::StrCat( message... ) },
              type_{ type },
              project_{ std::move( project ) },
              library_{ std::move( library ) },
              data_{ std::move( data ) }
        {
        }

    private:
        TYPE type_;
        std::string project_;
        std::string library_;
        std::any data_;
        std::unique_ptr< OpenGeodeException > parent_;
    };

    /*!
     * Log the exception being handled (call it inside a catch block).
     * A cancellation (OperationCancelled) is logged at info level, any other
     * exception at critical level.
     * Always return 1.
     */
    int opengeode_basic_api geode_lippincott();

    /*!
     * Return the full_string() of an OpenGeodeException (with its parents),
     * or "std::exception: " followed by what() for any other exception.
     */
    [[nodiscard]] std::string opengeode_basic_api exception_string(
        const std::exception& exception );

    /*!
     * Rethrow the exception being handled as an Exception (call it inside a
     * catch block) with the given message, the original exception as parent.
     * OperationCancelled is rethrown as is.
     */
    template < typename Exception, typename... Args >
    [[noreturn]] void throw_lippincott(
        OpenGeodeException::TYPE type, const Args&... message )
    {
        try
        {
            throw;
        }
        catch( const OperationCancelled& )
        {
            throw;
        }
        catch( OpenGeodeException& exception )
        {
            Exception new_exception{ exception.data(), type, message... };
            new_exception.set_parent( std::move( exception ) );
            throw new_exception;
        }
        catch( const std::exception& exception )
        {
            Exception new_exception{ nullptr, type, message... };
            Exception std_exception{ nullptr,
                OpenGeodeException::TYPE::internal,
                "std::exception: ", exception.what() };
            new_exception.set_parent( std::move( std_exception ) );
            throw new_exception;
        }
        catch( ... )
        {
            Exception new_exception{ nullptr, type, message... };
            Exception unknown_exception{ nullptr,
                OpenGeodeException::TYPE::internal, "Unknown exception" };
            new_exception.set_parent( std::move( unknown_exception ) );
            throw new_exception;
        }
    }
} // namespace geode
