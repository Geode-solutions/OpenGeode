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

#include <cstdint>
#include <sstream>
#include <string>

#include <absl/strings/str_cat.h>

#include <geode/basic/opengeode_basic_export.hpp>
#include <geode/basic/pimpl.hpp>

namespace geode
{
    /*!
     * Static logging functions: messages are sent to the registered clients
     * (console by default) when their level is enabled
     *
     * In C++, the logging functions take any number of arguments,
     * concatenated into the message:
     * Logger::info( "My information is ", 42 );
     * Logger::warning( "My warning is ", 42, " or more" );
     */
    class opengeode_basic_api Logger
    {
    public:
        /*!
         * Severity of a log message
         */
        enum struct LEVEL : std::uint8_t
        {
            trace,
            debug,
            info,
            warning,
            error,
            critical,
            off
        };

        /*!
         * Return the current minimum level of the displayed messages
         */
        [[nodiscard]] static LEVEL level();

        /*!
         * Set the minimum level of the messages to display
         */
        static void set_level( LEVEL level );

        /*!
         * Return true if the messages of the given level are displayed
         */
        [[nodiscard]] static bool is_enabled( LEVEL level );

        template < typename... Args >
        static void log( LEVEL level, const Args &...args )
        {
            if( is_enabled( level ) )
            {
                log_message( level, absl::StrCat( args... ) );
            }
        }

        /*!
         * Log a message with the trace level
         */
        template < typename... Args >
        static void trace( const Args &...args )
        {
            if( is_enabled( LEVEL::trace ) )
            {
                log_trace( absl::StrCat( args... ) );
            }
        }

        /*!
         * Log a message with the debug level
         */
        template < typename... Args >
        static void debug( const Args &...args )
        {
            if( is_enabled( LEVEL::debug ) )
            {
                log_debug( absl::StrCat( args... ) );
            }
        }

        /*!
         * Log a message with the info level
         */
        template < typename... Args >
        static void info( const Args &...args )
        {
            if( is_enabled( LEVEL::info ) )
            {
                log_info( absl::StrCat( args... ) );
            }
        }

        /*!
         * Log a message with the warning level
         */
        template < typename... Args >
        static void warning( const Args &...args )
        {
            if( is_enabled( LEVEL::warning ) )
            {
                log_warn( absl::StrCat( args... ) );
            }
        }

        /*!
         * Log a message with the error level
         */
        template < typename... Args >
        static void error( const Args &...args )
        {
            if( is_enabled( LEVEL::error ) )
            {
                log_error( absl::StrCat( args... ) );
            }
        }

        /*!
         * Log a message with the critical level
         */
        template < typename... Args >
        static void critical( const Args &...args )
        {
            if( is_enabled( LEVEL::critical ) )
            {
                log_critical( absl::StrCat( args... ) );
            }
        }

    private:
        Logger();
        ~Logger();

        [[nodiscard]] static Logger &instance();

        static void log_message( LEVEL level, const std::string &message );
        static void log_trace( const std::string &message );
        static void log_debug( const std::string &message );
        static void log_info( const std::string &message );
        static void log_warn( const std::string &message );
        static void log_error( const std::string &message );
        static void log_critical( const std::string &message );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };

    namespace detail
    {
        /*!
         * Set the Logger level for the lifetime of this object and restore
         * the previous level on destruction, even if an exception is thrown.
         * The Logger level is global: scopes running concurrently in several
         * threads may restore each other's level.
         */
        class ScopedLoggerLevel
        {
        public:
            explicit ScopedLoggerLevel( Logger::LEVEL level )
                : previous_level_{ Logger::level() }
            {
                Logger::set_level( level );
            }

            ~ScopedLoggerLevel()
            {
                Logger::set_level( previous_level_ );
            }

            ScopedLoggerLevel( const ScopedLoggerLevel & ) = delete;
            ScopedLoggerLevel &operator=( const ScopedLoggerLevel & ) = delete;
            ScopedLoggerLevel( ScopedLoggerLevel && ) = delete;
            ScopedLoggerLevel &operator=( ScopedLoggerLevel && ) = delete;

        private:
            Logger::LEVEL previous_level_;
        };
    } // namespace detail
} // namespace geode

#include <geode/basic/detail/enable_debug_logger.hpp>

#ifdef OPENGEODE_DEBUG
#    define DEBUG_LOGGER( ... ) geode::Logger::debug( __VA_ARGS__ )
#else
#    define DEBUG_LOGGER( ... )
#endif
