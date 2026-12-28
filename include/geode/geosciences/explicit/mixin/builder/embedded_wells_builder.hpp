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

#include <geode/geosciences/explicit/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( EmbeddedWell );
    FORWARD_DECLARATION_DIMENSION_CLASS( EmbeddedWells );

    struct uuid;
} // namespace geode

namespace geode::detail
{
    class InputFiles;
} // namespace geode::detail

namespace geode
{
    /*!
     * Builder of the EmbeddedWell components of a model, inherited by the model
     * builders
     */
    template < index_t dimension >
    class EmbeddedWellsBuilder
    {
    public:
        /*!
         * Load the EmbeddedWell components from the given directory; do nothing
         * if it has no EmbeddedWell file
         */
        void load_embedded_wells( std::string_view directory );

        /*!
         * Load the EmbeddedWell components from the given files; do nothing if
         * there is no EmbeddedWell file
         */
        void load_embedded_wells( const detail::InputFiles& files );

        /*!
         * Set the name of the EmbeddedWell
         */
        void set_embedded_well_name(
            const EmbeddedWell< dimension >& embedded_well,
            std::string_view name );

        /*!
         * Activate or deactivate the EmbeddedWell; inactive EmbeddedWells are
         * not returned by active_embedded_wells
         */
        void set_embedded_well_active(
            const EmbeddedWell< dimension >& embedded_well, bool active );

    protected:
        explicit EmbeddedWellsBuilder(
            EmbeddedWells< dimension >& embedded_wells )
            : embedded_wells_( embedded_wells )
        {
        }

        [[nodiscard]] const uuid& create_embedded_well();

        void create_embedded_well( uuid embedded_well_id );

        void delete_embedded_well(
            const EmbeddedWell< dimension >& embedded_well );

    private:
        EmbeddedWells< dimension >& embedded_wells_;
    };
    ALIAS_2D_AND_3D( EmbeddedWellsBuilder );
} // namespace geode
