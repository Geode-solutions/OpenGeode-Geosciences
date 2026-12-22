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
     * Builder of a Well: the only way to modify it. It also inherits the
     * methods of WireBuilder and of the builders of the geological components
     */
    class opengeode_geosciences_explicit_api WellBuilder
        : public WireBuilder,
          public HorizonsBuilder1D,
          public StratigraphicUnitsBuilder1D
    {
        OPENGEODE_DISABLE_COPY_AND_MOVE( WellBuilder );

    public:
        /*!
         * Build a builder of the well
         */
        explicit WellBuilder( Well& well );

        /*!
         * Copy the components, relationships, unique vertices, geometry and
         * geological components of the given Well into the empty Well, and
         * return the ModelCopyMapping from its uuids to the new ones. Its name
         * is copied too if it has one
         * @exception OpenGeodeException if the Well is not empty (data error):
         * use ModelConcatener to add to a non-empty Well
         */
        ModelCopyMapping copy( const Well& well );

        void copy_geological_components(
            ModelCopyMapping& mapping, const Well& well );

        /*!
         * Create a conformal Horizon, add it to the well and return its uuid
         */
        [[nodiscard]] const uuid& add_horizon();

        /*!
         * Create a Horizon of the given CONTACT_TYPE, add it to the well and
         * return its uuid
         */
        [[nodiscard]] const uuid& add_horizon(
            typename Horizon1D::CONTACT_TYPE contact_type );

        /*!
         * Create a conformal Horizon with the given uuid and add it to the well
         */
        void add_horizon( const uuid& horizon_id );

        /*!
         * Create a Horizon of the given CONTACT_TYPE with the given uuid and
         * add it to the well
         */
        void add_horizon( const uuid& horizon_id,
            typename Horizon1D::CONTACT_TYPE contact_type );

        /*!
         * Add the Corner to the Horizon: item-collection relation. Return the
         * index of the relation; if the two components are already related, log
         * a warning and return the index of the existing relation, left
         * unchanged
         */
        index_t add_corner_in_horizon(
            const Corner1D& corner, const Horizon1D& horizon );

        /*!
         * Remove the Horizon and its relationships; its items are kept
         */
        void remove_horizon( const Horizon1D& horizon );

        /*!
         * Create a StratigraphicUnit, add it to the well and return its uuid
         */
        [[nodiscard]] const uuid& add_stratigraphic_unit();

        /*!
         * Create a StratigraphicUnit with the given uuid and add it to the well
         */
        void add_stratigraphic_unit( const uuid& stratigraphic_unit_id );

        /*!
         * Add the Line to the StratigraphicUnit: item-collection relation.
         * Return the index of the relation; if the two components are already
         * related, log a warning and return the index of the existing relation,
         * left unchanged
         */
        index_t add_line_in_stratigraphic_unit(
            const Line1D& line, const StratigraphicUnit1D& stratigraphic_unit );

        /*!
         * Remove the StratigraphicUnit and its relationships; its items are
         * kept
         */
        void remove_stratigraphic_unit(
            const StratigraphicUnit1D& stratigraphic_unit );

    private:
        Well& well_;
    };
} // namespace geode
