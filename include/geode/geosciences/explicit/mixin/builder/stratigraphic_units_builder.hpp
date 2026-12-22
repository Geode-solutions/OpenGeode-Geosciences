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
    FORWARD_DECLARATION_DIMENSION_CLASS( StratigraphicUnit );
    FORWARD_DECLARATION_DIMENSION_CLASS( StratigraphicUnits );

    struct uuid;
} // namespace geode

namespace geode::detail
{
    class InputFiles;
} // namespace geode::detail

namespace geode
{
    /*!
     * Builder of the StratigraphicUnit components of a model, inherited by the
     * model builders
     */
    template < index_t dimension >
    class StratigraphicUnitsBuilder
    {
    public:
        void load_stratigraphic_units( std::string_view directory );

        void load_stratigraphic_units( const detail::InputFiles& files );

        /*!
         * Set the name of the StratigraphicUnit
         */
        void set_stratigraphic_unit_name(
            const StratigraphicUnit< dimension >& stratigraphic_unit,
            std::string_view name );

        /*!
         * Activate or deactivate the StratigraphicUnit; inactive
         * StratigraphicUnits are not returned by active_stratigraphic_units
         */
        void set_stratigraphic_unit_active(
            const StratigraphicUnit< dimension >& stratigraphic_unit,
            bool active );

    protected:
        explicit StratigraphicUnitsBuilder(
            StratigraphicUnits< dimension >& stratigraphic_units )
            : stratigraphic_units_( stratigraphic_units )
        {
        }

        [[nodiscard]] const uuid& create_stratigraphic_unit();

        void create_stratigraphic_unit( uuid stratigraphic_unit_id );

        void delete_stratigraphic_unit(
            const StratigraphicUnit< dimension >& stratigraphic_unit );

    private:
        StratigraphicUnits< dimension >& stratigraphic_units_;
    };
    ALIAS_1D_AND_2D_AND_3D( StratigraphicUnitsBuilder );
} // namespace geode
