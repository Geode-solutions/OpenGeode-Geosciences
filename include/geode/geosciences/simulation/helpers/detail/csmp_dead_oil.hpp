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

#include <optional>
#include <vector>

#include <absl/types/span.h>

#include <geode/geosciences/simulation/core/flow_model.hpp>
#include <geode/geosciences/simulation/core/fluid.hpp>

#include <geode/geosciences/simulation/common.hpp>

namespace geode::detail
{
    /*!
     * GEOS wetting phase of a two-phase fluid: water, or oil without water.
     * GEOS gives the wetting table to this phase whatever the table says.
     */
    [[nodiscard]] PHASE opengeode_geosciences_simulation_api geos_wetting_phase(
        absl::Span< const PHASE > phases );

    /*!
     * Dead-oil phase properties as computed by GEOS DeadOilFluid: oil and
     * gas formation volume factor and viscosity interpolated in their PVT
     * tables (constant beyond the table), water formation volume factor
     * B0 exp(-c (p - p_ref)) and constant viscosity.
     * Phases are indexed in the fluid phase order.
     * The fluid must be valid (no error of the simulation checks on it), its
     * data is copied.
     */
    class opengeode_geosciences_simulation_api DeadOilPvt
    {
    public:
        DeadOilPvt( const DeadOilFluid& fluid, COMPOSITION_BASIS basis );

        [[nodiscard]] index_t nb_phases() const
        {
            return static_cast< index_t >( phases_.size() );
        }

        [[nodiscard]] PHASE phase( index_t phase ) const
        {
            return phases_[phase].phase;
        }

        [[nodiscard]] double formation_volume_factor(
            index_t phase, double pressure ) const;

        /// Phase compressibility -dB/dp / B
        [[nodiscard]] double compressibility(
            index_t phase, double pressure ) const;

        [[nodiscard]] double viscosity( index_t phase, double pressure ) const;

        /// Mass density: surface density / B
        [[nodiscard]] double density( index_t phase, double pressure ) const;

        /*!
         * Phase saturations of a fluid of given global component fractions
         * (mole or mass fractions, in the fluid component order)
         */
        [[nodiscard]] std::vector< double > saturations(
            absl::Span< const double > composition, double pressure ) const;

    private:
        struct PhasePvt
        {
            PHASE phase;
            index_t component;
            double surface_density;
            // Molar weight on the mole basis, 1 on the mass basis
            double fraction_weight;
            // No table for water
            std::optional< HydrocarbonPvtTable > table;
        };

        [[nodiscard]] double formation_volume_factor_derivative(
            index_t phase, double pressure ) const;

    private:
        std::vector< PhasePvt > phases_;
        WaterPvt water_;
    };
} // namespace geode::detail
