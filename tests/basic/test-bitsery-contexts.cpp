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

#include <sstream>

#include <async++.h>

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/bitsery_attribute.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/range.hpp>
#include <geode/basic/sparse_attribute.hpp>
#include <geode/basic/uuid.hpp>
#include <geode/basic/variable_attribute.hpp>

#include <geode/tests/common.hpp>

namespace
{
    constexpr geode::index_t NB_ELEMENTS{ 10 };

    struct LateType
    {
        bool operator==( const LateType& other ) const
        {
            return value == other.value;
        }

        bool operator!=( const LateType& other ) const
        {
            return !( *this == other );
        }

        template < typename Archive >
        void serialize( Archive& archive )
        {
            archive.ext(
                *this, geode::Growable< Archive, LateType >{
                           { []( Archive& local_archive, LateType& late ) {
                               local_archive.value8b( late.value );
                           } } } );
        }

        double value{ 0 };
    };

    template < typename T, template < typename > class Attribute >
    void add_attribute( geode::AttributeManager& manager,
        std::string_view name,
        const geode::uuid& id,
        T value )
    {
        geode::AttributeValues< T > values;
        geode::AttributeProperties properties;
        manager.create_attribute< Attribute, T >(
            name, id, values, properties );
        manager.find_attribute< Attribute, T >( id )->set_value( 3, value );
    }

    struct Ids
    {
        geode::uuid variable;
        geode::uuid sparse;
        geode::uuid late;
    };

    void fill_manager( geode::AttributeManager& manager, const Ids& ids )
    {
        manager.resize( NB_ELEMENTS );
        add_attribute< double, geode::VariableAttribute >(
            manager, "variable", ids.variable, 1.5 );
        add_attribute< geode::index_t, geode::SparseAttribute >(
            manager, "sparse", ids.sparse, 7 );
    }

    std::string bytes_with_new_context( const geode::AttributeManager& manager )
    {
        std::ostringstream stream;
        geode::TContext context{};
        geode::BitseryExtensions::register_serialize_pcontext(
            std::get< 0 >( context ) );
        geode::Serializer archive{ context, stream };
        archive.object( manager );
        archive.adapter().flush();
        geode::OpenGeodeBasicException::test(
            std::get< 1 >( context ).isValid(), "Invalid new context" );
        return stream.str();
    }

    std::string bytes( const geode::AttributeManager& manager )
    {
        std::ostringstream stream;
        geode::SerializeContext context;
        geode::Serializer archive{ context.context(), stream };
        archive.object( manager );
        archive.adapter().flush();
        geode::OpenGeodeBasicException::test(
            context.is_valid(), "Invalid reused context" );
        return stream.str();
    }

    template < typename T >
    void check_attribute(
        const geode::AttributeManager& manager, const geode::uuid& id, T value )
    {
        const auto attribute = manager.find_read_only_attribute< T >( id );
        geode::OpenGeodeBasicException::test( attribute != nullptr,
            "Attribute ", id.string(), " not reloaded with its type" );
        geode::OpenGeodeBasicException::test( attribute->value( 3 ) == value,
            "Wrong reloaded value of attribute ", id.string() );
    }

    void check_reloaded( const std::string& content,
        const geode::AttributeManager& manager,
        const Ids& ids )
    {
        geode::AttributeManager reloaded;
        geode::OpenGeodeBasicException::test(
            geode::detail::deserialize_bytes(
                geode::ByteSpan{ content.data(), content.size() }, reloaded ),
            "Error while reading bytes" );
        geode::OpenGeodeBasicException::test(
            reloaded.nb_elements() == NB_ELEMENTS,
            "Wrong number of reloaded elements" );
        check_attribute< double >( reloaded, ids.variable, 1.5 );
        check_attribute< geode::index_t >( reloaded, ids.sparse, 7 );
        if( manager.attribute_exists( ids.late ) )
        {
            check_attribute< LateType >( reloaded, ids.late, { 2.5 } );
        }
    }

    void test_same_bytes(
        const geode::AttributeManager& manager, const Ids& ids )
    {
        const auto expected = bytes_with_new_context( manager );
        for( const auto repeat : geode::Range{ 3 } )
        {
            const auto content = bytes( manager );
            geode::OpenGeodeBasicException::test( content == expected, "Bytes ",
                repeat, " differ from the ones of a new context" );
            check_reloaded( content, manager, ids );
        }
    }

    void test_threads( const geode::AttributeManager& manager, const Ids& ids )
    {
        const auto expected = bytes_with_new_context( manager );
        async::parallel_for(
            async::irange( geode::index_t{ 0 }, geode::index_t{ 200 } ),
            [&manager, &expected, &ids]( geode::index_t archive ) {
                const auto content = bytes( manager );
                geode::OpenGeodeBasicException::test( content == expected,
                    "Bytes of archive ", archive, " differ" );
                check_reloaded( content, manager, ids );
            } );
    }

    // Library initialized after the first contexts
    void test_late_registration(
        geode::AttributeManager& manager, const Ids& ids )
    {
        geode::BitseryExtensions::register_functions(
            []( geode::PContext& context ) {
                geode::register_attribute_type< LateType, geode::Serializer >(
                    context, "LateType" );
            },
            []( geode::PContext& context ) {
                geode::register_attribute_type< LateType, geode::Deserializer >(
                    context, "LateType" );
            } );
        add_attribute< LateType, geode::VariableAttribute >(
            manager, "late", ids.late, { 2.5 } );
    }

    void test()
    {
        geode::OpenGeodeBasicLibrary::initialize();
        const Ids ids;
        geode::AttributeManager manager;
        fill_manager( manager, ids );
        test_same_bytes( manager, ids );
        test_threads( manager, ids );
        test_late_registration( manager, ids );
        test_same_bytes( manager, ids );
        test_threads( manager, ids );
    }
} // namespace

OPENGEODE_TEST( "bitsery-contexts" )
