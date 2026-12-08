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

#include <geode/model/mixin/builder/lines_builder.hpp>

#include <geode/basic/detail/input_files.hpp>

#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/core/edged_curve.hpp>

#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/lines.hpp>

namespace geode
{
    template < index_t dimension >
    const uuid& LinesBuilder< dimension >::create_line()
    {
        return lines_.create_line(
            typename Lines< dimension >::LinesBuilderKey{} );
    }

    template < index_t dimension >
    const uuid& LinesBuilder< dimension >::create_line( const MeshImpl& impl )
    {
        return lines_.create_line(
            impl, typename Lines< dimension >::LinesBuilderKey{} );
    }

    template < index_t dimension >
    void LinesBuilder< dimension >::create_line( uuid line_id )
    {
        lines_.create_line( std::move( line_id ),
            typename Lines< dimension >::LinesBuilderKey{} );
    }

    template < index_t dimension >
    void LinesBuilder< dimension >::create_line(
        uuid line_id, const MeshImpl& impl )
    {
        lines_.create_line( std::move( line_id ), impl,
            typename Lines< dimension >::LinesBuilderKey{} );
    }

    template < index_t dimension >
    void LinesBuilder< dimension >::delete_line( const Line< dimension >& line )
    {
        lines_.delete_line(
            line, typename Lines< dimension >::LinesBuilderKey{} );
    }

    template < index_t dimension >
    void LinesBuilder< dimension >::load_lines( std::string_view directory )
    {
        load_lines( detail::DirectoryInputFiles{ directory } );
    }

    template < index_t dimension >
    void LinesBuilder< dimension >::load_lines(
        const detail::InputFiles& files )
    {
        lines_.load_lines(
            files, typename Lines< dimension >::LinesBuilderKey{} );
    }

    template < index_t dimension >
    std::unique_ptr< EdgedCurveBuilder< dimension > >
        LinesBuilder< dimension >::line_mesh_builder(
            const Line< dimension >& line )
    {
        return EdgedCurveBuilder< dimension >::create( lines_
                .modifiable_line(
                    line.id(), typename Lines< dimension >::LinesBuilderKey{} )
                .modifiable_mesh(
                    typename Line< dimension >::LinesBuilderKey{} ) );
    }

    template < index_t dimension >
    void LinesBuilder< dimension >::set_line_name(
        const Line< dimension >& line, std::string_view name )
    {
        lines_
            .modifiable_line(
                line.id(), typename Lines< dimension >::LinesBuilderKey{} )
            .set_line_name(
                name, typename Lines< dimension >::LinesBuilderKey{} );
        line_mesh_builder( line )->set_name( name );
    }

    template < index_t dimension >
    void LinesBuilder< dimension >::set_line_active(
        const Line< dimension >& line, bool active )
    {
        lines_
            .modifiable_line(
                line.id(), typename Lines< dimension >::LinesBuilderKey{} )
            .set_line_active(
                active, typename Lines< dimension >::LinesBuilderKey{} );
    }

    template < index_t dimension >
    void LinesBuilder< dimension >::set_line_mesh(
        const uuid& id, std::unique_ptr< EdgedCurve< dimension > > mesh )
    {
        lines_
            .modifiable_line(
                id, typename Lines< dimension >::LinesBuilderKey{} )
            .set_mesh( std::move( mesh ),
                typename Line< dimension >::LinesBuilderKey{} );
    }

    template < index_t dimension >
    EdgedCurve< dimension >& LinesBuilder< dimension >::modifiable_line_mesh(
        const uuid& id )
    {
        return lines_
            .modifiable_line(
                id, typename Lines< dimension >::LinesBuilderKey{} )
            .modifiable_mesh( typename Line< dimension >::LinesBuilderKey{} );
    }

    template < index_t dimension >
    std::unique_ptr< EdgedCurve< dimension > >
        LinesBuilder< dimension >::steal_line_mesh(
            const Line< dimension >& line )
    {
        return lines_
            .modifiable_line(
                line.id(), typename Lines< dimension >::LinesBuilderKey{} )
            .steal_mesh( typename Line< dimension >::LinesBuilderKey{} );
    }

    template class opengeode_model_api LinesBuilder< 1 >;
    template class opengeode_model_api LinesBuilder< 2 >;
    template class opengeode_model_api LinesBuilder< 3 >;
} // namespace geode
