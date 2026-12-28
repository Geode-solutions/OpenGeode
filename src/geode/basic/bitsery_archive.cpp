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

#include <geode/basic/bitsery_archive.hpp>

#include <vector>

#include <absl/base/thread_annotations.h>
#include <absl/synchronization/mutex.h>
#include <absl/types/span.h>

#include <geode/basic/pimpl_impl.hpp>

namespace
{
    class BitseryExtensionsStorage
    {
        using RegisterFunction = geode::BitseryExtensions::RegisterFunction;

    public:
        void register_functions(
            RegisterFunction serializer, RegisterFunction deserializer )
        {
            serializers_.emplace_back( std::move( serializer ) );
            deserializers_.emplace_back( std::move( deserializer ) );
        }

        absl::Span< const RegisterFunction > serializers()
        {
            return serializers_;
        }

        absl::Span< const RegisterFunction > deserializers()
        {
            return deserializers_;
        }

    private:
        std::vector< RegisterFunction > serializers_;
        std::vector< RegisterFunction > deserializers_;
    };

    BitseryExtensionsStorage &storage()
    {
        static BitseryExtensionsStorage storage;
        return storage;
    }
} // namespace

namespace geode::detail
{
    /*!
     * PContexts no longer used by an archive. The archives only read them:
     * they can be used again, once completed with the functions registered in
     * the meantime (library initialized after their creation).
     */
    class RegisteredContexts
    {
        using RegisterFunction = geode::BitseryExtensions::RegisterFunction;

    public:
        struct RegisteredContext
        {
            geode::PContext context{};
            std::size_t nb_functions{ 0 };
        };

        [[nodiscard]] RegisteredContext take(
            absl::Span< const RegisterFunction > functions )
        {
            auto registered = take_available_context();
            for( ; registered.nb_functions < functions.size();
                registered.nb_functions++ )
            {
                functions[registered.nb_functions]( registered.context );
            }
            return registered;
        }

        void give_back( RegisteredContext &&registered )
        {
            const absl::MutexLock lock{ mutex_ };
            contexts_.emplace_back( std::move( registered ) );
        }

    private:
        [[nodiscard]] RegisteredContext take_available_context()
        {
            const absl::MutexLock lock{ mutex_ };
            if( contexts_.empty() )
            {
                return {};
            }
            auto registered = std::move( contexts_.back() );
            contexts_.pop_back();
            return registered;
        }

    private:
        absl::Mutex mutex_;
        std::vector< RegisteredContext > contexts_ ABSL_GUARDED_BY( mutex_ );
    };

    class ArchiveContext
    {
    public:
        ArchiveContext( RegisteredContexts &contexts,
            absl::Span< const geode::BitseryExtensions::RegisterFunction >
                functions )
            : contexts_( contexts )
        {
            auto registered = contexts_.take( functions );
            std::get< 0 >( context_ ) = std::move( registered.context );
            nb_functions_ = registered.nb_functions;
        }

        ~ArchiveContext()
        {
            contexts_.give_back(
                { std::move( std::get< 0 >( context_ ) ), nb_functions_ } );
        }

        [[nodiscard]] geode::TContext &context()
        {
            return context_;
        }

        [[nodiscard]] bool is_valid() const
        {
            return std::get< 1 >( context_ ).isValid();
        }

    private:
        RegisteredContexts &contexts_;
        geode::TContext context_{};
        std::size_t nb_functions_{ 0 };
    };

} // namespace geode::detail

namespace
{
    geode::detail::RegisteredContexts &serialize_contexts()
    {
        static geode::detail::RegisteredContexts contexts;
        return contexts;
    }

    geode::detail::RegisteredContexts &deserialize_contexts()
    {
        static geode::detail::RegisteredContexts contexts;
        return contexts;
    }
} // namespace

namespace geode
{
    void BitseryExtensions::register_functions(
        RegisterFunction serializer, RegisterFunction deserializer )
    {
        storage().register_functions(
            std::move( serializer ), std::move( deserializer ) );
    }

    void BitseryExtensions::register_serialize_pcontext( PContext &context )
    {
        for( const auto &function : storage().serializers() )
        {
            function( context );
        }
    }

    void BitseryExtensions::register_deserialize_pcontext( PContext &context )
    {
        for( const auto &function : storage().deserializers() )
        {
            function( context );
        }
    }

    class SerializeContext::Impl : public detail::ArchiveContext
    {
    public:
        Impl()
            : detail::ArchiveContext{ serialize_contexts(),
                  storage().serializers() }
        {
        }
    };

    SerializeContext::SerializeContext() = default;

    SerializeContext::~SerializeContext() = default;

    TContext &SerializeContext::context()
    {
        return impl_->context();
    }

    bool SerializeContext::is_valid() const
    {
        return impl_->is_valid();
    }

    class DeserializeContext::Impl : public detail::ArchiveContext
    {
    public:
        Impl()
            : detail::ArchiveContext{ deserialize_contexts(),
                  storage().deserializers() }
        {
        }
    };

    DeserializeContext::DeserializeContext() = default;

    DeserializeContext::~DeserializeContext() = default;

    TContext &DeserializeContext::context()
    {
        return impl_->context();
    }

    bool DeserializeContext::is_valid() const
    {
        return impl_->is_valid();
    }
} // namespace geode
