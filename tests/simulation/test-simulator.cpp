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
#include <string_view>

#include <absl/algorithm/container.h>

#include <geode/basic/assert.hpp>
#include <geode/basic/logger.hpp>

#include <geode/model/representation/core/brep.hpp>

#include <geode/geosciences/explicit/common.hpp>
#include <geode/geosciences/explicit/representation/core/structural_model.hpp>
#include <geode/geosciences/simulation/core/physical_problem.hpp>
#include <geode/geosciences/simulation/helpers/simulation_catalog.hpp>
#include <geode/geosciences/simulation/helpers/simulation_report.hpp>
#include <geode/geosciences/simulation/helpers/simulator.hpp>

namespace
{
    using Exception = geode::OpenGeodeGeosciencesSimulationException;

    // Supports single_phase_flow, without gravity, with one warning
    template < typename Model >
    class DummySimulator final : public geode::Simulator< Model >
    {
    public:
        [[nodiscard]] absl::Span< const geode::SIMULATION >
            supported_simulations() const override
        {
            static constexpr std::array SUPPORTED{
                geode::SIMULATION::single_phase_flow
            };
            return SUPPORTED;
        }

        [[nodiscard]] std::vector< geode::ParameterDescription > parameters(
            const geode::SimulationDescription& simulation ) const override
        {
            auto parameters =
                geode::Simulator< Model >::parameters( simulation );
            geode::remove_parameter( parameters, "gravity" );
            return parameters;
        }

        [[nodiscard]] geode::SimulationReport check( const Model& /*model*/,
            const geode::PhysicalProblem& /*problem*/ ) const override
        {
            geode::SimulationReport report;
            report.set_simulator( "Dummy" );
            report.add_warning(
                geode::SIMULATION_CHECK_STAGE::simulator, "Dummy", "warning" );
            return report;
        }
    };

    bool has_parameter( const std::vector< geode::ParameterDescription >& list,
        std::string_view name )
    {
        return absl::c_any_of( list, [name]( const auto& parameter ) {
            if( parameter.name == name )
            {
                return true;
            }
            return absl::c_any_of(
                parameter.options, [name]( const auto& option ) {
                    return has_parameter( option.parameters, name );
                } );
        } );
    }

    void test_brep()
    {
        const DummySimulator< geode::BRep > dummy;
        const geode::BRepSimulator& simulator = dummy;
        const auto supported = simulator.supported_simulations();
        Exception::test(
            supported.size() == 1
                && supported.front() == geode::SIMULATION::single_phase_flow,
            "[Test] Dummy should only support single_phase_flow" );
        const auto parameters =
            simulator.parameters( geode::simulation_description(
                geode::SIMULATION::single_phase_flow ) );
        Exception::test( !parameters.empty(),
            "[Test] Dummy parameters should keep the default ones" );
        Exception::test( !has_parameter( parameters, "gravity" ),
            "[Test] Dummy parameters should not have gravity" );
        Exception::test(
            has_parameter( simulator.geode::BRepSimulator::parameters(
                               geode::simulation_description(
                                   geode::SIMULATION::single_phase_flow ) ),
                "gravity" ),
            "[Test] Default parameters should have gravity" );
        const geode::BRep brep;
        const geode::PhysicalProblem problem;
        const auto report = simulator.check( brep, problem );
        Exception::test(
            report.nb_warnings() == 1 && report.simulator() == "Dummy",
            "[Test] Dummy check should report one warning" );
    }

    void test_structural_model()
    {
        const DummySimulator< geode::StructuralModel > dummy;
        const geode::StructuralModelSimulator& simulator = dummy;
        const geode::StructuralModel model;
        const geode::PhysicalProblem problem;
        Exception::test( simulator.check( model, problem ).nb_warnings() == 1,
            "[Test] Dummy StructuralModel check should report one warning" );
        Exception::test( !simulator
                             .parameters( geode::simulation_description(
                                 geode::SIMULATION::single_phase_flow ) )
                             .empty(),
            "[Test] StructuralModel parameters should not be empty" );
    }
} // namespace

int main()
{
    try
    {
        geode::OpenGeodeGeosciencesExplicitLibrary::initialize();
        geode::OpenGeodeGeosciencesSimulationLibrary::initialize();
        test_brep();
        test_structural_model();

        geode::Logger::info( "TEST SUCCESS" );
        return 0;
    }
    catch( ... )
    {
        return geode::geode_lippincott();
    }
}
