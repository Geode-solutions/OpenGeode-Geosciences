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

#include <geode/geosciences/simulation/helpers/detail/csmp_dead_oil.hpp>

#include <cmath>

#include <absl/algorithm/container.h>

#include <geode/basic/range.hpp>

#include <geode/geosciences/simulation/helpers/detail/linear_table.hpp>

namespace geode::detail
{
    PHASE geos_wetting_phase( absl::Span< const PHASE > phases )
    {
        if( absl::c_linear_search( phases, PHASE::water ) )
        {
            return PHASE::water;
        }
        return PHASE::oil;
    }

    DeadOilPvt::DeadOilPvt( const DeadOilFluid& fluid, COMPOSITION_BASIS basis )
        : water_{ fluid.water_pvt().value_or( WaterPvt{} ) }
    {
        const auto fluid_phases = fluid.phases();
        for( const auto phase : Indices{ fluid_phases } )
        {
            auto& pvt = phases_.emplace_back();
            pvt.phase = fluid_phases[phase];
            pvt.component = phase_component( fluid, pvt.phase ).value();
            pvt.surface_density = fluid.surface_densities()[phase];
            pvt.fraction_weight =
                basis == COMPOSITION_BASIS::mole
                    ? fluid.components()[pvt.component].molar_weight
                    : 1.;
            for( const auto& table : fluid.hydrocarbon_pvt() )
            {
                if( table.phase == pvt.phase )
                {
                    pvt.table = &table;
                }
            }
        }
    }

    double DeadOilPvt::formation_volume_factor(
        index_t phase, double pressure ) const
    {
        if( const auto* table = phases_[phase].table )
        {
            return linear_table_value(
                table->pressures, table->formation_volume_factors, pressure )
                .value;
        }
        return water_.formation_volume_factor
               * std::exp( -water_.compressibility
                           * ( pressure - water_.reference_pressure ) );
    }

    double DeadOilPvt::formation_volume_factor_derivative(
        index_t phase, double pressure ) const
    {
        if( const auto* table = phases_[phase].table )
        {
            return linear_table_value(
                table->pressures, table->formation_volume_factors, pressure )
                .derivative;
        }
        return -water_.compressibility
               * formation_volume_factor( phase, pressure );
    }

    double DeadOilPvt::compressibility( index_t phase, double pressure ) const
    {
        return -formation_volume_factor_derivative( phase, pressure )
               / formation_volume_factor( phase, pressure );
    }

    double DeadOilPvt::viscosity( index_t phase, double pressure ) const
    {
        if( const auto* table = phases_[phase].table )
        {
            return linear_table_value(
                table->pressures, table->viscosities, pressure )
                .value;
        }
        return water_.viscosity;
    }

    double DeadOilPvt::density( index_t phase, double pressure ) const
    {
        return phases_[phase].surface_density
               / formation_volume_factor( phase, pressure );
    }

    std::vector< double > DeadOilPvt::saturations(
        absl::Span< const double > composition, double pressure ) const
    {
        std::vector< double > volumes( phases_.size() );
        double total{ 0 };
        for( const auto phase : Indices{ phases_ } )
        {
            const auto& pvt = phases_[phase];
            volumes[phase] = composition[pvt.component] * pvt.fraction_weight
                             / density( phase, pressure );
            total += volumes[phase];
        }
        for( auto& volume : volumes )
        {
            volume /= total;
        }
        return volumes;
    }
} // namespace geode::detail
