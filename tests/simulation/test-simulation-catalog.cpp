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

#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include <absl/algorithm/container.h>
#include <absl/container/flat_hash_set.h>
#include <absl/strings/match.h>
#include <absl/strings/str_cat.h>
#include <absl/types/span.h>

#include <geode/basic/assert.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/range.hpp>

#include <geode/geosciences/simulation/builder/physical_problem_builder.hpp>
#include <geode/geosciences/simulation/core/flow_model.hpp>
#include <geode/geosciences/simulation/core/fluid.hpp>
#include <geode/geosciences/simulation/core/physical_problem.hpp>
#include <geode/geosciences/simulation/core/solid_mechanics.hpp>
#include <geode/geosciences/simulation/core/thermal_parameters.hpp>
#include <geode/geosciences/simulation/helpers/internal/simulation_checker_helpers.hpp>
#include <geode/geosciences/simulation/helpers/simulation_catalog.hpp>
#include <geode/geosciences/simulation/helpers/simulation_checker.hpp>

namespace
{
    using Exception = geode::OpenGeodeGeosciencesSimulationException;
    using geode::SIMULATION_FLOW;

    struct ExpectedSimulation
    {
        std::string_view name;
        SIMULATION_FLOW flow;
        bool thermal;
        bool mechanics;
    };

    // The spec table, in its order
    constexpr std::array EXPECTED_SIMULATIONS{
        ExpectedSimulation{
            "single_phase_flow", SIMULATION_FLOW::single_phase, false, false },
        ExpectedSimulation{ "thermal_single_phase_flow",
            SIMULATION_FLOW::single_phase, true, false },
        ExpectedSimulation{
            "multiphase_flow", SIMULATION_FLOW::multiphase, false, false },
        ExpectedSimulation{ "thermal_multiphase_flow",
            SIMULATION_FLOW::multiphase, true, false },
        ExpectedSimulation{
            "solid_mechanics", SIMULATION_FLOW::none, false, true },
        ExpectedSimulation{
            "poromechanics", SIMULATION_FLOW::single_phase, false, true },
        ExpectedSimulation{ "thermal_poromechanics",
            SIMULATION_FLOW::single_phase, true, true },
        ExpectedSimulation{ "multiphase_poromechanics",
            SIMULATION_FLOW::multiphase, false, true },
        ExpectedSimulation{ "thermal_multiphase_poromechanics",
            SIMULATION_FLOW::multiphase, true, true },
    };

    void test_simulations()
    {
        const auto simulations = geode::simulations();
        Exception::test( simulations.size() == EXPECTED_SIMULATIONS.size(),
            "[Test] Wrong number of simulations: ", simulations.size() );
        absl::flat_hash_set< std::string_view > names;
        for( const auto position : geode::Indices{ simulations } )
        {
            const auto& simulation = simulations[position];
            const auto& expected = EXPECTED_SIMULATIONS[position];
            Exception::test( simulation.name == expected.name,
                "[Test] Simulation ", position, " should be ", expected.name,
                ", not ", simulation.name );
            Exception::test( simulation.flow == expected.flow
                                 && simulation.thermal == expected.thermal
                                 && simulation.mechanics == expected.mechanics,
                "[Test] Wrong physics for ", simulation.name );
            Exception::test( names.insert( simulation.name ).second,
                "[Test] Duplicated simulation ", simulation.name );
        }
    }

    void test_simulation_lookup()
    {
        for( const auto& expected : EXPECTED_SIMULATIONS )
        {
            const auto& simulation =
                geode::simulation_description( expected.name );
            Exception::test( simulation.name == expected.name
                                 && simulation.flow == expected.flow
                                 && simulation.thermal == expected.thermal
                                 && simulation.mechanics == expected.mechanics,
                "[Test] Wrong simulation found for ", expected.name );
        }
        Exception::test(
            geode::simulation_description( "poromechanics" ).mechanics,
            "[Test] poromechanics should have mechanics" );
        const auto simulations = geode::simulations();
        const auto* listed = absl::c_find_if(
            simulations, []( const geode::SimulationDescription& simulation ) {
                return simulation.name == "poromechanics";
            } );
        Exception::test(
            &geode::simulation_description( "poromechanics" ) == listed,
            "[Test] simulation should refer to the listed simulation" );

        for( const std::string_view unknown :
            { "unknown_simulation", "", "Poromechanics" } )
        {
            bool has_thrown{ false };
            try
            {
                static_cast< void >( geode::simulation_description( unknown ) );
            }
            catch( const geode::OpenGeodeException& exception )
            {
                has_thrown = true;
                Exception::test(
                    exception.type() == geode::OpenGeodeException::TYPE::data,
                    "[Test] Unknown simulation should be a data error" );
                const std::string message = exception.what();
                Exception::test(
                    absl::StrContains(
                        message, absl::StrCat( "\"", unknown, "\"" ) )
                        && absl::StrContains( message, "single_phase_flow" )
                        && absl::StrContains(
                            message, "thermal_multiphase_poromechanics" ),
                    "[Test] Unknown simulation message should name it and the "
                    "valid ones: ",
                    message );
            }
            Exception::test( has_thrown, "[Test] Unknown simulation \"",
                unknown, "\" should throw" );
        }
    }

    std::shared_ptr< geode::SinglePhaseFlow > water_flow()
    {
        auto fluid = std::make_shared< geode::SinglePhaseFluid >(
            std::vector< geode::PHASE >{ geode::PHASE::water },
            std::vector< geode::FluidComponent >{ { "water", 0.018 } }, 1000.,
            1e-3, 1e-9, 0., 0. );
        auto flow = std::make_shared< geode::SinglePhaseFlow >();
        flow->set_fluid( fluid );
        return flow;
    }

    std::shared_ptr< geode::MultiphaseFlow > dead_oil_flow()
    {
        auto flow = std::make_shared< geode::MultiphaseFlow >();
        flow->set_fluid( std::make_shared< geode::DeadOilFluid >() );
        return flow;
    }

    geode::PhysicalProblem problem_of( const ExpectedSimulation& expected )
    {
        geode::PhysicalProblem problem;
        geode::PhysicalProblemBuilder builder{ problem };
        if( expected.flow == SIMULATION_FLOW::single_phase )
        {
            builder.set_flow( water_flow() );
        }
        else if( expected.flow == SIMULATION_FLOW::multiphase )
        {
            builder.set_flow( dead_oil_flow() );
        }
        if( expected.thermal )
        {
            builder.set_thermal( geode::ThermalParameters{ 300. } );
        }
        if( expected.mechanics )
        {
            builder.set_solid_mechanics( geode::SolidMechanics{} );
        }
        return problem;
    }

    void check_no_simulation(
        const geode::PhysicalProblem& problem, std::string_view what )
    {
        const auto simulation = geode::simulation_of( problem );
        Exception::test( !simulation.has_value(), "[Test] ", what,
            " should have no simulation, not ", simulation.value_or( "" ) );
    }

    void test_simulation_of_each_kind()
    {
        for( const auto& expected : EXPECTED_SIMULATIONS )
        {
            const auto problem = problem_of( expected );
            const auto simulation = geode::simulation_of( problem );
            Exception::test( simulation == expected.name,
                "[Test] Problem should be ", expected.name, ", not ",
                simulation.value_or( "none" ) );
        }
    }

    void test_simulation_of_thermal_without_flow()
    {
        check_no_simulation( geode::PhysicalProblem{}, "Empty problem" );

        geode::PhysicalProblem thermal_only;
        geode::PhysicalProblemBuilder{ thermal_only }.set_thermal(
            geode::ThermalParameters{ 300. } );
        check_no_simulation( thermal_only, "Thermal problem without physics" );

        geode::PhysicalProblem thermal_mechanics;
        geode::PhysicalProblemBuilder thermal_mechanics_builder{
            thermal_mechanics
        };
        thermal_mechanics_builder.set_solid_mechanics(
            geode::SolidMechanics{} );
        thermal_mechanics_builder.set_thermal(
            geode::ThermalParameters{ 300. } );
        check_no_simulation(
            thermal_mechanics, "Thermal solid mechanics without flow" );
    }

    void check_flow_without_fluid( bool mechanics, bool multiphase )
    {
        geode::PhysicalProblem no_fluid;
        geode::PhysicalProblemBuilder builder{ no_fluid };
        if( multiphase )
        {
            builder.set_flow( std::make_shared< geode::MultiphaseFlow >() );
        }
        else
        {
            builder.set_flow( std::make_shared< geode::SinglePhaseFlow >() );
        }
        if( mechanics )
        {
            builder.set_solid_mechanics( geode::SolidMechanics{} );
        }
        check_no_simulation( no_fluid, "Flow without fluid" );
    }

    void test_simulation_of()
    {
        test_simulation_of_each_kind();
        test_simulation_of_thermal_without_flow();
        for( const bool mechanics : { false, true } )
        {
            for( const bool multiphase : { false, true } )
            {
                check_flow_without_fluid( mechanics, multiphase );
            }
        }
    }

    using geode::PARAMETER_VALUE_TYPE;
    using geode::ParameterDescription;
    using geode::ParameterValue;
    using Parameters = std::vector< ParameterDescription >;

    // Every parameter of the tree, nested ones included
    void flatten( const Parameters& parameters,
        std::vector< const ParameterDescription* >& all )
    {
        for( const auto& parameter : parameters )
        {
            all.push_back( &parameter );
            for( const auto& option : parameter.options )
            {
                flatten( option.parameters, all );
            }
        }
    }

    std::vector< const ParameterDescription* > flatten(
        const Parameters& parameters )
    {
        std::vector< const ParameterDescription* > all;
        flatten( parameters, all );
        return all;
    }

    const ParameterDescription* find(
        const Parameters& parameters, std::string_view name )
    {
        const auto parameter = absl::c_find_if(
            parameters, [name]( const ParameterDescription& parameter ) {
                return parameter.name == name;
            } );
        return parameter == parameters.end() ? nullptr : &*parameter;
    }

    const geode::ParameterOption* find_option(
        const ParameterDescription& parameter, std::string_view value )
    {
        const auto option = absl::c_find_if(
            parameter.options, [value]( const geode::ParameterOption& option ) {
                const auto* text = std::get_if< std::string >( &option.value );
                return text != nullptr && *text == value;
            } );
        return option == parameter.options.end() ? nullptr : &*option;
    }

    bool has_type( const ParameterValue& value, PARAMETER_VALUE_TYPE type )
    {
        switch( type )
        {
            case PARAMETER_VALUE_TYPE::boolean:
                return std::holds_alternative< bool >( value );
            case PARAMETER_VALUE_TYPE::integer:
                return std::holds_alternative< std::int64_t >( value );
            case PARAMETER_VALUE_TYPE::number:
                return std::holds_alternative< double >( value );
            case PARAMETER_VALUE_TYPE::string:
                return std::holds_alternative< std::string >( value );
            case PARAMETER_VALUE_TYPE::vector3:
                return std::holds_alternative< std::array< double, 3 > >(
                    value );
            case PARAMETER_VALUE_TYPE::scalar_or_vector3:
                return std::holds_alternative< double >( value )
                       || std::holds_alternative< std::array< double, 3 > >(
                           value );
        }
        return false;
    }

    bool above(
        double value, const std::optional< geode::ParameterBound >& bound )
    {
        if( !bound )
        {
            return true;
        }
        return bound->inclusive ? value >= bound->value : value > bound->value;
    }

    bool below(
        double value, const std::optional< geode::ParameterBound >& bound )
    {
        if( !bound )
        {
            return true;
        }
        return bound->inclusive ? value <= bound->value : value < bound->value;
    }

    // The default of a list parameter is a list of numbers or of integers
    bool has_default_type(
        const ParameterValue& value, const ParameterDescription& parameter )
    {
        if( !parameter.is_list )
        {
            return has_type( value, parameter.value_type );
        }
        if( parameter.value_type == PARAMETER_VALUE_TYPE::number )
        {
            return std::holds_alternative< std::vector< double > >( value );
        }
        if( parameter.value_type == PARAMETER_VALUE_TYPE::integer )
        {
            return std::holds_alternative< std::vector< std::int64_t > >(
                value );
        }
        return false;
    }

    // Numbers, each vector3 component and each list value inside the bounds
    bool is_in_bounds(
        const ParameterValue& value, const ParameterDescription& parameter )
    {
        std::vector< double > numbers;
        if( const auto* number = std::get_if< double >( &value ) )
        {
            numbers.push_back( *number );
        }
        if( const auto* vector =
                std::get_if< std::array< double, 3 > >( &value ) )
        {
            numbers.assign( vector->begin(), vector->end() );
        }
        if( const auto* integer = std::get_if< std::int64_t >( &value ) )
        {
            numbers.push_back( static_cast< double >( *integer ) );
        }
        if( const auto* list = std::get_if< std::vector< double > >( &value ) )
        {
            numbers = *list;
        }
        if( const auto* integers =
                std::get_if< std::vector< std::int64_t > >( &value ) )
        {
            for( const auto integer : *integers )
            {
                numbers.push_back( static_cast< double >( integer ) );
            }
        }
        return absl::c_all_of( numbers, [&parameter]( double number ) {
            return above( number, parameter.minimum )
                   && below( number, parameter.maximum );
        } );
    }

    void check_parameter( const ParameterDescription& parameter )
    {
        Exception::test(
            !parameter.name.empty() && !parameter.description.empty(),
            "[Test] Parameter ", parameter.name,
            " needs a name and a description" );
        for( const auto& option : parameter.options )
        {
            Exception::test( has_type( option.value, parameter.value_type ),
                "[Test] Option of ", parameter.name,
                " should have the parameter value type" );
            for( const auto& nested : option.parameters )
            {
                Exception::test( nested.group == parameter.group,
                    "[Test] Nested ", nested.name, " should have the group of ",
                    parameter.name );
            }
        }
        if( !parameter.default_value )
        {
            return;
        }
        const auto& value = parameter.default_value.value();
        Exception::test( has_default_type( value, parameter ),
            "[Test] Default of ", parameter.name,
            " should have the parameter value type" );
        Exception::test( is_in_bounds( value, parameter ), "[Test] Default of ",
            parameter.name, " should be inside its bounds" );
        Exception::test(
            parameter.options.empty() || parameter.is_list
                || absl::c_any_of( parameter.options,
                    [&value]( const geode::ParameterOption& option ) {
                        return option.value == value;
                    } ),
            "[Test] Default of ", parameter.name,
            " should be one of its options" );
    }

    // String parameters restricted to options
    constexpr std::array< std::string_view, 11 > OPTION_NAMES{ "fluid_type",
        "fluid_phases", "brine_correlation", "flow_basis",
        "relative_permeability_type", "relative_permeability_phases",
        "capillary_pressure_type", "capillary_pressure_phases", "pvt_phase",
        "solid_mechanics_law", "sign_convention" };

    void check_tree( const geode::SimulationDescription& simulation,
        const std::vector< const ParameterDescription* >& all )
    {
        absl::flat_hash_set< std::string_view > names;
        for( const auto* parameter : all )
        {
            Exception::test( names.insert( parameter->name ).second, "[Test] ",
                simulation.name, " has parameter ", parameter->name,
                " several times" );
            check_parameter( *parameter );
            if( absl::c_linear_search( OPTION_NAMES, parameter->name ) )
            {
                Exception::test( !parameter->options.empty(), "[Test] ",
                    parameter->name, " should have options in ",
                    simulation.name );
            }
        }
    }

    bool has_name( const std::vector< const ParameterDescription* >& all,
        std::string_view name )
    {
        return absl::c_any_of(
            all, [name]( const ParameterDescription* parameter ) {
                return parameter->name == name;
            } );
    }

    void check_presence( const geode::SimulationDescription& simulation,
        const std::vector< const ParameterDescription* >& all,
        std::string_view name,
        bool expected )
    {
        Exception::test( has_name( all, name ) == expected, "[Test] ",
            simulation.name, expected ? " should" : " should not", " have ",
            name );
    }

    void check_fluid_options( const geode::SimulationDescription& simulation,
        const Parameters& parameters )
    {
        const auto* fluid = find( parameters, "fluid_type" );
        Exception::test( fluid != nullptr && fluid->mandatory, "[Test] ",
            simulation.name, " should have a mandatory fluid.type" );
        Exception::test(
            find( parameters, "fluid_reference_density" ) == nullptr,
            "[Test] fluid.reference_density should be nested" );
        const auto* single_phase = find_option( *fluid, "SinglePhaseFluid" );
        const auto* dead_oil = find_option( *fluid, "DeadOilFluid" );
        if( simulation.flow == SIMULATION_FLOW::single_phase )
        {
            Exception::test( single_phase != nullptr
                                 && fluid->options.size() == 1
                                 && find( single_phase->parameters,
                                        "fluid_reference_density" )
                                        != nullptr,
                "[Test] ", simulation.name,
                " should only have the SinglePhaseFluid option, with its "
                "reference density" );
            return;
        }
        Exception::test(
            single_phase == nullptr && dead_oil != nullptr
                && find_option( *fluid, "Co2BrineFluid" ) != nullptr,
            "[Test] ", simulation.name,
            " should have the DeadOilFluid and Co2BrineFluid options" );
        for( const std::string_view column :
            { "pressures", "formation_volume_factors", "viscosities" } )
        {
            const auto* parameter =
                find( dead_oil->parameters, absl::StrCat( "pvt_", column ) );
            Exception::test(
                parameter != nullptr && parameter->is_list
                    && parameter->value_type == PARAMETER_VALUE_TYPE::number,
                "[Test] DeadOilFluid should have the PVT column ", column,
                " as a list of numbers" );
        }
    }

    // Simulator keeping the default SimulatorDescription::parameters
    class DefaultSimulator : public geode::SimulatorDescription
    {
    public:
        [[nodiscard]] std::string_view name() const override
        {
            return "Default";
        }

        [[nodiscard]] absl::Span< const std::string_view >
            supported_simulations() const override
        {
            return {};
        }
    };

    Parameters default_parameters(
        const geode::SimulationDescription& simulation )
    {
        return DefaultSimulator{}.parameters( simulation );
    }

    void test_default_parameters_per_simulation()
    {
        for( const auto& simulation : geode::simulations() )
        {
            const auto parameters = default_parameters( simulation );
            const auto all = flatten( parameters );
            check_tree( simulation, all );
            const auto has_flow = simulation.flow != SIMULATION_FLOW::none;
            check_presence(
                simulation, all, "reference_temperature", simulation.thermal );
            check_presence(
                simulation, all, "heat_source_powers", simulation.thermal );
            check_presence( simulation, all, "biot_coefficient",
                has_flow && simulation.mechanics );
            check_presence( simulation, all, "boundary_oil_fraction",
                simulation.flow == SIMULATION_FLOW::multiphase );
            check_presence( simulation, all, "material_porosity", has_flow );
            check_presence( simulation, all, "density",
                simulation.name == "solid_mechanics" );
            check_presence(
                simulation, all, "sign_convention", simulation.mechanics );
            check_presence( simulation, all, "end_time", true );
            if( has_flow )
            {
                check_fluid_options( simulation, parameters );
            }
        }
    }

    void check_bound( const geode::internal::ValidRange& range,
        std::string_view name,
        const std::optional< geode::ParameterBound >& bound,
        double outside_direction )
    {
        if( !bound )
        {
            const auto far =
                outside_direction * std::numeric_limits< double >::max();
            Exception::test( range.contains( far ), "[Test] ", name,
                " should have no bound towards ", far );
            return;
        }
        const auto value = bound->value;
        Exception::test( range.contains( value ) == bound->inclusive, "[Test] ",
            name, " bound ", value,
            " should be inclusive if and only if the range contains it" );
        Exception::test( range.contains( std::nextafter(
                             value, -outside_direction * INFINITY ) ),
            "[Test] ", name, " should contain values next to ", value );
        Exception::test( !range.contains( std::nextafter(
                             value, outside_direction * INFINITY ) ),
            "[Test] ", name, " should not contain values beyond ", value );
    }

    void check_bounds(
        const geode::internal::ValidRange& range, std::string_view name )
    {
        check_bound( range, name, range.minimum, -1 );
        check_bound( range, name, range.maximum, 1 );
    }

    void test_named_ranges()
    {
        const std::array<
            std::pair< std::string_view,
                std::reference_wrapper< const geode::internal::ValidRange > >,
            7 >
            ranges{ { { "POSITIVE", geode::internal::POSITIVE },
                { "NON_NEGATIVE", geode::internal::NON_NEGATIVE },
                { "FRACTION", geode::internal::FRACTION },
                { "POSITIVE_FRACTION", geode::internal::POSITIVE_FRACTION },
                { "RESIDUAL_SATURATION", geode::internal::RESIDUAL_SATURATION },
                { "FINITE", geode::internal::FINITE },
                { "FINITE_OR_FREE", geode::internal::FINITE_OR_FREE } } };
        for( const auto& [name, range] : ranges )
        {
            check_bounds( range.get(), name );
        }
        const std::array< double, 3 > fractions{ 0., 0.5, 1. };
        Exception::test(
            geode::internal::FRACTION.contains_all( fractions )
                && !geode::internal::RESIDUAL_SATURATION.contains_all(
                    fractions )
                && geode::internal::POSITIVE.contains_all( {} ),
            "[Test] contains_all should test every value" );
    }

    void check_range( const Parameters& parameters,
        std::string_view name,
        const geode::internal::ValidRange& range )
    {
        const auto all = flatten( parameters );
        const auto parameter = absl::c_find_if(
            all, [name]( const ParameterDescription* candidate ) {
                return candidate->name == name;
            } );
        Exception::test( parameter != all.end(), "[Test] No parameter ", name );
        const auto same_bound =
            []( const std::optional< geode::ParameterBound >& lhs,
                const std::optional< geode::ParameterBound >& rhs ) {
                return lhs.has_value() == rhs.has_value()
                       && ( !lhs
                            || ( lhs->value == rhs->value
                                 && lhs->inclusive == rhs->inclusive ) );
            };
        Exception::test(
            same_bound( ( *parameter )->minimum, range.minimum )
                && same_bound( ( *parameter )->maximum, range.maximum ),
            "[Test] ", name, " should have the bounds of its checker range" );
    }

    // A few parameters of each named range the checker tests them with
    void test_parameter_ranges()
    {
        const auto parameters = default_parameters(
            geode::simulation_description( "thermal_multiphase_flow" ) );
        check_range( parameters, "relative_permeability_residual_saturations",
            geode::internal::RESIDUAL_SATURATION );
        check_range( parameters, "capillary_residual_saturations",
            geode::internal::RESIDUAL_SATURATION );
        check_range( parameters, "relative_permeability_max_values",
            geode::internal::FRACTION );
        check_range(
            parameters, "initial_composition", geode::internal::FRACTION );
        check_range( parameters, "material_porosity",
            geode::internal::POSITIVE_FRACTION );
        check_range( parameters, "capillary_entry_pressures",
            geode::internal::NON_NEGATIVE );
        check_range(
            parameters, "capillary_pressure_values", geode::internal::FINITE );
        check_range(
            parameters, "initial_temperature", geode::internal::POSITIVE );
    }

    void test_property_value_types()
    {
        const auto parameters = default_parameters(
            geode::simulation_description( "poromechanics" ) );
        for( const auto& [name, type] :
            { std::pair{ "porosity", PARAMETER_VALUE_TYPE::number },
                std::pair{
                    "permeability", PARAMETER_VALUE_TYPE::scalar_or_vector3 },
                std::pair{
                    "boundary_displacement", PARAMETER_VALUE_TYPE::vector3 } } )
        {
            Exception::test(
                find( parameters, name ) != nullptr
                    && find( parameters, name )->value_type == type,
                "[Test] Wrong value type of property ", name );
        }
    }

    void test_gravity_default()
    {
        const auto parameters = default_parameters(
            geode::simulation_description( "single_phase_flow" ) );
        const auto gravity = geode::PhysicalProblem{}.gravity();
        const auto* parameter = find( parameters, "gravity" );
        Exception::test( parameter != nullptr
                             && parameter->default_value
                                    == ParameterValue{ std::array< double, 3 >{
                                        gravity.value( 0 ), gravity.value( 1 ),
                                        gravity.value( 2 ) } },
            "[Test] gravity default should be the PhysicalProblem one" );
    }

    // Which simulations read a physical property
    enum struct READ_BY : std::uint8_t
    {
        flow,
        multiphase_flow,
        mechanics,
        mechanics_without_flow,
        poromechanics,
        thermal_poromechanics
    };

    bool is_read(
        READ_BY reader, const geode::SimulationDescription& simulation )
    {
        const auto flow = simulation.flow != SIMULATION_FLOW::none;
        switch( reader )
        {
            case READ_BY::flow:
                return flow;
            case READ_BY::multiphase_flow:
                return simulation.flow == SIMULATION_FLOW::multiphase;
            case READ_BY::mechanics:
                return simulation.mechanics;
            case READ_BY::mechanics_without_flow:
                return simulation.mechanics && !flow;
            case READ_BY::poromechanics:
                return simulation.mechanics && flow;
            case READ_BY::thermal_poromechanics:
                return simulation.mechanics && flow && simulation.thermal;
        }
        return false;
    }

    struct ExpectedProperty
    {
        geode::PHYSICAL_PROPERTY_NAME property;
        READ_BY reader;
        bool on_blocks;
        PARAMETER_VALUE_TYPE value_type;
        bool mandatory;
        const geode::internal::ValidRange* range;
    };

    // Every physical property, with the named range the checker tests it with
    constexpr std::array< ExpectedProperty, 18 > EXPECTED_PROPERTIES{ {
        { geode::PHYSICAL_PROPERTY_NAME::porosity, READ_BY::flow, true,
            PARAMETER_VALUE_TYPE::number, false,
            &geode::internal::POSITIVE_FRACTION },
        { geode::PHYSICAL_PROPERTY_NAME::permeability, READ_BY::flow, true,
            PARAMETER_VALUE_TYPE::scalar_or_vector3, false,
            &geode::internal::NON_NEGATIVE },
        { geode::PHYSICAL_PROPERTY_NAME::bulk_modulus, READ_BY::mechanics, true,
            PARAMETER_VALUE_TYPE::number, true, &geode::internal::POSITIVE },
        { geode::PHYSICAL_PROPERTY_NAME::shear_modulus, READ_BY::mechanics,
            true, PARAMETER_VALUE_TYPE::number, true,
            &geode::internal::POSITIVE },
        { geode::PHYSICAL_PROPERTY_NAME::density,
            READ_BY::mechanics_without_flow, true, PARAMETER_VALUE_TYPE::number,
            false, &geode::internal::NON_NEGATIVE },
        { geode::PHYSICAL_PROPERTY_NAME::biot_coefficient,
            READ_BY::poromechanics, true, PARAMETER_VALUE_TYPE::number, true,
            &geode::internal::POSITIVE_FRACTION },
        { geode::PHYSICAL_PROPERTY_NAME::grain_density, READ_BY::poromechanics,
            true, PARAMETER_VALUE_TYPE::number, false,
            &geode::internal::NON_NEGATIVE },
        { geode::PHYSICAL_PROPERTY_NAME::thermal_expansion_coefficient,
            READ_BY::thermal_poromechanics, true, PARAMETER_VALUE_TYPE::number,
            true, &geode::internal::NON_NEGATIVE },
        { geode::PHYSICAL_PROPERTY_NAME::initial_stress, READ_BY::mechanics,
            true, PARAMETER_VALUE_TYPE::vector3, false,
            &geode::internal::FINITE },
        { geode::PHYSICAL_PROPERTY_NAME::initial_shear_stress,
            READ_BY::mechanics, true, PARAMETER_VALUE_TYPE::vector3, false,
            &geode::internal::FINITE },
        { geode::PHYSICAL_PROPERTY_NAME::boundary_pressure, READ_BY::flow,
            false, PARAMETER_VALUE_TYPE::number, false,
            &geode::internal::FINITE },
        { geode::PHYSICAL_PROPERTY_NAME::boundary_temperature, READ_BY::flow,
            false, PARAMETER_VALUE_TYPE::number, false,
            &geode::internal::POSITIVE },
        { geode::PHYSICAL_PROPERTY_NAME::boundary_oil_fraction,
            READ_BY::multiphase_flow, false, PARAMETER_VALUE_TYPE::number,
            false, &geode::internal::FRACTION },
        { geode::PHYSICAL_PROPERTY_NAME::boundary_gas_fraction,
            READ_BY::multiphase_flow, false, PARAMETER_VALUE_TYPE::number,
            false, &geode::internal::FRACTION },
        { geode::PHYSICAL_PROPERTY_NAME::boundary_water_fraction,
            READ_BY::multiphase_flow, false, PARAMETER_VALUE_TYPE::number,
            false, &geode::internal::FRACTION },
        { geode::PHYSICAL_PROPERTY_NAME::boundary_displacement,
            READ_BY::mechanics, false, PARAMETER_VALUE_TYPE::vector3, true,
            &geode::internal::FINITE_OR_FREE },
        { geode::PHYSICAL_PROPERTY_NAME::boundary_traction, READ_BY::mechanics,
            false, PARAMETER_VALUE_TYPE::vector3, false,
            &geode::internal::FINITE },
        { geode::PHYSICAL_PROPERTY_NAME::boundary_normal_traction,
            READ_BY::mechanics, false, PARAMETER_VALUE_TYPE::number, false,
            &geode::internal::FINITE },
    } };

    // Each simulation lists the physical properties it reads, with their
    // target, type, requirement and the bounds of their checker range
    void test_properties()
    {
        for( const auto& expected : EXPECTED_PROPERTIES )
        {
            check_bounds( *expected.range,
                geode::physical_property_string( expected.property ) );
            bool listed{ false };
            for( const auto& simulation : geode::simulations() )
            {
                const auto name =
                    geode::physical_property_string( expected.property );
                const auto parameters = default_parameters( simulation );
                const auto* parameter = find( parameters, name );
                Exception::test( ( parameter != nullptr )
                                     == is_read( expected.reader, simulation ),
                    "[Test] ", simulation.name, " should list ", name,
                    " only if it reads it" );
                if( parameter == nullptr )
                {
                    continue;
                }
                listed = true;
                Exception::test(
                    parameter->target
                            == ( expected.on_blocks
                                     ? geode::PARAMETER_TARGET::block_property
                                     : geode::PARAMETER_TARGET::
                                           surface_property )
                        && parameter->value_type == expected.value_type
                        && parameter->mandatory == expected.mandatory,
                    "[Test] Wrong target, type or requirement of ", name,
                    " in ", simulation.name );
                check_range( parameters, name, *expected.range );
            }
            Exception::test( listed, "[Test] ",
                geode::physical_property_string( expected.property ),
                " is in no simulation" );
        }
    }

    class DummySimulator : public geode::SimulatorDescription
    {
    public:
        static constexpr std::string_view SOLVER_OPTION{ "max_iterations" };
        static constexpr std::string_view LIST_OPTION{ "tolerances" };

        [[nodiscard]] std::string_view name() const override
        {
            return "Dummy";
        }

        [[nodiscard]] absl::Span< const std::string_view >
            supported_simulations() const override
        {
            static constexpr std::array< std::string_view, 2 > SUPPORTED{
                "single_phase_flow", "poromechanics"
            };
            return SUPPORTED;
        }

        [[nodiscard]] Parameters parameters(
            const geode::SimulationDescription& simulation ) const override
        {
            auto parameters = SimulatorDescription::parameters( simulation );
            geode::remove_parameter( parameters, "gravity" );
            ParameterDescription option;
            option.name = std::string{ SOLVER_OPTION };
            option.group = geode::PARAMETER_GROUP::simulator_parameters;
            option.value_type = PARAMETER_VALUE_TYPE::integer;
            option.default_value = std::int64_t{ 10 };
            option.description = "Maximum number of solver iterations";
            parameters.push_back( std::move( option ) );
            ParameterDescription tolerances;
            tolerances.name = std::string{ LIST_OPTION };
            tolerances.group = geode::PARAMETER_GROUP::simulator_parameters;
            tolerances.value_type = PARAMETER_VALUE_TYPE::number;
            tolerances.is_list = true;
            tolerances.default_value = std::vector< double >{ 1e-6, 1e-8 };
            tolerances.minimum = geode::ParameterBound{ 0, false };
            tolerances.description = "Tolerance of each unknown";
            parameters.push_back( std::move( tolerances ) );
            return parameters;
        }
    };

    template < typename Function >
    void check_error( Function&& function,
        geode::OpenGeodeException::TYPE type,
        absl::Span< const std::string_view > words,
        std::string_view what )
    {
        bool has_thrown{ false };
        try
        {
            function();
        }
        catch( const geode::OpenGeodeException& exception )
        {
            has_thrown = true;
            Exception::test( exception.type() == type, "[Test] ", what,
                " should throw another error type: ", exception.what() );
            const std::string message = exception.what();
            for( const auto word : words )
            {
                Exception::test( absl::StrContains( message, word ), "[Test] ",
                    what, " message should contain ", word, ": ", message );
            }
        }
        Exception::test( has_thrown, "[Test] ", what, " should throw" );
    }

    constexpr auto DATA = geode::OpenGeodeException::TYPE::data;
    constexpr auto INTERNAL = geode::OpenGeodeException::TYPE::internal;

    void test_simulators()
    {
        geode::SimulatorDescriptionFactory::register_creator< DummySimulator >(
            "dummy" );
        for( const std::string_view name :
            { "single_phase_flow", "poromechanics" } )
        {
            const auto simulators = geode::simulators( name );
            Exception::test(
                simulators == std::vector< std::string >{ "dummy" },
                "[Test] dummy should be the only simulator of ", name );
        }
        Exception::test( geode::simulators( "solid_mechanics" ).empty(),
            "[Test] solid_mechanics should have no simulator" );
        check_error(
            [] {
                static_cast< void >(
                    geode::simulators( "unknown_simulation" ) );
            },
            DATA, { { "\"unknown_simulation\"", "single_phase_flow" } },
            "simulators of an unknown simulation" );
    }

    void test_simulation_parameters()
    {
        const auto parameters =
            geode::simulation_parameters( "dummy", "poromechanics" );
        const auto all = flatten( parameters );
        check_tree( geode::simulation_description( "poromechanics" ), all );
        Exception::test( !has_name( all, "gravity" ),
            "[Test] dummy poromechanics should not have gravity" );
        Exception::test( has_name( all, "biot_coefficient" ),
            "[Test] dummy poromechanics should keep the default parameters" );
        Exception::test(
            parameters.size() > 2
                && parameters[parameters.size() - 2].name
                       == DummySimulator::SOLVER_OPTION
                && parameters.back().name == DummySimulator::LIST_OPTION
                && parameters.back().group
                       == geode::PARAMETER_GROUP::simulator_parameters,
            "[Test] dummy poromechanics should end with its solver options" );
        Exception::test(
            parameters.back().default_value
                == ParameterValue{ std::vector< double >{ 1e-6, 1e-8 } },
            "[Test] A list default should be a list of numbers" );
        Exception::test(
            has_name( flatten( default_parameters(
                          geode::simulation_description( "poromechanics" ) ) ),
                "gravity" ),
            "[Test] Default poromechanics parameters should have gravity" );

        check_error(
            [] {
                static_cast< void >( geode::simulation_parameters(
                    "unknown_simulator", "poromechanics" ) );
            },
            DATA, { { "\"unknown_simulator\"", "dummy" } },
            "Unknown simulator" );
        check_error(
            [] {
                static_cast< void >( geode::simulation_parameters(
                    "dummy", "unknown_simulation" ) );
            },
            DATA, { { "\"unknown_simulation\"", "single_phase_flow" } },
            "Unknown simulation" );
        check_error(
            [] {
                static_cast< void >( geode::simulation_parameters(
                    "dummy", "solid_mechanics" ) );
            },
            DATA, { { "\"dummy\"", "\"solid_mechanics\"", "poromechanics" } },
            "Unsupported simulation" );
    }

    void test_find_parameter()
    {
        auto parameters = default_parameters(
            geode::simulation_description( "single_phase_flow" ) );
        auto& density =
            geode::find_parameter( parameters, "fluid_reference_density" );
        Exception::test( density.name == "fluid_reference_density",
            "[Test] find_parameter should find a nested parameter" );
        density.description = "changed";
        const auto* single_phase = find_option(
            *find( parameters, "fluid_type" ), "SinglePhaseFluid" );
        Exception::test(
            find( single_phase->parameters, "fluid_reference_density" )
                    ->description
                == "changed",
            "[Test] find_parameter should return the parameter itself" );
        Exception::test(
            geode::find_parameter( parameters, "gravity" ).name == "gravity",
            "[Test] find_parameter should find a top-level parameter" );
        check_error(
            [&parameters] {
                static_cast< void >(
                    geode::find_parameter( parameters, "unknown_name" ) );
            },
            INTERNAL, { { "unknown_name" } }, "Finding an unknown parameter" );
    }

    void test_remove_parameter()
    {
        auto parameters = default_parameters(
            geode::simulation_description( "single_phase_flow" ) );
        const auto size = parameters.size();
        geode::remove_parameter( parameters, "fluid_reference_density" );
        Exception::test(
            parameters.size() == size
                && !has_name( flatten( parameters ), "fluid_reference_density" )
                && has_name( flatten( parameters ), "fluid_type" ),
            "[Test] remove_parameter should remove a nested parameter only" );
        geode::remove_parameter( parameters, "fluid_type" );
        const auto all = flatten( parameters );
        Exception::test( parameters.size() == size - 1
                             && !has_name( all, "fluid_type" )
                             && !has_name( all, "fluid_reference_viscosity" ),
            "[Test] remove_parameter should remove the parameter and its "
            "nested ones" );
        check_error(
            [&parameters] {
                geode::remove_parameter( parameters, "fluid_type" );
            },
            INTERNAL, { { "fluid_type" } }, "Removing an absent parameter" );
    }

    void test_remove_option()
    {
        auto parameters = default_parameters(
            geode::simulation_description( "multiphase_flow" ) );
        auto& fluid = geode::find_parameter( parameters, "fluid_type" );
        Exception::test( has_name( flatten( parameters ), "pvt_phase" ),
            "[Test] multiphase_flow should have the dead oil PVT" );
        geode::remove_option( fluid, "DeadOilFluid" );
        Exception::test(
            fluid.options.size() == 1
                && find_option( fluid, "DeadOilFluid" ) == nullptr
                && find_option( fluid, "Co2BrineFluid" ) != nullptr,
            "[Test] remove_option should drop DeadOilFluid only" );
        Exception::test( !has_name( flatten( parameters ), "pvt_phase" ),
            "[Test] remove_option should drop the nested parameters" );
        check_error(
            [&fluid] {
                geode::remove_option( fluid, "Co2BrineFluid" );
            },
            INTERNAL, { { "Co2BrineFluid", "fluid_type" } },
            "Removing the last option" );
        check_error(
            [&fluid] {
                geode::remove_option( fluid, "DeadOilFluid" );
            },
            INTERNAL, { { "DeadOilFluid", "fluid_type" } },
            "Removing an absent option" );
        Exception::test( fluid.options.size() == 1,
            "[Test] Failed removals should keep the options" );

        auto& basis = geode::find_parameter( parameters, "flow_basis" );
        check_error(
            [&basis] {
                geode::remove_option( basis, "mole" );
            },
            INTERNAL, { { "mole", "flow_basis" } }, "Removing the default" );
        geode::remove_option( basis, "mass" );
        Exception::test( basis.options.size() == 1
                             && find_option( basis, "mole" ) != nullptr,
            "[Test] remove_option should drop a non-default option" );

        auto& gravity = geode::find_parameter( parameters, "gravity" );
        check_error(
            [&gravity] {
                geode::remove_option( gravity, "down" );
            },
            INTERNAL, { { "gravity", "not a string" } },
            "Removing an option of a non-string parameter" );
    }

    // Names are snake_case identifiers
    void check_names( const std::vector< const ParameterDescription* >& all )
    {
        for( const auto* parameter : all )
        {
            Exception::test(
                absl::c_all_of( parameter->name,
                    []( char character ) {
                        return ( character >= 'a' && character <= 'z' )
                               || ( character >= '0' && character <= '9' )
                               || character == '_';
                    } ),
                "[Test] Name ", parameter->name, " should be snake_case" );
        }
    }

    void check_item( const std::vector< const ParameterDescription* >& all,
        std::string_view name,
        geode::PARAMETER_ITEM item )
    {
        const auto parameter = absl::c_find_if(
            all, [name]( const ParameterDescription* candidate ) {
                return candidate->name == name;
            } );
        Exception::test( parameter != all.end(), "[Test] No parameter ", name );
        Exception::test( ( *parameter )->item == item, "[Test] Item of ", name,
            " should be ", static_cast< int >( item ), ", not ",
            static_cast< int >( ( *parameter )->item ) );
    }

    void test_source_term_schedule()
    {
        for( const auto& simulation : geode::simulations() )
        {
            const auto parameters = default_parameters( simulation );
            const auto all = flatten( parameters );
            const auto find = [&all]( std::string_view name ) {
                const auto found = absl::c_find_if(
                    all, [name]( const ParameterDescription* candidate ) {
                        return candidate->name == name;
                    } );
                return found == all.end() ? nullptr : *found;
            };
            const auto* const times = find( "source_times" );
            const auto* const rates = find( "source_rates" );
            if( simulation.flow == SIMULATION_FLOW::none )
            {
                Exception::test( times == nullptr && rates == nullptr,
                    "[Test] No source term without flow" );
                continue;
            }
            Exception::test( times != nullptr && rates != nullptr, "[Test] ",
                simulation.name, " has source times and rates" );
            Exception::test( times->is_list && rates->is_list,
                "[Test] The source times and rates are lists" );
            Exception::test( times->mandatory && rates->mandatory,
                "[Test] The source times and rates are mandatory" );
            Exception::test(
                times->unit == "s", "[Test] The source times are in s" );
        }
    }

    void test_items()
    {
        for( const auto& simulation : geode::simulations() )
        {
            const auto parameters = default_parameters( simulation );
            check_names( flatten( parameters ) );
        }
        const auto multiphase = default_parameters(
            geode::simulation_description( "thermal_multiphase_flow" ) );
        const auto all = flatten( multiphase );
        for( const auto* const name : { "fluid_type", "fluid_phases",
                 "flow_basis", "surface_densities", "water_viscosity",
                 "pressure_range_min", "reference_temperature", "gravity",
                 "end_time", "output_times" } )
        {
            check_item( all, name, geode::PARAMETER_ITEM::none );
        }
        for( const auto name :
            { "material_name", "material_regions", "material_porosity",
                "pore_reference_pressure", "relative_permeability_type",
                "relative_permeability_exponents", "capillary_entry_pressures",
                "material_thermal_conductivity" } )
        {
            check_item( all, name, geode::PARAMETER_ITEM::material );
        }
        check_item( all, "component_name", geode::PARAMETER_ITEM::component );
        check_item( all, "pvt_pressures", geode::PARAMETER_ITEM::pvt_table );
        check_item(
            all, "initial_pressure", geode::PARAMETER_ITEM::initial_condition );
        check_item( all, "relative_permeability_wetting_phase",
            geode::PARAMETER_ITEM::relative_permeability_table );
        check_item( all, "wetting_kr_values",
            geode::PARAMETER_ITEM::relative_permeability_table );
        check_item( all, "capillary_pressure_saturations",
            geode::PARAMETER_ITEM::capillary_pressure_table );
        for( const auto name : { "source_times", "source_rates" } )
        {
            check_item( all, name, geode::PARAMETER_ITEM::source_term );
        }
        check_item(
            all, "heat_source_powers", geode::PARAMETER_ITEM::heat_source );
        const auto poromechanics_parameters = default_parameters(
            geode::simulation_description( "poromechanics" ) );
        const auto poromechanics = flatten( poromechanics_parameters );
        for( const auto name : { "porosity", "biot_coefficient",
                 "boundary_displacement", "sign_convention" } )
        {
            check_item( poromechanics, name, geode::PARAMETER_ITEM::none );
        }
    }
} // namespace

int main()
{
    try
    {
        geode::OpenGeodeGeosciencesSimulationLibrary::initialize();
        test_simulations();
        test_simulation_lookup();
        test_simulation_of();
        test_default_parameters_per_simulation();
        test_named_ranges();
        test_parameter_ranges();
        test_property_value_types();
        test_gravity_default();
        test_properties();
        test_simulators();
        test_simulation_parameters();
        test_find_parameter();
        test_remove_parameter();
        test_remove_option();
        test_source_term_schedule();
        test_items();

        geode::Logger::info( "TEST SUCCESS" );
        return 0;
    }
    catch( ... )
    {
        return geode::geode_lippincott();
    }
}
