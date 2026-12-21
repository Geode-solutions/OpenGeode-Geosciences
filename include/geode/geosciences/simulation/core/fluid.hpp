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
#include <string>
#include <string_view>
#include <vector>

#include <absl/types/span.h>

#include <geode/geosciences/simulation/common.hpp>

namespace bitsery
{
    class Access;
} // namespace bitsery

namespace geode
{
    /*!
     * Phase of a fluid
     */
    enum struct PHASE
    {
        oil,
        gas,
        water
    };

    /*!
     * Return the name of the Phase: oil, gas or water
     */
    [[nodiscard]] std::string_view opengeode_geosciences_simulation_api
        phase_name( PHASE phase );

    /*!
     * Component of a fluid, with its molar weight
     */
    struct opengeode_geosciences_simulation_api FluidComponent
    {
        /*!
         * Name of the component
         */
        std::string name;
        /*!
         * Molar weight in kg/mol
         */
        double molar_weight{ 0 };

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );
    };

    /*!
     * Thermal properties of a fluid
     */
    struct opengeode_geosciences_simulation_api FluidThermalProperties
    {
        /*!
         * Specific heat capacity in J/(kg.K)
         */
        double specific_heat_capacity{ 0 };
        /*!
         * Thermal expansion in 1/K
         */
        double thermal_expansion{ 0 };
        /*!
         * Viscosity temperature coefficient in 1/K
         */
        double viscosity_temperature_coefficient{ 0 };

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );
    };

    /*!
     * Fluid description shared by every simulator. The leaf classes are
     * SinglePhaseFluid, DeadOilFluid and Co2BrineFluid
     *
     * Leaf classes must never be renamed: their type name is written in saved
     * files.
     */
    class opengeode_geosciences_simulation_api FluidModel
    {
    public:
        virtual ~FluidModel();

        /*!
         * Return the name of the type of the fluid, written in the saved files
         */
        [[nodiscard]] virtual std::string_view type_name() const = 0;

        /*!
         * Return the list of the Phases, whose order gives the phase index of
         * every per-phase vector
         */
        [[nodiscard]] absl::Span< const PHASE > phases() const
        {
            return phases_;
        }

        /// Order gives the component index of every composition vector
        [[nodiscard]] absl::Span< const FluidComponent > components() const
        {
            return components_;
        }

    protected:
        FluidModel();
        FluidModel( std::vector< PHASE > phases,
            std::vector< FluidComponent > components );
        FluidModel( const FluidModel& );
        FluidModel( FluidModel&& ) noexcept;
        FluidModel& operator=( const FluidModel& );
        FluidModel& operator=( FluidModel&& ) noexcept;

        template < typename Archive >
        void serialize( Archive& archive );

    private:
        friend class bitsery::Access;
        std::vector< PHASE > phases_;
        std::vector< FluidComponent > components_;
    };

    /*!
     * Return the index of the component carried by the Phase, or std::nullopt
     * if the fluid has not one component per phase. The component index is the
     * phase index: simulator writers use it to translate phase based data into
     * component indices
     *
     * It is defined when the fluid has one component per phase, in the phase
     * order (e.g. dead oil or CO2-brine), and translates phase-based data such
     * as boundary fluid fractions.
     */
    [[nodiscard]] std::optional< index_t > opengeode_geosciences_simulation_api
        phase_component( const FluidModel& fluid, PHASE phase );

    /*!
     * Fluid with a single phase, described by a reference density and viscosity
     * and its compressibility
     */
    class opengeode_geosciences_simulation_api SinglePhaseFluid final
        : public FluidModel
    {
    public:
        /*!
         * Build an empty fluid
         */
        SinglePhaseFluid();
        /*!
         * Build a fluid from its phases and components, its reference density
         * in kg/m3, reference viscosity in Pa.s, compressibility and
         * viscosibility in 1/Pa, reference pressure in Pa and optional thermal
         * properties. The values are not validated (see BRepSimulator::check)
         */
        SinglePhaseFluid( std::vector< PHASE > phases,
            std::vector< FluidComponent > components,
            double reference_density,
            double reference_viscosity,
            double compressibility,
            double viscosibility,
            double reference_pressure,
            std::optional< FluidThermalProperties > thermal = std::nullopt );

        /*!
         * Return the name of the type (SinglePhaseFluid)
         */
        [[nodiscard]] static std::string_view type_name_static()
        {
            return "SinglePhaseFluid";
        }

        [[nodiscard]] std::string_view type_name() const final;

        /*!
         * Return the reference density in kg/m3
         */
        [[nodiscard]] double reference_density() const
        {
            return reference_density_;
        }

        /*!
         * Return the reference viscosity in Pa.s
         */
        [[nodiscard]] double reference_viscosity() const
        {
            return reference_viscosity_;
        }

        /*!
         * Return the compressibility in 1/Pa
         */
        [[nodiscard]] double compressibility() const
        {
            return compressibility_;
        }

        /*!
         * Return the viscosibility in 1/Pa
         */
        [[nodiscard]] double viscosibility() const
        {
            return viscosibility_;
        }

        /*!
         * Return the reference pressure in Pa
         */
        [[nodiscard]] double reference_pressure() const
        {
            return reference_pressure_;
        }

        /*!
         * Return the FluidThermalProperties, or std::nullopt if there are none
         */
        [[nodiscard]] const std::optional< FluidThermalProperties >&
            thermal() const
        {
            return thermal_;
        }

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );

    private:
        double reference_density_{ 0 };
        double reference_viscosity_{ 0 };
        double compressibility_{ 0 };
        double viscosibility_{ 0 };
        double reference_pressure_{ 0 };
        std::optional< FluidThermalProperties > thermal_;
    };

    /*!
     * Formation volume factor and viscosity of a hydrocarbon phase versus
     * pressure (PVDO or PVDG like table)
     */
    struct opengeode_geosciences_simulation_api HydrocarbonPvtTable
    {
        /*!
         * Phase of the table (oil or gas)
         */
        PHASE phase{ PHASE::oil };
        /*!
         * Pressures in Pa, strictly increasing
         */
        std::vector< double > pressures;
        /*!
         * Formation volume factor for each pressure
         */
        std::vector< double > formation_volume_factors;
        /*!
         * Viscosity in Pa.s for each pressure
         */
        std::vector< double > viscosities;

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );
    };

    /*!
     * Water properties (PVTW like)
     */
    struct opengeode_geosciences_simulation_api WaterPvt
    {
        /*!
         * Reference pressure in Pa
         */
        double reference_pressure{ 0 };
        /*!
         * Formation volume factor at the reference pressure
         */
        double formation_volume_factor{ 1 };
        /*!
         * Compressibility in 1/Pa
         */
        double compressibility{ 0 };
        /*!
         * Viscosity in Pa.s
         */
        double viscosity{ 0 };

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );
    };

    /*!
     * Black oil fluid without dissolved gas: oil, gas and water described by
     * PVT tables
     */
    class opengeode_geosciences_simulation_api DeadOilFluid final
        : public FluidModel
    {
    public:
        /*!
         * Build an empty fluid
         */
        DeadOilFluid();
        /*!
         * Build a fluid from its phases and components, its surface densities
         * in kg/m3 (one per phase), one HydrocarbonPvtTable per oil or gas
         * phase, and the WaterPvt, required if and only if water is a phase.
         * The values are not validated (see BRepSimulator::check)
         */
        DeadOilFluid( std::vector< PHASE > phases,
            std::vector< FluidComponent > components,
            std::vector< double > surface_densities,
            std::vector< HydrocarbonPvtTable > hydrocarbon_pvt,
            std::optional< WaterPvt > water_pvt = std::nullopt );

        /*!
         * Return the name of the type (DeadOilFluid)
         */
        [[nodiscard]] static std::string_view type_name_static()
        {
            return "DeadOilFluid";
        }

        [[nodiscard]] std::string_view type_name() const final;

        /*!
         * Return the surface densities in kg/m3, one per phase
         */
        [[nodiscard]] absl::Span< const double > surface_densities() const
        {
            return surface_densities_;
        }

        /// One per oil/gas phase
        [[nodiscard]] absl::Span< const HydrocarbonPvtTable >
            hydrocarbon_pvt() const
        {
            return hydrocarbon_pvt_;
        }

        /*!
         * Return the WaterPvt, or std::nullopt if water is not a phase
         */
        [[nodiscard]] const std::optional< WaterPvt >& water_pvt() const
        {
            return water_pvt_;
        }

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );

    private:
        std::vector< double > surface_densities_;
        std::vector< HydrocarbonPvtTable > hydrocarbon_pvt_;
        std::optional< WaterPvt > water_pvt_;
    };

    /*!
     * Correlation computing the properties of a CO2-brine fluid
     */
    enum struct CO2_BRINE_CORRELATION
    {
        phillips,
        ezrokhi
    };

    /*!
     * Range of validity of a correlation, with the step of its table
     */
    struct opengeode_geosciences_simulation_api ValidityRange
    {
        /*!
         * Lower bound
         */
        double min{ 0 };
        /*!
         * Upper bound
         */
        double max{ 0 };
        /*!
         * Step of the table
         */
        double step{ 0 };

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );
    };

    /*!
     * CO2-brine fluid computed from correlations. The thermal behavior is part
     * of the correlation: the simulator writers select the thermal variant for
     * a thermal problem
     */
    class opengeode_geosciences_simulation_api Co2BrineFluid final
        : public FluidModel
    {
    public:
        /*!
         * Build an empty fluid
         */
        Co2BrineFluid();
        /*!
         * Build a fluid from its phases and components, the
         * CO2_BRINE_CORRELATION, the salinity in mol/kg, the validity ranges of
         * the pressure (Pa) and of the temperature (K) and the coefficients of
         * the ezrokhi correlation. The values are not validated (see
         * BRepSimulator::check)
         */
        Co2BrineFluid( std::vector< PHASE > phases,
            std::vector< FluidComponent > components,
            CO2_BRINE_CORRELATION correlation,
            double salinity,
            ValidityRange pressure_range,
            ValidityRange temperature_range,
            std::vector< double > ezrokhi_density_coefficients = {},
            std::vector< double > ezrokhi_viscosity_coefficients = {} );

        /*!
         * Return the name of the type (Co2BrineFluid)
         */
        [[nodiscard]] static std::string_view type_name_static()
        {
            return "Co2BrineFluid";
        }

        [[nodiscard]] std::string_view type_name() const final;

        /*!
         * Return the CO2_BRINE_CORRELATION
         */
        [[nodiscard]] CO2_BRINE_CORRELATION correlation() const
        {
            return correlation_;
        }

        /*!
         * Return the salinity in mol/kg
         */
        [[nodiscard]] double salinity() const
        {
            return salinity_;
        }

        /*!
         * Return the ValidityRange of the pressure in Pa
         */
        [[nodiscard]] const ValidityRange& pressure_range() const
        {
            return pressure_range_;
        }

        /*!
         * Return the ValidityRange of the temperature in K
         */
        [[nodiscard]] const ValidityRange& temperature_range() const
        {
            return temperature_range_;
        }

        /*!
         * Return the coefficients of the ezrokhi density correlation
         */
        [[nodiscard]] absl::Span< const double >
            ezrokhi_density_coefficients() const
        {
            return ezrokhi_density_coefficients_;
        }

        /*!
         * Return the coefficients of the ezrokhi viscosity correlation
         */
        [[nodiscard]] absl::Span< const double >
            ezrokhi_viscosity_coefficients() const
        {
            return ezrokhi_viscosity_coefficients_;
        }

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );

    private:
        CO2_BRINE_CORRELATION correlation_{ CO2_BRINE_CORRELATION::phillips };
        double salinity_{ 0 };
        ValidityRange pressure_range_;
        ValidityRange temperature_range_;
        std::vector< double > ezrokhi_density_coefficients_;
        std::vector< double > ezrokhi_viscosity_coefficients_;
    };
} // namespace geode
