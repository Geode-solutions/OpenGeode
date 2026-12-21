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

#include <geode/basic/common.hpp>
#include <geode/basic/passkey.hpp>
#include <geode/basic/pimpl.hpp>

namespace bitsery
{
    class Access;
} // namespace bitsery

namespace geode
{
    class IdentifierBuilder;
    struct uuid;
    enum struct BITSERY;

    namespace detail
    {
        class InputFiles;
    } // namespace detail
} // namespace geode

namespace geode
{
    /*!
     * Unique id and optional name of an object
     */
    class opengeode_basic_api Identifier
    {
        friend class bitsery::Access;

    public:
        PASSKEY( IdentifierBuilder, IdentifierKey /*key*/ );

        Identifier( Identifier&& other ) noexcept;
        ~Identifier();

        /*!
         * Return the uuid of the object
         */
        [[nodiscard]] const uuid& id() const;

        /*!
         * Return the name of the object, or std::nullopt if it has none
         */
        [[nodiscard]] const std::optional< std::string >& name() const;

        void save_identifier( std::string_view directory ) const;

    public:
        void set_id( const uuid& unique_id, IdentifierKey /*key*/ );

        void set_name( std::string_view name, IdentifierKey /*key*/ );

        void load_identifier(
            const detail::InputFiles& files, IdentifierKey /*key*/ );

        void copy_identifier( const Identifier& other, IdentifierKey /*key*/ );

    protected:
        Identifier();

        /*!
         * Nil identifier (no uuid generated), for an object about to be
         * deserialized.
         */
        explicit Identifier( BITSERY bitsery );

        Identifier& operator=( Identifier&& other ) noexcept;

        void set_id( const uuid& unique_id );

        void set_name( std::string_view name );

    private:
        template < typename Archive >
        void serialize( Archive& serializer );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
} // namespace geode
