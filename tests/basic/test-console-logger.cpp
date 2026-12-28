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

#include <array>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>

#ifdef _WIN32
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    include <windows.h>

#    include <fcntl.h>
#    include <io.h>
#    include <share.h>
#    include <sys/stat.h>
#else
#    include <fcntl.h>
#    include <unistd.h>
#endif

#include <geode/basic/library.hpp>
#include <geode/basic/logger.hpp>

#include <geode/tests/common.hpp>

namespace
{
    constexpr int STDOUT_DESCRIPTOR{ 1 };

#ifdef _WIN32
    int duplicate( int descriptor )
    {
        return _dup( descriptor );
    }

    bool replace( int descriptor, int replaced )
    {
        return _dup2( descriptor, replaced ) != -1;
    }

    void close_descriptor( int descriptor )
    {
        _close( descriptor );
    }

    int open_file( const char* filename )
    {
        int descriptor{ -1 };
        _sopen_s( &descriptor, filename,
            _O_CREAT | _O_TRUNC | _O_WRONLY | _O_BINARY, _SH_DENYNO,
            _S_IREAD | _S_IWRITE );
        return descriptor;
    }
#else
    int duplicate( int descriptor )
    {
        return dup( descriptor );
    }

    bool replace( int descriptor, int replaced )
    {
        return dup2( descriptor, replaced ) != -1;
    }

    void close_descriptor( int descriptor )
    {
        close( descriptor );
    }

    int open_file( const char* filename )
    {
        return open( filename, O_CREAT | O_TRUNC | O_WRONLY, 0644 );
    }
#endif

    // Put back the initial stdout, so that a failure is still reported
    class StdoutRestorer
    {
    public:
        StdoutRestorer() : saved_{ duplicate( STDOUT_DESCRIPTOR ) }
        {
            geode::OpenGeodeBasicException::test(
                saved_ != -1, "Cannot duplicate stdout" );
        }

        ~StdoutRestorer()
        {
            std::fflush( stdout );
            replace( saved_, STDOUT_DESCRIPTOR );
            close_descriptor( saved_ );
        }

    private:
        int saved_;
    };

    void redirect_stdout( const char* filename )
    {
        std::fflush( stdout );
        const auto file = open_file( filename );
        geode::OpenGeodeBasicException::test(
            file != -1, "Cannot open ", filename );
        if( file == STDOUT_DESCRIPTOR )
        {
            // stdout was closed: the file is directly the new stdout
            return;
        }
        const auto redirected = replace( file, STDOUT_DESCRIPTOR );
        close_descriptor( file );
        geode::OpenGeodeBasicException::test(
            redirected, "Cannot redirect stdout to ", filename );
    }

    std::string file_content( const char* filename )
    {
        std::ifstream file{ filename, std::ios::binary };
        return { std::istreambuf_iterator< char >{ file },
            std::istreambuf_iterator< char >{} };
    }

    bool contains( const std::string& content, std::string_view message )
    {
        return content.find( message ) != std::string::npos;
    }

    void test_redirected_stdout()
    {
        static constexpr auto FIRST = "console_first.txt";
        static constexpr auto SECOND = "console_second.txt";
        {
            const StdoutRestorer restorer;
            redirect_stdout( FIRST );
            geode::Logger::info( "message one" );
            redirect_stdout( SECOND );
            geode::Logger::info( "message two" );
        }
        const auto first = file_content( FIRST );
        const auto second = file_content( SECOND );
        geode::OpenGeodeBasicException::test(
            contains( first, "message one" )
                && !contains( first, "message two" ),
            "Wrong log in the first redirection: ", first );
        geode::OpenGeodeBasicException::test(
            contains( second, "message two" )
                && !contains( second, "message one" ),
            "Wrong log in the second redirection: ", second );
    }

#ifdef _WIN32
    // Open files until one of them is given the wanted handle value
    class HandleReuser
    {
    public:
        HandleReuser( const char* filename, HANDLE wanted )
        {
            for( auto& handle : handles_ )
            {
                handle = CreateFileA( filename, GENERIC_WRITE,
                    FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                    FILE_ATTRIBUTE_NORMAL, nullptr );
                if( handle == wanted )
                {
                    reused_ = true;
                    return;
                }
            }
        }

        ~HandleReuser()
        {
            for( const auto handle : handles_ )
            {
                if( handle != nullptr && handle != INVALID_HANDLE_VALUE )
                {
                    CloseHandle( handle );
                }
            }
        }

        bool reused() const
        {
            return reused_;
        }

    private:
        std::array< HANDLE, 4096 > handles_{};
        bool reused_{ false };
    };

    void test_reused_stdout_handle()
    {
        static constexpr auto UNRELATED = "console_unrelated.txt";
        static constexpr auto REDIRECTED = "console_redirected.txt";
        std::remove( UNRELATED );
        bool reused{ false };
        {
            const StdoutRestorer restorer;
            const auto initial_handle = GetStdHandle( STD_OUTPUT_HANDLE );
            std::fflush( stdout );
            close_descriptor( STDOUT_DESCRIPTOR );
            const HandleReuser reuser{ UNRELATED, initial_handle };
            reused = reuser.reused();
            geode::Logger::info( "message without stdout" );
            redirect_stdout( REDIRECTED );
            geode::Logger::info( "message with new stdout" );
        }
        geode::OpenGeodeBasicException::test(
            reused, "The initial stdout handle value was not reused" );
        const auto unrelated = file_content( UNRELATED );
        geode::OpenGeodeBasicException::test( unrelated.empty(),
            "Log written in an unrelated file: ", unrelated );
        geode::OpenGeodeBasicException::test(
            contains( file_content( REDIRECTED ), "message with new stdout" ),
            "Log not written in the new stdout" );
    }
#endif

    void test()
    {
        geode::OpenGeodeBasicLibrary::initialize();
#ifdef _WIN32
        // First, while the logger may still hold the initial handle
        test_reused_stdout_handle();
#endif
        test_redirected_stdout();
    }
} // namespace

OPENGEODE_TEST( "console-logger" )
