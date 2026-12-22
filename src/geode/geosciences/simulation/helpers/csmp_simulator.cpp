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

#include <geode/geosciences/simulation/helpers/csmp_simulator.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include <absl/algorithm/container.h>
#include <absl/strings/str_join.h>

#include <geode/model/representation/core/brep.hpp>

#include <geode/geosciences/explicit/representation/core/structural_model.hpp>
#include <geode/geosciences/simulation/core/physical_problem.hpp>
#include <geode/geosciences/simulation/helpers/detail/csmp_options.hpp>
#include <geode/geosciences/simulation/helpers/internal/csmp_simulation_checker.hpp>
#include <geode/geosciences/simulation/helpers/simulation_catalog.hpp>

namespace
{
    // Solver option of the "csmp" simulator, read by read_csmp_options
    geode::ParameterDescription csmp_solver_option( std::string name,
        geode::PARAMETER_VALUE_TYPE value_type,
        geode::ParameterValue default_value,
        std::string description )
    {
        geode::ParameterDescription parameter;
        parameter.name = std::move( name );
        parameter.target = geode::PARAMETER_TARGET::problem;
        parameter.group = geode::PARAMETER_GROUP::simulator_parameters;
        parameter.value_type = value_type;
        parameter.default_value = std::move( default_value );
        parameter.description = std::move( description );
        return parameter;
    }

    geode::ParameterDescription csmp_growth_factor_parameter()
    {
        auto parameter = csmp_solver_option( "time_step/growth_factor",
            geode::PARAMETER_VALUE_TYPE::number,
            geode::detail::CsmpOptions{}.time_step_growth_factor,
            "Time step factor between two steps, the time step growing from "
            "the initial time step up to the maximum time step (1 for a "
            "constant time step)" );
        parameter.minimum = geode::ParameterBound{ 1., true };
        return parameter;
    }

    geode::ParameterDescription csmp_coupling_parameter()
    {
        const geode::detail::CsmpOptions defaults;
        auto tolerance = csmp_solver_option( "coupling/tolerance",
            geode::PARAMETER_VALUE_TYPE::number, defaults.coupling_tolerance,
            "Fixed-stress convergence: relative change of the pressure "
            "between two iterations" );
        tolerance.minimum = geode::ParameterBound{ 0., false };
        auto max_iterations = csmp_solver_option( "coupling/max_iterations",
            geode::PARAMETER_VALUE_TYPE::integer,
            static_cast< std::int64_t >( defaults.coupling_max_iterations ),
            "Fixed-stress iterations per time step" );
        max_iterations.minimum = geode::ParameterBound{ 1., true };

        auto parameter = csmp_solver_option( "coupling",
            geode::PARAMETER_VALUE_TYPE::string, std::string{ "monolithic" },
            "Flow and mechanics coupling: monolithic (one linear system per "
            "time step) or fixed_stress (flow and mechanics solved in turn "
            "until the pressure converges)" );
        parameter.options.push_back( { std::string{ "monolithic" }, {} } );
        geode::ParameterOption fixed_stress{ std::string{ "fixed_stress" },
            {} };
        fixed_stress.parameters.push_back( std::move( tolerance ) );
        fixed_stress.parameters.push_back( std::move( max_iterations ) );
        parameter.options.push_back( std::move( fixed_stress ) );
        return parameter;
    }
} // namespace

namespace geode
{
    template < typename Model >
    CsmpSimulator< Model >::CsmpSimulator() = default;

    template < typename Model >
    CsmpSimulator< Model >::~CsmpSimulator() = default;

    template < typename Model >
    absl::Span< const SIMULATION >
        CsmpSimulator< Model >::supported_simulations() const
    {
        static constexpr std::array SUPPORTED{ SIMULATION::single_phase_flow,
            SIMULATION::solid_mechanics, SIMULATION::poromechanics };
        return SUPPORTED;
    }

    template < typename Model >
    std::vector< ParameterDescription > CsmpSimulator< Model >::parameters(
        const SimulationDescription& simulation ) const
    {
        auto parameters = Simulator< Model >::parameters( simulation );
        // The checker refuses source terms
        parameters.erase( std::remove_if( parameters.begin(), parameters.end(),
                              []( const ParameterDescription& parameter ) {
                                  return parameter.item
                                         == PARAMETER_ITEM::source_term;
                              } ),
            parameters.end() );
        parameters.push_back( csmp_growth_factor_parameter() );
        if( simulation.flow != SIMULATION_FLOW::none && simulation.mechanics )
        {
            parameters.push_back( csmp_coupling_parameter() );
        }
        return parameters;
    }

    template < typename Model >
    SimulationReport CsmpSimulator< Model >::check(
        const Model& model, const PhysicalProblem& problem ) const
    {
        auto report = internal::CsmpSimulationChecker{ problem, model }.check();
        // Without a catalogue simulation, the checker reports why
        const auto simulation = simulation_of( problem );
        if( simulation
            && !absl::c_linear_search( supported_simulations(), *simulation ) )
        {
            report.add_error( SIMULATION_CHECK_STAGE::simulator, "Simulation",
                simulation_description( *simulation ).name,
                " is not supported by CSMP yet, only ",
                absl::StrJoin( supported_simulations(), ", ",
                    []( std::string* output, SIMULATION supported ) {
                        output->append(
                            simulation_description( supported ).name );
                    } ),
                " are" );
        }
        return report;
    }

    template class opengeode_geosciences_simulation_api CsmpSimulator< BRep >;
    template class opengeode_geosciences_simulation_api
        CsmpSimulator< StructuralModel >;
} // namespace geode
