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

#include <geode/geosciences/explicit/mixin/builder/embedded_wells_builder.hpp>

#include <geode/basic/detail/input_files.hpp>

#include <geode/geosciences/explicit/mixin/core/embedded_well.hpp>
#include <geode/geosciences/explicit/mixin/core/embedded_wells.hpp>

namespace geode
{
    template < index_t dimension >
    const uuid& EmbeddedWellsBuilder< dimension >::create_embedded_well()
    {
        return embedded_wells_.create_embedded_well(
            typename EmbeddedWell< dimension >::EmbeddedWellsBuilderKey{} );
    }

    template < index_t dimension >
    void EmbeddedWellsBuilder< dimension >::create_embedded_well(
        uuid embedded_well_id )
    {
        embedded_wells_.create_embedded_well( std::move( embedded_well_id ),
            typename EmbeddedWell< dimension >::EmbeddedWellsBuilderKey{} );
    }

    template < index_t dimension >
    void EmbeddedWellsBuilder< dimension >::delete_embedded_well(
        const EmbeddedWell< dimension >& embedded_well )
    {
        embedded_wells_.delete_embedded_well( embedded_well,
            typename EmbeddedWell< dimension >::EmbeddedWellsBuilderKey{} );
    }

    template < index_t dimension >
    void EmbeddedWellsBuilder< dimension >::load_embedded_wells(
        std::string_view directory )
    {
        load_embedded_wells( detail::DirectoryInputFiles{ directory } );
    }

    template < index_t dimension >
    void EmbeddedWellsBuilder< dimension >::load_embedded_wells(
        const detail::InputFiles& files )
    {
        embedded_wells_.load_embedded_wells( files,
            typename EmbeddedWell< dimension >::EmbeddedWellsBuilderKey{} );
    }

    template < index_t dimension >
    void EmbeddedWellsBuilder< dimension >::set_embedded_well_name(
        const EmbeddedWell< dimension >& embedded_well, std::string_view name )
    {
        embedded_wells_
            .modifiable_embedded_well( embedded_well.id(),
                typename EmbeddedWell< dimension >::EmbeddedWellsBuilderKey{} )
            .set_embedded_well_name( name,
                typename EmbeddedWell< dimension >::EmbeddedWellsBuilderKey{} );
    }

    template < index_t dimension >
    void EmbeddedWellsBuilder< dimension >::set_embedded_well_active(
        const EmbeddedWell< dimension >& embedded_well, bool active )
    {
        embedded_wells_
            .modifiable_embedded_well( embedded_well.id(),
                typename EmbeddedWell< dimension >::EmbeddedWellsBuilderKey{} )
            .set_embedded_well_active( active,
                typename EmbeddedWell< dimension >::EmbeddedWellsBuilderKey{} );
    }

    template class opengeode_geosciences_explicit_api EmbeddedWellsBuilder< 2 >;
    template class opengeode_geosciences_explicit_api EmbeddedWellsBuilder< 3 >;
} // namespace geode
