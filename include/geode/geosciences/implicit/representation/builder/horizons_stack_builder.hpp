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

#include <geode/basic/identifier_builder.hpp>
#include <geode/basic/mapping.hpp>

#include <geode/geosciences/explicit/mixin/builder/horizons_builder.hpp>
#include <geode/geosciences/explicit/mixin/builder/stratigraphic_units_builder.hpp>
#include <geode/geosciences/explicit/mixin/core/horizons.hpp>
#include <geode/geosciences/explicit/mixin/core/stratigraphic_units.hpp>
#include <geode/geosciences/implicit/common.hpp>
#include <geode/geosciences/implicit/mixin/builder/stratigraphic_relationships_builder.hpp>
#include <geode/geosciences/implicit/mixin/core/stratigraphic_relationships.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( HorizonsStack );
    struct uuid;
} // namespace geode

namespace geode
{
    /*!
     * Builder of a HorizonsStack: the only way to modify it. It also inherits
     * the methods of StratigraphicRelationshipsBuilder, HorizonsBuilder,
     * StratigraphicUnitsBuilder and IdentifierBuilder
     */
    template < index_t dimension >
    class HorizonsStackBuilder : public StratigraphicRelationshipsBuilder,
                                 public HorizonsBuilder< dimension >,
                                 public StratigraphicUnitsBuilder< dimension >,
                                 public IdentifierBuilder
    {
        OPENGEODE_DISABLE_COPY( HorizonsStackBuilder );

    public:
        /*!
         * Uuids of what add_horizon_in_stratigraphic_unit created: the new
         * Horizon and the StratigraphicUnits above and under it
         */
        struct InsertedHorizonInfo
        {
            /*!
             * Uuid of the new Horizon
             */
            uuid new_horizon_id;
            /*!
             * Uuid of the new StratigraphicUnit above the new Horizon
             */
            uuid strati_unit_above_id;
            /*!
             * Uuid of the new StratigraphicUnit under the new Horizon
             */
            uuid strati_unit_under_id;
        };

    public:
        /*!
         * Build a builder of the stack
         */
        explicit HorizonsStackBuilder(
            HorizonsStack< dimension >& horizons_stack );
        HorizonsStackBuilder( HorizonsStackBuilder< dimension >&& ) = default;

        /*!
         * Copy the name, components, relations and top and bottom horizons of
         * horizons_stack into the empty stack and return the ModelCopyMapping
         * from its uuids to the new ones
         * @exception OpenGeodeException if the stack is not empty (data error)
         */
        ModelCopyMapping copy(
            const HorizonsStack< dimension >& horizons_stack );

        /*!
         * Copy the components, without their relations, of horizons_stack and
         * return the ModelCopyMapping from its uuids to the new ones
         */
        ModelCopyMapping copy_components(
            const HorizonsStack< dimension >& horizons_stack );

        /*!
         * Same as copy(horizons_stack), but the components keep the uuids given
         * by the mapping: the components without mapping get a new uuid and are
         * added to the mapping
         * @exception OpenGeodeException if the stack is not empty (data error)
         */
        void copy( ModelCopyMapping& mapping,
            const HorizonsStack< dimension >& horizons_stack );

        /*!
         * Same as copy_components(horizons_stack), but the components keep the
         * uuids given by the mapping: the components without mapping get a new
         * uuid and are added to the mapping
         */
        void copy_components( ModelCopyMapping& mapping,
            const HorizonsStack< dimension >& horizons_stack );

        /*!
         * Create a conformal Horizon, add it to the stack and return its uuid
         */
        [[nodiscard]] const uuid& add_horizon();

        /*!
         * Create a conformal Horizon with the given uuid and add it to the
         * stack
         */
        void add_horizon( uuid horizon_id );

        /*!
         * Create a StratigraphicUnit, add it to the stack and return its uuid
         */
        [[nodiscard]] const uuid& add_stratigraphic_unit();

        /*!
         * Create a StratigraphicUnit with the given uuid and add it to the
         * stack
         */
        void add_stratigraphic_unit( uuid stratigraphic_unit_id );

        /*!
         * Split the StratigraphicUnit with a new Horizon: the unit is replaced
         * by two new units, one above and one under the new Horizon, which take
         * its relations with the Horizons above and under it. Return the uuids
         * of the new Horizon and units. The unit passed is removed
         * @exception OpenGeodeException if the unit is not in the stack (data
         * error)
         */
        InsertedHorizonInfo add_horizon_in_stratigraphic_unit(
            const StratigraphicUnit< dimension >& strati_unit );

        /*!
         * Set the Horizon directly above the StratigraphicUnit. Each component
         * has at most one component directly above and one under: a relation
         * conflicting with an existing one is ignored with a warning
         * @exception OpenGeodeException if the Horizon or the unit is not in
         * the stack (data error)
         */
        void set_horizon_above( const Horizon< dimension >& horizon_above,
            const StratigraphicUnit< dimension >& strati_unit_under );

        /*!
         * Set the Horizon directly under the StratigraphicUnit. Each component
         * has at most one component directly above and one under: a relation
         * conflicting with an existing one is ignored with a warning
         * @exception OpenGeodeException if the Horizon or the unit is not in
         * the stack (data error)
         */
        void set_horizon_under( const Horizon< dimension >& horizon_under,
            const StratigraphicUnit< dimension >& strati_unit_above );

        /*!
         * Remove the Horizon and its relations; the top and bottom horizons are
         * recomputed if they were set
         */
        void remove_horizon( const Horizon< dimension >& horizon );

        /*!
         * Remove the StratigraphicUnit and its relations; the top and bottom
         * horizons are recomputed if they were set
         */
        void remove_stratigraphic_unit(
            const StratigraphicUnit< dimension >& stratigraphic_unit );

        /*!
         * Compute the top and bottom Horizons from the relations, which are
         * needed to iterate on the stack (they are reset, with a warning, if
         * the stack has no Horizon)
         */
        void compute_top_and_bottom_horizons();

    private:
        void check_stack_components( const Horizon< dimension >& horizon,
            const StratigraphicUnit< dimension >& strati_unit ) const;

        void set_above_relation(
            const ComponentID& above, const ComponentID& under );

        /*!
         * Recomputes top and bottom horizons if they were already computed
         */
        void update_top_and_bottom_horizons();

    private:
        HorizonsStack< dimension >& horizons_stack_;
    };
    ALIAS_2D_AND_3D( HorizonsStackBuilder );
} // namespace geode
