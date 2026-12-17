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

#include <geode/geosciences/simulation/helpers/simulation_catalog.hpp>

#include <array>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>

#include <absl/strings/str_cat.h>

#include <geode/geosciences/simulation/core/fluid.hpp>
#include <geode/geosciences/simulation/core/physical_problem.hpp>
#include <geode/geosciences/simulation/core/saturation_functions.hpp>
#include <geode/geosciences/simulation/helpers/internal/simulation_checker_helpers.hpp>

namespace
{
    using geode::PARAMETER_GROUP;
    using geode::PARAMETER_ITEM;
    using geode::PARAMETER_TARGET;
    using geode::PARAMETER_VALUE_TYPE;
    using geode::ParameterDescription;
    using geode::ParameterOption;
    using geode::SIMULATION_FLOW;
    using geode::SimulationDescription;
    using geode::internal::FINITE;
    using geode::internal::FRACTION;
    using geode::internal::NON_NEGATIVE;
    using geode::internal::POSITIVE;
    using geode::internal::POSITIVE_FRACTION;
    using geode::internal::RESIDUAL_SATURATION;
    using Parameters = std::vector< ParameterDescription >;
    using Options = std::vector< ParameterOption >;

    constexpr auto PHYSICAL = PARAMETER_GROUP::physical_properties;
    constexpr auto BOUNDARY = PARAMETER_GROUP::boundary_conditions;
    constexpr auto TIME = PARAMETER_GROUP::time_and_outputs;

    constexpr auto MATERIAL = PARAMETER_ITEM::material;
    constexpr auto COMPONENT = PARAMETER_ITEM::component;
    constexpr auto PVT_TABLE = PARAMETER_ITEM::pvt_table;
    constexpr auto INITIAL_CONDITION = PARAMETER_ITEM::initial_condition;
    constexpr auto SOURCE_TERM = PARAMETER_ITEM::source_term;
    constexpr auto HEAT_SOURCE = PARAMETER_ITEM::heat_source;

    constexpr auto BOOLEAN = PARAMETER_VALUE_TYPE::boolean;
    constexpr auto NUMBER = PARAMETER_VALUE_TYPE::number;
    constexpr auto STRING = PARAMETER_VALUE_TYPE::string;
    constexpr auto VECTOR3 = PARAMETER_VALUE_TYPE::vector3;

    // The bounds of the range the checker tests the value with
    void set_range( ParameterDescription& parameter,
        const geode::internal::ValidRange& range )
    {
        parameter.minimum = range.minimum;
        parameter.maximum = range.maximum;
    }

    // Options without nested parameters
    Options string_options( std::initializer_list< std::string_view > values )
    {
        Options options;
        for( const auto value : values )
        {
            options.push_back( { std::string{ value }, {} } );
        }
        return options;
    }

    Options phase_options()
    {
        return string_options( { "oil", "gas", "water" } );
    }

    bool has_flow( const SimulationDescription& simulation )
    {
        return simulation.flow != SIMULATION_FLOW::none;
    }

    bool is_multiphase( const SimulationDescription& simulation )
    {
        return simulation.flow == SIMULATION_FLOW::multiphase;
    }

    Parameters single_phase_fluid_parameters(
        const SimulationDescription& simulation )
    {
        Parameters parameters;

        ParameterDescription density;
        density.name = "fluid_reference_density";
        density.group = PHYSICAL;
        density.value_type = NUMBER;
        density.mandatory = true;
        set_range( density, POSITIVE );
        density.unit = "kg/m3";
        density.description = "Density at the reference pressure";
        parameters.push_back( std::move( density ) );

        ParameterDescription viscosity;
        viscosity.name = "fluid_reference_viscosity";
        viscosity.group = PHYSICAL;
        viscosity.value_type = NUMBER;
        viscosity.mandatory = true;
        set_range( viscosity, POSITIVE );
        viscosity.unit = "Pa.s";
        viscosity.description = "Viscosity at the reference pressure";
        parameters.push_back( std::move( viscosity ) );

        ParameterDescription compressibility;
        compressibility.name = "fluid_compressibility";
        compressibility.group = PHYSICAL;
        compressibility.value_type = NUMBER;
        compressibility.default_value = 0.;
        set_range( compressibility, NON_NEGATIVE );
        compressibility.unit = "1/Pa";
        compressibility.description = "Fluid compressibility";
        parameters.push_back( std::move( compressibility ) );

        ParameterDescription viscosibility;
        viscosibility.name = "fluid_viscosibility";
        viscosibility.group = PHYSICAL;
        viscosibility.value_type = NUMBER;
        viscosibility.default_value = 0.;
        viscosibility.unit = "1/Pa";
        viscosibility.description = "Viscosity variation with pressure";
        parameters.push_back( std::move( viscosibility ) );

        ParameterDescription reference_pressure;
        reference_pressure.name = "fluid_reference_pressure";
        reference_pressure.group = PHYSICAL;
        reference_pressure.value_type = NUMBER;
        reference_pressure.default_value = 0.;
        reference_pressure.unit = "Pa";
        reference_pressure.description =
            "Pressure of the reference density and viscosity";
        parameters.push_back( std::move( reference_pressure ) );

        if( simulation.thermal )
        {
            ParameterDescription heat_capacity;
            heat_capacity.name = "fluid_specific_heat_capacity";
            heat_capacity.group = PHYSICAL;
            heat_capacity.value_type = NUMBER;
            heat_capacity.mandatory = true;
            set_range( heat_capacity, POSITIVE );
            heat_capacity.unit = "J/(kg.K)";
            heat_capacity.description = "Specific heat capacity of the fluid";
            parameters.push_back( std::move( heat_capacity ) );

            ParameterDescription thermal_expansion;
            thermal_expansion.name = "fluid_thermal_expansion";
            thermal_expansion.group = PHYSICAL;
            thermal_expansion.value_type = NUMBER;
            thermal_expansion.default_value = 0.;
            thermal_expansion.unit = "1/K";
            thermal_expansion.description = "Thermal expansion of the fluid";
            parameters.push_back( std::move( thermal_expansion ) );

            ParameterDescription viscosity_temperature;
            viscosity_temperature.name =
                "fluid_viscosity_temperature_coefficient";
            viscosity_temperature.group = PHYSICAL;
            viscosity_temperature.value_type = NUMBER;
            viscosity_temperature.default_value = 0.;
            viscosity_temperature.unit = "1/K";
            viscosity_temperature.description =
                "Viscosity variation with temperature";
            parameters.push_back( std::move( viscosity_temperature ) );
        }
        return parameters;
    }

    Parameters dead_oil_parameters()
    {
        Parameters parameters;

        ParameterDescription surface_densities;
        surface_densities.name = "surface_densities";
        surface_densities.group = PHYSICAL;
        surface_densities.value_type = NUMBER;
        surface_densities.mandatory = true;
        surface_densities.is_list = true;
        set_range( surface_densities, POSITIVE );
        surface_densities.unit = "kg/m3";
        surface_densities.description =
            "Density at surface conditions of each phase, one per phase in "
            "the fluid_phases order";
        parameters.push_back( std::move( surface_densities ) );

        ParameterDescription pvt_phase;
        pvt_phase.name = "pvt_phase";
        pvt_phase.item = PVT_TABLE;
        pvt_phase.group = PHYSICAL;
        pvt_phase.value_type = STRING;
        pvt_phase.default_value = std::string{ "oil" };
        pvt_phase.options = string_options( { "oil", "gas" } );
        pvt_phase.description = "Phase of the PVT table: one table per oil "
                                "and gas phase of the fluid";
        parameters.push_back( std::move( pvt_phase ) );

        ParameterDescription pvt_pressures;
        pvt_pressures.name = "pvt_pressures";
        pvt_pressures.item = PVT_TABLE;
        pvt_pressures.group = PHYSICAL;
        pvt_pressures.value_type = NUMBER;
        pvt_pressures.mandatory = true;
        pvt_pressures.is_list = true;
        pvt_pressures.unit = "Pa";
        pvt_pressures.description =
            "Pressures of the PVT table, at least 2, strictly increasing";
        parameters.push_back( std::move( pvt_pressures ) );

        ParameterDescription pvt_volume_factors;
        pvt_volume_factors.name = "pvt_formation_volume_factors";
        pvt_volume_factors.item = PVT_TABLE;
        pvt_volume_factors.group = PHYSICAL;
        pvt_volume_factors.value_type = NUMBER;
        pvt_volume_factors.mandatory = true;
        pvt_volume_factors.is_list = true;
        set_range( pvt_volume_factors, POSITIVE );
        pvt_volume_factors.description =
            "Formation volume factor at each pressure of the PVT table, one "
            "per pressure";
        parameters.push_back( std::move( pvt_volume_factors ) );

        ParameterDescription pvt_viscosities;
        pvt_viscosities.name = "pvt_viscosities";
        pvt_viscosities.item = PVT_TABLE;
        pvt_viscosities.group = PHYSICAL;
        pvt_viscosities.value_type = NUMBER;
        pvt_viscosities.mandatory = true;
        pvt_viscosities.is_list = true;
        set_range( pvt_viscosities, POSITIVE );
        pvt_viscosities.unit = "Pa.s";
        pvt_viscosities.description =
            "Viscosity at each pressure of the PVT table, one per pressure";
        parameters.push_back( std::move( pvt_viscosities ) );

        ParameterDescription water_pressure;
        water_pressure.name = "water_reference_pressure";
        water_pressure.group = PHYSICAL;
        water_pressure.value_type = NUMBER;
        water_pressure.default_value = 0.;
        water_pressure.unit = "Pa";
        water_pressure.description = "Reference pressure of the water PVT, "
                                     "given if and only if water is a phase";
        parameters.push_back( std::move( water_pressure ) );

        ParameterDescription water_volume_factor;
        water_volume_factor.name = "water_formation_volume_factor";
        water_volume_factor.group = PHYSICAL;
        water_volume_factor.value_type = NUMBER;
        water_volume_factor.default_value = 1.;
        set_range( water_volume_factor, POSITIVE );
        water_volume_factor.description =
            "Water formation volume factor at the reference pressure, given "
            "if and only if water is a phase";
        parameters.push_back( std::move( water_volume_factor ) );

        ParameterDescription water_compressibility;
        water_compressibility.name = "water_compressibility";
        water_compressibility.group = PHYSICAL;
        water_compressibility.value_type = NUMBER;
        water_compressibility.default_value = 0.;
        set_range( water_compressibility, NON_NEGATIVE );
        water_compressibility.unit = "1/Pa";
        water_compressibility.description =
            "Water compressibility, given if and only if water is a phase";
        parameters.push_back( std::move( water_compressibility ) );

        ParameterDescription water_viscosity;
        water_viscosity.name = "water_viscosity";
        water_viscosity.group = PHYSICAL;
        water_viscosity.value_type = NUMBER;
        set_range( water_viscosity, POSITIVE );
        water_viscosity.unit = "Pa.s";
        water_viscosity.description =
            "Water viscosity, required if and only if water is a phase";
        parameters.push_back( std::move( water_viscosity ) );

        return parameters;
    }

    void add_validity_range_parameters(
        std::string_view name, std::string_view unit, Parameters& parameters )
    {
        const auto prefix = absl::StrCat( name, "_range_" );

        ParameterDescription minimum;
        minimum.name = absl::StrCat( prefix, "min" );
        minimum.group = PHYSICAL;
        minimum.value_type = NUMBER;
        minimum.mandatory = true;
        minimum.unit = std::string{ unit };
        minimum.description = absl::StrCat(
            "Minimum ", name, " of the correlation tables, below the maximum" );
        parameters.push_back( std::move( minimum ) );

        ParameterDescription maximum;
        maximum.name = absl::StrCat( prefix, "max" );
        maximum.group = PHYSICAL;
        maximum.value_type = NUMBER;
        maximum.mandatory = true;
        maximum.unit = std::string{ unit };
        maximum.description = absl::StrCat(
            "Maximum ", name, " of the correlation tables, above the minimum" );
        parameters.push_back( std::move( maximum ) );

        ParameterDescription step;
        step.name = absl::StrCat( prefix, "step" );
        step.group = PHYSICAL;
        step.value_type = NUMBER;
        step.mandatory = true;
        set_range( step, POSITIVE );
        step.unit = std::string{ unit };
        step.description =
            absl::StrCat( name, " step of the correlation tables" );
        parameters.push_back( std::move( step ) );
    }

    Parameters co2_brine_parameters()
    {
        Parameters parameters;

        ParameterDescription correlation;
        correlation.name = "brine_correlation";
        correlation.group = PHYSICAL;
        correlation.value_type = STRING;
        correlation.default_value = std::string{ "phillips" };
        correlation.options = string_options( { "phillips", "ezrokhi" } );
        correlation.description = "Correlation of the brine properties";
        parameters.push_back( std::move( correlation ) );

        ParameterDescription salinity;
        salinity.name = "brine_salinity";
        salinity.group = PHYSICAL;
        salinity.value_type = NUMBER;
        salinity.default_value = 0.;
        set_range( salinity, NON_NEGATIVE );
        salinity.unit = "mol/kg";
        salinity.description = "Brine salinity";
        parameters.push_back( std::move( salinity ) );

        ParameterDescription density_coefficients;
        density_coefficients.name = "ezrokhi_density_coefficients";
        density_coefficients.group = PHYSICAL;
        density_coefficients.value_type = NUMBER;
        density_coefficients.is_list = true;
        density_coefficients.description =
            "Density coefficients of the ezrokhi correlation, only read with "
            "brine_correlation ezrokhi";
        parameters.push_back( std::move( density_coefficients ) );

        ParameterDescription viscosity_coefficients;
        viscosity_coefficients.name = "ezrokhi_viscosity_coefficients";
        viscosity_coefficients.group = PHYSICAL;
        viscosity_coefficients.value_type = NUMBER;
        viscosity_coefficients.is_list = true;
        viscosity_coefficients.description =
            "Viscosity coefficients of the ezrokhi correlation, only read "
            "with brine_correlation ezrokhi";
        parameters.push_back( std::move( viscosity_coefficients ) );

        add_validity_range_parameters( "pressure", "Pa", parameters );
        add_validity_range_parameters( "temperature", "K", parameters );
        return parameters;
    }

    void add_fluid_parameters(
        const SimulationDescription& simulation, Parameters& parameters )
    {
        ParameterDescription fluid;
        fluid.name = "fluid_type";
        fluid.group = PHYSICAL;
        fluid.value_type = STRING;
        fluid.mandatory = true;
        fluid.description = "Fluid model of the flow";
        if( is_multiphase( simulation ) )
        {
            ParameterDescription basis;
            basis.name = "flow_basis";
            basis.group = PHYSICAL;
            basis.value_type = STRING;
            basis.default_value = std::string{ "mole" };
            basis.options = string_options( { "mole", "mass" } );
            basis.description =
                "Basis of the compositions and of the source term rates";
            parameters.push_back( std::move( basis ) );

            fluid.options.push_back(
                { std::string{ geode::DeadOilFluid::type_name_static() },
                    dead_oil_parameters() } );
            fluid.options.push_back(
                { std::string{ geode::Co2BrineFluid::type_name_static() },
                    co2_brine_parameters() } );
        }
        else
        {
            fluid.options.push_back(
                { std::string{ geode::SinglePhaseFluid::type_name_static() },
                    single_phase_fluid_parameters( simulation ) } );
        }
        parameters.push_back( std::move( fluid ) );

        ParameterDescription phases;
        phases.name = "fluid_phases";
        phases.group = PHYSICAL;
        phases.value_type = STRING;
        phases.mandatory = true;
        phases.is_list = true;
        phases.options = phase_options();
        phases.description =
            "Fluid phases, each one once; their order gives the order of "
            "every per-phase list. SinglePhaseFluid: 1 phase, DeadOilFluid: 2 "
            "or 3, Co2BrineFluid: gas and water";
        parameters.push_back( std::move( phases ) );

        ParameterDescription component_name;
        component_name.name = "component_name";
        component_name.item = COMPONENT;
        component_name.group = PHYSICAL;
        component_name.value_type = STRING;
        component_name.mandatory = true;
        component_name.description =
            "Unique name of the fluid component. SinglePhaseFluid: 1 "
            "component, DeadOilFluid: one per phase, Co2BrineFluid: 2; their "
            "order gives the order of the compositions";
        parameters.push_back( std::move( component_name ) );

        ParameterDescription molar_weight;
        molar_weight.name = "component_molar_weight";
        molar_weight.item = COMPONENT;
        molar_weight.group = PHYSICAL;
        molar_weight.value_type = NUMBER;
        molar_weight.default_value = 0.;
        set_range( molar_weight, NON_NEGATIVE );
        molar_weight.unit = "kg/mol";
        molar_weight.description = "Molar weight of the fluid component";
        parameters.push_back( std::move( molar_weight ) );
    }

    Parameters brooks_corey_relative_permeability_parameters()
    {
        Parameters parameters;

        ParameterDescription residual_saturations;
        residual_saturations.name =
            "relative_permeability_residual_saturations";
        residual_saturations.item = MATERIAL;
        residual_saturations.group = PHYSICAL;
        residual_saturations.value_type = NUMBER;
        residual_saturations.mandatory = true;
        residual_saturations.is_list = true;
        set_range( residual_saturations, RESIDUAL_SATURATION );
        residual_saturations.description =
            "Residual saturation of each phase, in the "
            "relative_permeability_phases order, with a sum below 1";
        parameters.push_back( std::move( residual_saturations ) );

        ParameterDescription exponents;
        exponents.name = "relative_permeability_exponents";
        exponents.item = MATERIAL;
        exponents.group = PHYSICAL;
        exponents.value_type = NUMBER;
        exponents.mandatory = true;
        exponents.is_list = true;
        set_range( exponents, POSITIVE );
        exponents.description = "Brooks-Corey exponent of each phase, in the "
                                "relative_permeability_phases order";
        parameters.push_back( std::move( exponents ) );

        ParameterDescription max_values;
        max_values.name = "relative_permeability_max_values";
        max_values.item = MATERIAL;
        max_values.group = PHYSICAL;
        max_values.value_type = NUMBER;
        max_values.mandatory = true;
        max_values.is_list = true;
        set_range( max_values, FRACTION );
        max_values.description =
            "Maximum relative permeability of each phase, in the "
            "relative_permeability_phases order";
        parameters.push_back( std::move( max_values ) );

        return parameters;
    }

    // Tables of two phases: wetting and non wetting phases, then the
    // columns of their saturation tables
    Parameters two_phase_table_parameters( std::string_view law,
        PARAMETER_ITEM table_item,
        absl::Span< const std::pair< std::string_view, std::string_view > >
            tables,
        std::string_view value_unit )
    {
        Parameters parameters;

        ParameterDescription wetting_phase;
        wetting_phase.name = absl::StrCat( law, "_wetting_phase" );
        wetting_phase.item = table_item;
        wetting_phase.group = PHYSICAL;
        wetting_phase.value_type = STRING;
        wetting_phase.default_value = std::string{ "water" };
        wetting_phase.options = phase_options();
        wetting_phase.description = "Wetting phase of the table, a fluid phase";
        parameters.push_back( std::move( wetting_phase ) );

        ParameterDescription non_wetting_phase;
        non_wetting_phase.name = absl::StrCat( law, "_non_wetting_phase" );
        non_wetting_phase.item = table_item;
        non_wetting_phase.group = PHYSICAL;
        non_wetting_phase.value_type = STRING;
        non_wetting_phase.default_value = std::string{ "oil" };
        non_wetting_phase.options = phase_options();
        non_wetting_phase.description =
            "Non-wetting phase of the table, another fluid phase";
        parameters.push_back( std::move( non_wetting_phase ) );

        for( const auto& [table, meaning] : tables )
        {
            ParameterDescription saturations;
            saturations.name = absl::StrCat( table, "_saturations" );
            saturations.item = table_item;
            saturations.group = PHYSICAL;
            saturations.value_type = NUMBER;
            saturations.mandatory = true;
            saturations.is_list = true;
            set_range( saturations, FRACTION );
            saturations.description =
                absl::StrCat( "Saturations of the table of ", meaning,
                    ", at least 2, strictly increasing" );
            parameters.push_back( std::move( saturations ) );

            ParameterDescription values;
            values.name = absl::StrCat( table, "_values" );
            values.item = table_item;
            values.group = PHYSICAL;
            values.value_type = NUMBER;
            values.mandatory = true;
            values.is_list = true;
            set_range( values, value_unit.empty() ? FRACTION : FINITE );
            values.unit = std::string{ value_unit };
            values.description = absl::StrCat( "Value of ", meaning,
                " at each saturation of the table, one per saturation" );
            parameters.push_back( std::move( values ) );
        }
        return parameters;
    }

    Parameters table_relative_permeability_parameters()
    {
        constexpr std::array< std::pair< std::string_view, std::string_view >,
            2 >
            TABLES{ { { "wetting_kr",
                          "the wetting phase relative permeability versus "
                          "its saturation" },
                { "non_wetting_kr", "the non-wetting phase relative "
                                    "permeability versus its saturation" } } };
        return two_phase_table_parameters( "relative_permeability",
            PARAMETER_ITEM::relative_permeability_table, TABLES, "" );
    }

    Parameters brooks_corey_capillary_pressure_parameters()
    {
        Parameters parameters;

        ParameterDescription residual_saturations;
        residual_saturations.name = "capillary_residual_saturations";
        residual_saturations.item = MATERIAL;
        residual_saturations.group = PHYSICAL;
        residual_saturations.value_type = NUMBER;
        residual_saturations.mandatory = true;
        residual_saturations.is_list = true;
        set_range( residual_saturations, RESIDUAL_SATURATION );
        residual_saturations.description =
            "Residual saturation of each phase, in the "
            "capillary_pressure_phases order, with a sum below 1";
        parameters.push_back( std::move( residual_saturations ) );

        ParameterDescription entry_pressures;
        entry_pressures.name = "capillary_entry_pressures";
        entry_pressures.item = MATERIAL;
        entry_pressures.group = PHYSICAL;
        entry_pressures.value_type = NUMBER;
        entry_pressures.mandatory = true;
        entry_pressures.is_list = true;
        set_range( entry_pressures, NON_NEGATIVE );
        entry_pressures.unit = "Pa";
        entry_pressures.description = "Entry pressure of each phase, in the "
                                      "capillary_pressure_phases order";
        parameters.push_back( std::move( entry_pressures ) );

        ParameterDescription distribution_indices;
        distribution_indices.name = "capillary_pore_size_distribution_indices";
        distribution_indices.item = MATERIAL;
        distribution_indices.group = PHYSICAL;
        distribution_indices.value_type = NUMBER;
        distribution_indices.mandatory = true;
        distribution_indices.is_list = true;
        set_range( distribution_indices, POSITIVE );
        distribution_indices.description =
            "Pore size distribution index (lambda) of each phase, in the "
            "capillary_pressure_phases order: Pc = entry_pressure * "
            "Se^(-1/lambda)";
        parameters.push_back( std::move( distribution_indices ) );

        return parameters;
    }

    Parameters table_capillary_pressure_parameters()
    {
        constexpr std::array< std::pair< std::string_view, std::string_view >,
            1 >
            TABLES{ { { "capillary_pressure",
                "the capillary pressure versus the "
                "wetting phase saturation" } } };
        return two_phase_table_parameters( "capillary_pressure",
            PARAMETER_ITEM::capillary_pressure_table, TABLES, "Pa" );
    }

    void add_saturation_function_parameters( Parameters& parameters )
    {
        ParameterDescription relative_permeability;
        relative_permeability.name = "relative_permeability_type";
        relative_permeability.item = MATERIAL;
        relative_permeability.group = PHYSICAL;
        relative_permeability.value_type = STRING;
        relative_permeability.mandatory = true;
        relative_permeability.options.push_back(
            { std::string{
                  geode::BrooksCoreyRelativePermeability::type_name_static() },
                brooks_corey_relative_permeability_parameters() } );
        relative_permeability.options.push_back(
            { std::string{
                  geode::TableRelativePermeability::type_name_static() },
                table_relative_permeability_parameters() } );
        relative_permeability.description =
            "Relative permeability law of the material";
        parameters.push_back( std::move( relative_permeability ) );

        ParameterDescription relative_permeability_phases;
        relative_permeability_phases.name = "relative_permeability_phases";
        relative_permeability_phases.item = MATERIAL;
        relative_permeability_phases.group = PHYSICAL;
        relative_permeability_phases.value_type = STRING;
        relative_permeability_phases.mandatory = true;
        relative_permeability_phases.is_list = true;
        relative_permeability_phases.options = phase_options();
        relative_permeability_phases.description =
            "Phases of the relative permeability law: the fluid phases. "
            "Their order gives the order of the per-phase lists; a table law "
            "has one table less than phases";
        parameters.push_back( std::move( relative_permeability_phases ) );

        ParameterDescription capillary_pressure;
        capillary_pressure.name = "capillary_pressure_type";
        capillary_pressure.item = MATERIAL;
        capillary_pressure.group = PHYSICAL;
        capillary_pressure.value_type = STRING;
        capillary_pressure.options.push_back(
            { std::string{
                  geode::BrooksCoreyCapillaryPressure::type_name_static() },
                brooks_corey_capillary_pressure_parameters() } );
        capillary_pressure.options.push_back(
            { std::string{ geode::TableCapillaryPressure::type_name_static() },
                table_capillary_pressure_parameters() } );
        capillary_pressure.description = "Capillary pressure law of the "
                                         "material, none for no capillary "
                                         "pressure";
        parameters.push_back( std::move( capillary_pressure ) );

        ParameterDescription capillary_pressure_phases;
        capillary_pressure_phases.name = "capillary_pressure_phases";
        capillary_pressure_phases.item = MATERIAL;
        capillary_pressure_phases.group = PHYSICAL;
        capillary_pressure_phases.value_type = STRING;
        capillary_pressure_phases.is_list = true;
        capillary_pressure_phases.options = phase_options();
        capillary_pressure_phases.description =
            "Phases of the capillary pressure law, fluid phases (all of them "
            "for Brooks-Corey). Their order gives the order of the per-phase "
            "lists; a table law has at most one table less than phases";
        parameters.push_back( std::move( capillary_pressure_phases ) );
    }

    void add_material_parameters(
        const SimulationDescription& simulation, Parameters& parameters )
    {
        const std::string zero_with_mechanics{
            simulation.mechanics
                ? ", must be 0 with solid mechanics: the Biot coefficient "
                  "gives the pore compressibility"
                : ""
        };

        ParameterDescription name;
        name.name = "material_name";
        name.item = MATERIAL;
        name.group = PHYSICAL;
        name.value_type = STRING;
        name.mandatory = true;
        name.description = "Unique name of the rock material; the problem "
                           "needs at least one material";
        parameters.push_back( std::move( name ) );

        ParameterDescription regions;
        regions.name = "material_regions";
        regions.item = MATERIAL;
        regions.group = PHYSICAL;
        regions.value_type = STRING;
        regions.is_list = true;
        regions.description =
            "Uuids of the model components or collections (Blocks, "
            "StratigraphicUnits...) of the material, each one once; empty "
            "means every region without another material, for at most one "
            "material";
        parameters.push_back( std::move( regions ) );

        ParameterDescription pore_compressibility;
        pore_compressibility.name = "pore_compressibility";
        pore_compressibility.item = MATERIAL;
        pore_compressibility.group = PHYSICAL;
        pore_compressibility.value_type = NUMBER;
        pore_compressibility.default_value = 0.;
        set_range( pore_compressibility, NON_NEGATIVE );
        pore_compressibility.unit = "1/Pa";
        pore_compressibility.description =
            absl::StrCat( "Pore compressibility", zero_with_mechanics );
        parameters.push_back( std::move( pore_compressibility ) );

        ParameterDescription pore_pressure;
        pore_pressure.name = "pore_reference_pressure";
        pore_pressure.item = MATERIAL;
        pore_pressure.group = PHYSICAL;
        pore_pressure.value_type = NUMBER;
        pore_pressure.default_value = 0.;
        pore_pressure.unit = "Pa";
        pore_pressure.description =
            absl::StrCat( "Reference pressure of the pore compressibility",
                zero_with_mechanics );
        parameters.push_back( std::move( pore_pressure ) );

        ParameterDescription porosity;
        porosity.name = "material_porosity";
        porosity.item = MATERIAL;
        porosity.group = PHYSICAL;
        porosity.value_type = NUMBER;
        set_range( porosity, POSITIVE_FRACTION );
        porosity.description =
            "Constant porosity of the material, used where its Blocks have "
            "no porosity physical property: required unless the porosity "
            "property covers all their polyhedra";
        parameters.push_back( std::move( porosity ) );

        ParameterDescription permeability;
        permeability.name = "material_permeability";
        permeability.item = MATERIAL;
        permeability.group = PHYSICAL;
        permeability.value_type = VECTOR3;
        set_range( permeability, POSITIVE );
        permeability.unit = "m2";
        permeability.description =
            "Constant permeability of the material along x, y and z, used "
            "where its Blocks have no permeability physical property: "
            "required unless the permeability property covers all their "
            "polyhedra";
        parameters.push_back( std::move( permeability ) );

        if( is_multiphase( simulation ) )
        {
            add_saturation_function_parameters( parameters );
        }
        if( simulation.thermal )
        {
            ParameterDescription heat_capacity;
            heat_capacity.name = "material_volumetric_heat_capacity";
            heat_capacity.item = MATERIAL;
            heat_capacity.group = PHYSICAL;
            heat_capacity.value_type = NUMBER;
            heat_capacity.mandatory = true;
            set_range( heat_capacity, POSITIVE );
            heat_capacity.unit = "J/(m3.K)";
            heat_capacity.description = "Volumetric heat capacity of the rock";
            parameters.push_back( std::move( heat_capacity ) );

            ParameterDescription conductivity;
            conductivity.name = "material_thermal_conductivity";
            conductivity.item = MATERIAL;
            conductivity.group = PHYSICAL;
            conductivity.value_type = VECTOR3;
            conductivity.mandatory = true;
            set_range( conductivity, POSITIVE );
            conductivity.unit = "W/(m.K)";
            conductivity.description =
                "Thermal conductivity of the rock along x, y and z";
            parameters.push_back( std::move( conductivity ) );
        }
    }

    void add_initial_condition_parameters(
        const SimulationDescription& simulation, Parameters& parameters )
    {
        ParameterDescription regions;
        regions.name = "initial_condition_regions";
        regions.item = INITIAL_CONDITION;
        regions.group = PHYSICAL;
        regions.value_type = STRING;
        regions.is_list = true;
        regions.description =
            "Uuids of the model components or collections of the uniform "
            "initial condition, each one once; empty means every region "
            "without another initial condition, for at most one condition. "
            "The problem needs at least one initial condition";
        parameters.push_back( std::move( regions ) );

        ParameterDescription pressure;
        pressure.name = "initial_pressure";
        pressure.item = INITIAL_CONDITION;
        pressure.group = PHYSICAL;
        pressure.value_type = NUMBER;
        pressure.default_value = 0.;
        pressure.unit = "Pa";
        pressure.description = "Initial pressure";
        parameters.push_back( std::move( pressure ) );

        ParameterDescription temperature;
        temperature.name = "initial_temperature";
        temperature.item = INITIAL_CONDITION;
        temperature.group = PHYSICAL;
        temperature.value_type = NUMBER;
        temperature.mandatory = simulation.thermal;
        set_range( temperature, POSITIVE );
        temperature.unit = "K";
        temperature.description = simulation.thermal
                                      ? "Initial temperature"
                                      : "Initial temperature, optional without "
                                        "thermal parameters";
        parameters.push_back( std::move( temperature ) );

        if( is_multiphase( simulation ) )
        {
            ParameterDescription composition;
            composition.name = "initial_composition";
            composition.item = INITIAL_CONDITION;
            composition.group = PHYSICAL;
            composition.value_type = NUMBER;
            composition.mandatory = true;
            composition.is_list = true;
            set_range( composition, FRACTION );
            composition.description =
                "Initial global fraction of each fluid component, in the "
                "component_name order (flow_basis), with a sum of 1";
            parameters.push_back( std::move( composition ) );
        }
    }

    void add_flow_parameters(
        const SimulationDescription& simulation, Parameters& parameters )
    {
        add_fluid_parameters( simulation, parameters );
        add_material_parameters( simulation, parameters );
        add_initial_condition_parameters( simulation, parameters );
    }

    void add_physics_parameters(
        const SimulationDescription& simulation, Parameters& parameters )
    {
        if( simulation.thermal )
        {
            ParameterDescription reference_temperature;
            reference_temperature.name = "reference_temperature";
            reference_temperature.group = PHYSICAL;
            reference_temperature.value_type = NUMBER;
            reference_temperature.mandatory = true;
            set_range( reference_temperature, POSITIVE );
            reference_temperature.unit = "K";
            reference_temperature.description =
                "Reference temperature of the energy equation";
            parameters.push_back( std::move( reference_temperature ) );
        }
        if( simulation.mechanics )
        {
            ParameterDescription law;
            law.name = "solid_mechanics_law";
            law.group = PHYSICAL;
            law.value_type = STRING;
            law.default_value = std::string{ "linear_elastic_isotropic" };
            law.options = string_options( { "linear_elastic_isotropic" } );
            law.description =
                "Constitutive law of the solid; the elastic moduli are the "
                "bulk_modulus and shear_modulus properties";
            parameters.push_back( std::move( law ) );

            ParameterDescription sign_convention;
            sign_convention.name = "sign_convention";
            sign_convention.group = PHYSICAL;
            sign_convention.value_type = STRING;
            sign_convention.default_value =
                std::string{ "compression_positive" };
            sign_convention.options = string_options(
                { "compression_positive", "tension_positive" } );
            sign_convention.description =
                "Sign of the stresses and normal tractions of the model "
                "(initial_stress, initial_shear_stress, "
                "boundary_normal_traction) and of the computed stresses: "
                "compression_positive for geomechanics, tension_positive for "
                "continuum mechanics";
            parameters.push_back( std::move( sign_convention ) );
        }

        ParameterDescription gravity;
        gravity.name = "gravity";
        gravity.group = PHYSICAL;
        gravity.value_type = VECTOR3;
        const auto default_gravity = geode::PhysicalProblem{}.gravity();
        gravity.default_value =
            std::array< double, 3 >{ default_gravity.value( 0 ),
                default_gravity.value( 1 ), default_gravity.value( 2 ) };
        gravity.unit = "m/s2";
        gravity.description =
            "Gravity vector, finite; the density and grain_density properties "
            "are only required with a non-null gravity";
        parameters.push_back( std::move( gravity ) );
    }

    // Model physical properties read by the simulation, on Blocks or on
    // Surfaces
    void add_property_parameters( const SimulationDescription& simulation,
        geode::SIMULATION_ELEMENT_TYPE element_type,
        Parameters& parameters )
    {
        const auto on_blocks =
            element_type == geode::SIMULATION_ELEMENT_TYPE::polyhedron;
        for( const auto& property :
            geode::internal::physical_property_descriptions() )
        {
            if( property.element_type != element_type
                || !geode::internal::reads( property.reader, simulation ) )
            {
                continue;
            }
            ParameterDescription parameter;
            parameter.name = std::string{ property.name };
            parameter.target = on_blocks ? PARAMETER_TARGET::block_property
                                         : PARAMETER_TARGET::surface_property;
            parameter.group = on_blocks ? PHYSICAL : BOUNDARY;
            parameter.value_type =
                geode::internal::parameter_value_type( property.value_types );
            parameter.mandatory = property.required;
            set_range( parameter, property.valid_range );
            parameter.description = std::string{ property.description };
            parameters.push_back( std::move( parameter ) );
        }
    }

    void add_source_term_parameters(
        const SimulationDescription& simulation, Parameters& parameters )
    {
        ParameterDescription well;
        well.name = "source_well";
        well.item = SOURCE_TERM;
        well.group = BOUNDARY;
        well.value_type = STRING;
        well.mandatory = true;
        well.description = "Name of the well perforations receiving the "
                           "source, known by the simulator exporter";
        parameters.push_back( std::move( well ) );

        ParameterDescription component;
        component.name = "source_component";
        component.item = SOURCE_TERM;
        component.group = BOUNDARY;
        component.value_type = STRING;
        component.mandatory = true;
        component.description = "Name of a fluid component (component_name), "
                                "one source term per well and component";
        parameters.push_back( std::move( component ) );

        ParameterDescription times;
        times.name = "source_times";
        times.item = SOURCE_TERM;
        times.group = BOUNDARY;
        times.value_type = NUMBER;
        times.mandatory = true;
        times.is_list = true;
        times.unit = "s";
        times.description =
            "Times of the rates, strictly increasing, the first one not after "
            "the simulation start; a single one for a constant rate";
        parameters.push_back( std::move( times ) );

        ParameterDescription rates;
        rates.name = "source_rates";
        rates.item = SOURCE_TERM;
        rates.group = BOUNDARY;
        rates.value_type = NUMBER;
        rates.mandatory = true;
        rates.is_list = true;
        rates.unit = is_multiphase( simulation ) ? "" : "kg/s";
        rates.description = absl::StrCat( "Rate of the component",
            is_multiphase( simulation )
                ? ", in kg/s, or mol/s for the mole flow_basis"
                : "",
            "; positive injects, negative produces: one value per time, each "
            "held until the next time" );
        parameters.push_back( std::move( rates ) );
    }

    void add_heat_source_parameters( Parameters& parameters )
    {
        ParameterDescription name;
        name.name = "heat_source_name";
        name.item = HEAT_SOURCE;
        name.group = BOUNDARY;
        name.value_type = STRING;
        name.mandatory = true;
        name.description = "Unique name of the heat source; the exporters "
                           "locate a point heat source by this name";
        parameters.push_back( std::move( name ) );

        ParameterDescription block;
        block.name = "heat_source_block";
        block.item = HEAT_SOURCE;
        block.group = BOUNDARY;
        block.value_type = STRING;
        block.description = "Uuid of the Block releasing the heat, spread "
                            "over its volume; none for a point heat source";
        parameters.push_back( std::move( block ) );

        ParameterDescription times;
        times.name = "heat_source_times";
        times.item = HEAT_SOURCE;
        times.group = BOUNDARY;
        times.value_type = NUMBER;
        times.mandatory = true;
        times.is_list = true;
        times.unit = "s";
        times.description = "Times of the powers, strictly increasing; a "
                            "single one for a constant power";
        parameters.push_back( std::move( times ) );

        ParameterDescription powers;
        powers.name = "heat_source_powers";
        powers.item = HEAT_SOURCE;
        powers.group = BOUNDARY;
        powers.value_type = NUMBER;
        powers.mandatory = true;
        powers.is_list = true;
        powers.unit = "W";
        powers.description =
            "Heat released in the rock (positive heats, negative cools): one "
            "value per time, linear between times and held before the first "
            "and after the last";
        parameters.push_back( std::move( powers ) );
    }

    void add_time_parameters( Parameters& parameters )
    {
        ParameterDescription start_time;
        start_time.name = "start_time";
        start_time.group = TIME;
        start_time.value_type = NUMBER;
        start_time.default_value = 0.;
        start_time.unit = "s";
        start_time.description = "Start of the simulated time interval";
        parameters.push_back( std::move( start_time ) );

        ParameterDescription end_time;
        end_time.name = "end_time";
        end_time.group = TIME;
        end_time.value_type = NUMBER;
        end_time.mandatory = true;
        end_time.unit = "s";
        end_time.description =
            "End of the simulated time interval, after the start time";
        parameters.push_back( std::move( end_time ) );

        ParameterDescription initial_time_step;
        initial_time_step.name = "initial_time_step";
        initial_time_step.group = TIME;
        initial_time_step.value_type = NUMBER;
        initial_time_step.mandatory = true;
        set_range( initial_time_step, POSITIVE );
        initial_time_step.unit = "s";
        initial_time_step.description = "First time step";
        parameters.push_back( std::move( initial_time_step ) );

        ParameterDescription max_time_step;
        max_time_step.name = "max_time_step";
        max_time_step.group = TIME;
        max_time_step.value_type = NUMBER;
        max_time_step.unit = "s";
        max_time_step.description =
            "Maximum time step, not smaller than the initial time step";
        parameters.push_back( std::move( max_time_step ) );

        ParameterDescription output_frequency;
        output_frequency.name = "output_frequency";
        output_frequency.group = TIME;
        output_frequency.value_type = NUMBER;
        set_range( output_frequency, POSITIVE );
        output_frequency.unit = "s";
        output_frequency.description = "Output frequency";
        parameters.push_back( std::move( output_frequency ) );

        ParameterDescription output_times;
        output_times.name = "output_times";
        output_times.group = TIME;
        output_times.value_type = NUMBER;
        output_times.is_list = true;
        output_times.unit = "s";
        output_times.description = "Output times, inside the schedule";
        parameters.push_back( std::move( output_times ) );

        ParameterDescription output_binary;
        output_binary.name = "output_binary";
        output_binary.group = TIME;
        output_binary.value_type = BOOLEAN;
        output_binary.default_value = true;
        output_binary.description = "True to write binary files";
        parameters.push_back( std::move( output_binary ) );

        ParameterDescription output_restart;
        output_restart.name = "output_restart";
        output_restart.group = TIME;
        output_restart.value_type = BOOLEAN;
        output_restart.default_value = false;
        output_restart.description =
            "True to write a restart file at the end of the run";
        parameters.push_back( std::move( output_restart ) );

        ParameterDescription restart_frequency;
        restart_frequency.name = "output_restart_frequency";
        restart_frequency.group = TIME;
        restart_frequency.value_type = NUMBER;
        set_range( restart_frequency, POSITIVE );
        restart_frequency.unit = "s";
        restart_frequency.description =
            "Frequency of the periodic restart files";
        parameters.push_back( std::move( restart_frequency ) );
    }
} // namespace

namespace geode
{
    namespace detail
    {
        // Default body of Simulator< Model >::parameters, defined and
        // instantiated in simulator.cpp with the class
        std::vector< ParameterDescription > default_simulator_parameters(
            const SimulationDescription& simulation )
        {
            Parameters parameters;
            if( has_flow( simulation ) )
            {
                add_flow_parameters( simulation, parameters );
            }
            add_physics_parameters( simulation, parameters );
            add_property_parameters(
                simulation, SIMULATION_ELEMENT_TYPE::polyhedron, parameters );
            add_property_parameters(
                simulation, SIMULATION_ELEMENT_TYPE::polygon, parameters );
            if( has_flow( simulation ) )
            {
                add_source_term_parameters( simulation, parameters );
            }
            if( simulation.thermal )
            {
                add_heat_source_parameters( parameters );
            }
            add_time_parameters( parameters );
            return parameters;
        }
    } // namespace detail
} // namespace geode
