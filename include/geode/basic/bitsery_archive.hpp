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

#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>

#include <absl/container/fixed_array.h>
#include <absl/container/inlined_vector.h>
#include <absl/types/span.h>

#include <bitsery/adapter/buffer.h>
#include <bitsery/adapter/stream.h>
#include <bitsery/bitsery.h>
#include <bitsery/ext/inheritance.h>
#include <bitsery/ext/pointer.h>

#include <geode/basic/attribute.hpp>
#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/common.hpp>
#include <geode/basic/growable.hpp>
#include <geode/basic/pimpl.hpp>
#include <geode/basic/range.hpp>

namespace bitsery
{
    namespace traits
    {
        template <>
        struct ContainerTraits< geode::ByteSpan >
        {
            using TValue = char;
            static constexpr bool isResizable = false;
            static constexpr bool isContiguous = true;
            static size_t size( const geode::ByteSpan &container )
            {
                return container.size();
            }
        };

        template <>
        struct BufferAdapterTraits< geode::ByteSpan >
        {
            using TIterator = const char *;
            using TConstIterator = const char *;
            using TValue = char;
        };
    } // namespace traits
} // namespace bitsery

namespace geode
{
    using PContext =
        bitsery::ext::PolymorphicContext< bitsery::ext::StandardRTTI >;
    using TContext = std::tuple< PContext,
        bitsery::ext::PointerLinkingContext,
        bitsery::ext::InheritanceContext >;
    using Serializer =
        bitsery::Serializer< bitsery::OutputBufferedStreamAdapter, TContext >;
    /*!
     * Deserializer reading a ByteSpan:
     * Deserializer archive{ context, bytes.data(), bytes.size() }.
     */
    using Deserializer =
        bitsery::Deserializer< bitsery::InputBufferAdapter< ByteSpan >,
            TContext >;

    /*!
     * Register all the information needed by Bitsery to serialize the objects
     * in the basic library.
     * @param[in] context The context where to register this information.
     * @warning The context can be used only once per archive.
     */
    void opengeode_basic_api register_basic_serialize_pcontext(
        PContext &context );

    /*!
     * Register all the information needed by Bitsery to deserialize the objects
     * in the basic library.
     * @param[in] context The context where to register this information.
     * @warning The context can be used only once per archive.
     */
    void opengeode_basic_api register_basic_deserialize_pcontext(
        PContext &context );

    class opengeode_basic_api BitseryExtensions
    {
    public:
        using RegisterFunction = std::function< void( PContext & ) >;

        static void register_functions(
            RegisterFunction serializer, RegisterFunction deserializer );

        static void register_serialize_pcontext( PContext &context );

        static void register_deserialize_pcontext( PContext &context );
    };

    /*!
     * Contexts to serialize one archive, holding the types registered by every
     * library (see BitseryExtensions).
     * Registering all the types takes longer than writing a small file: a
     * context gives its registered types to a next one when it is destroyed.
     * It can be used from several threads, one context per archive.
     */
    class opengeode_basic_api SerializeContext
    {
        OPENGEODE_DISABLE_COPY_AND_MOVE( SerializeContext );

    public:
        SerializeContext();
        ~SerializeContext();

        [[nodiscard]] TContext &context();

        /*!
         * Return true if every serialized pointer was linked
         */
        [[nodiscard]] bool is_valid() const;

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };

    /*!
     * Contexts to deserialize one archive, as SerializeContext
     */
    class opengeode_basic_api DeserializeContext
    {
        OPENGEODE_DISABLE_COPY_AND_MOVE( DeserializeContext );

    public:
        DeserializeContext();
        ~DeserializeContext();

        [[nodiscard]] TContext &context();

        /*!
         * Return true if every deserialized pointer was linked
         */
        [[nodiscard]] bool is_valid() const;

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };

    namespace detail
    {
        /*!
         * Deserialize an object from bytes, with the deserialize contexts of
         * every registered library.
         * @return true if the bytes were read without error, entirely, and
         * every pointer was linked.
         */
        template < typename Object >
        [[nodiscard]] bool deserialize_bytes( ByteSpan bytes, Object &object )
        {
            DeserializeContext context;
            Deserializer archive{ context.context(), bytes.data(),
                bytes.size() };
            archive.object( object );
            const auto &adapter = archive.adapter();
            return adapter.error() == bitsery::ReaderError::NoError
                   && adapter.isCompletedSuccessfully() && context.is_valid();
        }
    } // namespace detail
} // namespace geode

namespace bitsery
{
    namespace traits
    {
        template < typename T, size_t N >
        struct ContainerTraits< absl::InlinedVector< T, N > >
            : public StdContainer< absl::InlinedVector< T, N >, true, true >
        {
        };
    } // namespace traits

    template < typename Serializer, typename T, size_t N >
    void serialize( Serializer &s, absl::InlinedVector< T, N > &obj )
    {
        s.container( obj, obj.max_size() );
    }

    namespace traits
    {
        template < typename T, size_t N >
        struct ContainerTraits< absl::FixedArray< T, N > >
            : public StdContainer< absl::FixedArray< T, N >, false, true >
        {
        };
    } // namespace traits

    template < typename Serializer, typename T, size_t N >
    void serialize( Serializer &s, absl::FixedArray< T, N > &obj )
    {
        s.container( obj, obj.max_size() );
    }
} // namespace bitsery

#define SERIALIZE_BITSERY_ARCHIVE( EXPORT, TYPE )                              \
    template EXPORT void TYPE::serialize< geode::Serializer >(                 \
        geode::Serializer & );                                                 \
    template EXPORT void TYPE::serialize< geode::Deserializer >(               \
        geode::Deserializer & )

#define BITSERY_CLASS_NAME( Type, Name )                                       \
    template <>                                                                \
    struct PolymorphicClassName< Type >                                        \
    {                                                                          \
        static constexpr auto name = Name;                                     \
    }
