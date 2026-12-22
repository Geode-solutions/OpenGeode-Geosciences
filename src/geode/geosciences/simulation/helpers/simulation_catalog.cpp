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
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <variant>

#include <absl/algorithm/container.h>

#include <geode/geosciences/simulation/core/flow_model.hpp>
#include <geode/geosciences/simulation/core/physical_problem.hpp>
#include <geode/geosciences/simulation/helpers/internal/simulation_checker_helpers.hpp>

namespace
{
    using geode::SIMULATION;
    using geode::SIMULATION_FLOW;
    using geode::SimulationDescription;

    constexpr std::array SIMULATIONS{
        SimulationDescription{ SIMULATION::single_phase_flow,
            SIMULATION_FLOW::single_phase, false, false },
        SimulationDescription{ SIMULATION::thermal_single_phase_flow,
            SIMULATION_FLOW::single_phase, true, false },
        SimulationDescription{ SIMULATION::multiphase_flow,
            SIMULATION_FLOW::multiphase, false, false },
        SimulationDescription{ SIMULATION::thermal_multiphase_flow,
            SIMULATION_FLOW::multiphase, true, false },
        SimulationDescription{
            SIMULATION::solid_mechanics, SIMULATION_FLOW::none, false, true },
        SimulationDescription{ SIMULATION::poromechanics,
            SIMULATION_FLOW::single_phase, false, true },
        SimulationDescription{ SIMULATION::thermal_poromechanics,
            SIMULATION_FLOW::single_phase, true, true },
        SimulationDescription{ SIMULATION::multiphase_poromechanics,
            SIMULATION_FLOW::multiphase, false, true },
        SimulationDescription{ SIMULATION::thermal_multiphase_poromechanics,
            SIMULATION_FLOW::multiphase, true, true },
    };

    SIMULATION_FLOW problem_flow( const geode::PhysicalProblem& problem )
    {
        if( !problem.has_flow() )
        {
            return SIMULATION_FLOW::none;
        }
        if( geode::internal::is_multiphase( problem ) )
        {
            return SIMULATION_FLOW::multiphase;
        }
        return SIMULATION_FLOW::single_phase;
    }

    using Parameters = std::vector< geode::ParameterDescription >;

    std::optional< std::reference_wrapper< geode::ParameterDescription > >
        find_in( Parameters& parameters, std::string_view name )
    {
        for( auto& parameter : parameters )
        {
            if( parameter.name == name )
            {
                return parameter;
            }
            for( auto& option : parameter.options )
            {
                if( auto nested = find_in( option.parameters, name ) )
                {
                    return nested;
                }
            }
        }
        return std::nullopt;
    }

    bool remove_in( Parameters& parameters, std::string_view name )
    {
        const auto found = absl::c_find_if(
            parameters, [name]( const geode::ParameterDescription& parameter ) {
                return parameter.name == name;
            } );
        if( found != parameters.end() )
        {
            parameters.erase( found );
            return true;
        }
        for( auto& other : parameters )
        {
            for( auto& option : other.options )
            {
                if( remove_in( option.parameters, name ) )
                {
                    return true;
                }
            }
        }
        return false;
    }
} // namespace

namespace geode
{
    absl::Span< const SimulationDescription > simulations()
    {
        return SIMULATIONS;
    }

    std::string_view simulation_name( SIMULATION simulation )
    {
        switch( simulation )
        {
            case SIMULATION::single_phase_flow:
                return "single_phase_flow";
            case SIMULATION::thermal_single_phase_flow:
                return "thermal_single_phase_flow";
            case SIMULATION::multiphase_flow:
                return "multiphase_flow";
            case SIMULATION::thermal_multiphase_flow:
                return "thermal_multiphase_flow";
            case SIMULATION::solid_mechanics:
                return "solid_mechanics";
            case SIMULATION::poromechanics:
                return "poromechanics";
            case SIMULATION::thermal_poromechanics:
                return "thermal_poromechanics";
            case SIMULATION::multiphase_poromechanics:
                return "multiphase_poromechanics";
            case SIMULATION::thermal_multiphase_poromechanics:
                return "thermal_multiphase_poromechanics";
        }
        return "";
    }

    const SimulationDescription& simulation_description( SIMULATION simulation )
    {
        for( const auto& description : SIMULATIONS )
        {
            if( description.type == simulation )
            {
                return description;
            }
        }
        throw OpenGeodeGeosciencesSimulationException{ nullptr,
            OpenGeodeException::TYPE::internal,
            "[simulation_description] Unknown simulation ",
            static_cast< index_t >( simulation ) };
    }

    std::optional< SIMULATION > simulation_of( const PhysicalProblem& problem )
    {
        if( problem.has_flow() && !problem.flow().has_fluid() )
        {
            return std::nullopt;
        }
        const auto flow = problem_flow( problem );
        const bool thermal = problem.thermal().has_value();
        const bool mechanics = problem.solid_mechanics().has_value();
        for( const auto& simulation : SIMULATIONS )
        {
            if( simulation.flow == flow && simulation.thermal == thermal
                && simulation.mechanics == mechanics )
            {
                return simulation.type;
            }
        }
        return std::nullopt;
    }

    ParameterDescription& find_parameter(
        std::vector< ParameterDescription >& parameters, std::string_view name )
    {
        const auto parameter = find_in( parameters, name );
        OpenGeodeGeosciencesSimulationException::check_exception(
            parameter.has_value(), nullptr, OpenGeodeException::TYPE::internal,
            "[find_parameter] No parameter \"", name, "\"" );
        return parameter->get();
    }

    void remove_parameter(
        std::vector< ParameterDescription >& parameters, std::string_view name )
    {
        OpenGeodeGeosciencesSimulationException::check_exception(
            remove_in( parameters, name ), nullptr,
            OpenGeodeException::TYPE::internal,
            "[remove_parameter] No parameter \"", name, "\"" );
    }

    void remove_option(
        ParameterDescription& parameter, std::string_view value )
    {
        OpenGeodeGeosciencesSimulationException::check_exception(
            parameter.value_type == PARAMETER_VALUE_TYPE::string, nullptr,
            OpenGeodeException::TYPE::internal, "[remove_option] Parameter ",
            parameter.name, " is not a string" );
        const auto found = absl::c_find_if(
            parameter.options, [value]( const ParameterOption& option ) {
                return std::get< std::string >( option.value ) == value;
            } );
        OpenGeodeGeosciencesSimulationException::check_exception(
            found != parameter.options.end(), nullptr,
            OpenGeodeException::TYPE::internal, "[remove_option] No option \"",
            value, "\" in ", parameter.name );
        OpenGeodeGeosciencesSimulationException::check_exception(
            parameter.options.size() > 1, nullptr,
            OpenGeodeException::TYPE::internal, "[remove_option] Option \"",
            value, "\" is the last one of ", parameter.name );
        OpenGeodeGeosciencesSimulationException::check_exception(
            !parameter.default_value
                || std::get< std::string >( parameter.default_value.value() )
                       != value,
            nullptr, OpenGeodeException::TYPE::internal,
            "[remove_option] Option \"", value, "\" is the default of ",
            parameter.name );
        parameter.options.erase( found );
    }
} // namespace geode
