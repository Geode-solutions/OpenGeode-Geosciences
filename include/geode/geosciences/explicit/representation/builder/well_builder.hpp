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

#include <geode/model/representation/builder/wire_builder.hpp>

#include <geode/geosciences/explicit/mixin/builder/horizons_builder.hpp>
#include <geode/geosciences/explicit/mixin/builder/stratigraphic_units_builder.hpp>
#include <geode/geosciences/explicit/mixin/core/horizon.hpp>
#include <geode/geosciences/explicit/mixin/core/horizons.hpp>
#include <geode/geosciences/explicit/mixin/core/stratigraphic_unit.hpp>
#include <geode/geosciences/explicit/mixin/core/stratigraphic_units.hpp>

namespace geode
{
    class Well;
} // namespace geode

namespace geode
{
    /*!
     * Class managing modifications of a Well
     */
    class opengeode_geosciences_explicit_api WellBuilder
        : public WireBuilder,
          public HorizonsBuilder1D,
          public StratigraphicUnitsBuilder1D
    {
        OPENGEODE_DISABLE_COPY_AND_MOVE( WellBuilder );

    public:
        explicit WellBuilder( Well& well );

        ModelCopyMapping copy( const Well& well );

        void copy_geological_components(
            ModelCopyMapping& mapping, const Well& well );

        [[nodiscard]] const uuid& add_horizon();

        [[nodiscard]] const uuid& add_horizon(
            typename Horizon1D::CONTACT_TYPE contact_type );

        void add_horizon( const uuid& horizon_id );

        void add_horizon( const uuid& horizon_id,
            typename Horizon1D::CONTACT_TYPE contact_type );

        index_t add_corner_in_horizon(
            const Corner1D& corner, const Horizon1D& horizon );

        void remove_horizon( const Horizon1D& horizon );

        [[nodiscard]] const uuid& add_stratigraphic_unit();

        void add_stratigraphic_unit( const uuid& stratigraphic_unit_id );

        index_t add_line_in_stratigraphic_unit(
            const Line1D& line, const StratigraphicUnit1D& stratigraphic_unit );

        void remove_stratigraphic_unit(
            const StratigraphicUnit1D& stratigraphic_unit );

    private:
        Well& well_;
    };
} // namespace geode
