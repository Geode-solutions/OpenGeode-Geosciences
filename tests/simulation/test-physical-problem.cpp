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

#include <geode/tests_config.hpp>

#include <algorithm>
#include <filesystem>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <string>

#include <absl/algorithm/container.h>
#include <absl/strings/ascii.h>
#include <absl/strings/match.h>
#include <absl/strings/str_cat.h>
#include <absl/strings/str_join.h>

#include <geode/basic/assert.hpp>
#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/constant_attribute.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/range.hpp>
#include <geode/basic/uuid.hpp>
#include <geode/basic/variable_attribute.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/solid_mesh_builder.hpp>
#include <geode/mesh/builder/surface_mesh_builder.hpp>
#include <geode/mesh/core/solid_mesh.hpp>
#include <geode/mesh/core/surface_mesh.hpp>

#include <geode/model/common.hpp>
#include <geode/model/mixin/core/block.hpp>
#include <geode/model/mixin/core/block_collection.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/builder/brep_builder.hpp>
#include <geode/model/representation/core/brep.hpp>

#include <geode/geosciences/simulation/builder/physical_problem_builder.hpp>
#include <geode/geosciences/simulation/core/flow_model.hpp>
#include <geode/geosciences/simulation/core/fluid.hpp>
#include <geode/geosciences/simulation/core/heat_source.hpp>
#include <geode/geosciences/simulation/core/initial_condition.hpp>
#include <geode/geosciences/simulation/core/material.hpp>
#include <geode/geosciences/simulation/core/physical_problem.hpp>
#include <geode/geosciences/simulation/core/saturation_functions.hpp>
#include <geode/geosciences/simulation/core/schedule.hpp>
#include <geode/geosciences/simulation/core/solid_mechanics.hpp>
#include <geode/geosciences/simulation/core/solver_options.hpp>
#include <geode/geosciences/simulation/core/source_term.hpp>
#include <geode/geosciences/simulation/core/thermal_parameters.hpp>
#include <geode/geosciences/simulation/helpers/simulation_checker.hpp>
#include <geode/geosciences/simulation/helpers/simulation_report.hpp>
#include <geode/geosciences/simulation/io/physical_problem_input.hpp>
#include <geode/geosciences/simulation/io/physical_problem_output.hpp>

namespace
{
    using Exception = geode::OpenGeodeGeosciencesSimulationException;

    // Item at the given position of a problem collection (insertion order)
    template < typename Items >
    const typename Items::mapped_type& nth_item(
        const Items& items, geode::index_t position )
    {
        Exception::test(
            position < items.size(), "[Test] No item at position ", position );
        return std::next( items.begin(), position )->second;
    }

    // Id of the item at the given position of a problem collection
    template < typename Items >
    geode::uuid nth_id( const Items& items, geode::index_t position )
    {
        Exception::test(
            position < items.size(), "[Test] No item at position ", position );
        return std::next( items.begin(), position )->first;
    }

    bool has_rates( const geode::SourceTerm& source,
        const std::vector< geode::RateStep >& rates )
    {
        return absl::c_equal( source.rates, rates,
            []( const geode::RateStep& step, const geode::RateStep& expected ) {
                return step.time == expected.time && step.rate == expected.rate;
            } );
    }

    bool has_powers( const geode::HeatSource& source,
        const std::vector< geode::TimedPower >& powers )
    {
        return absl::c_equal( source.powers, powers,
            []( const geode::TimedPower& value,
                const geode::TimedPower& expected ) {
                return value.time == expected.time
                       && value.power == expected.power;
            } );
    }

    template < typename Action >
    bool throws_data_error( Action action )
    {
        try
        {
            action();
        }
        catch( const geode::OpenGeodeException& exception )
        {
            return exception.type() == geode::OpenGeodeException::TYPE::data;
        }
        return false;
    }

    // Simulator independent checks, exposed for the tests
    class GenericChecker final : public geode::SimulationChecker
    {
    public:
        GenericChecker(
            const geode::PhysicalProblem& problem, const geode::BRep& model )
            : geode::SimulationChecker( problem, model )
        {
        }

        using geode::SimulationChecker::check_physical_problem_definition;
        using geode::SimulationChecker::check_physical_problem_properties;
        using geode::SimulationChecker::check_physical_problem_regions;
        using geode::SimulationChecker::report;

    private:
        void check_simulator() final {}
    };

    // Constructor arguments of a DeadOilFluid, modified by validation tests
    struct DeadOilData
    {
        std::vector< geode::PHASE > phases;
        std::vector< geode::FluidComponent > components;
        std::vector< double > surface_densities;
        std::vector< geode::HydrocarbonPvtTable > hydrocarbon_pvt;
        std::optional< geode::WaterPvt > water_pvt;
    };

    DeadOilData spe10_dead_oil_data()
    {
        DeadOilData data;
        data.phases = { geode::PHASE::oil, geode::PHASE::gas,
            geode::PHASE::water };
        data.components = { { "oil", 0.114 }, { "gas", 0.016 },
            { "water", 0.018 } };
        data.surface_densities = { 800.0, 0.9907, 1022.0 };
        geode::HydrocarbonPvtTable oil_table;
        oil_table.phase = geode::PHASE::oil;
        oil_table.pressures = { 1e5, 1e7, 5e7 };
        oil_table.formation_volume_factors = { 1.02, 1.01, 0.99 };
        oil_table.viscosities = { 2.9e-3, 3e-3, 3.1e-3 };
        geode::HydrocarbonPvtTable gas_table;
        gas_table.phase = geode::PHASE::gas;
        gas_table.pressures = { 1e5, 1e7, 5e7 };
        gas_table.formation_volume_factors = { 0.9, 0.012, 0.003 };
        gas_table.viscosities = { 1e-5, 1.5e-5, 2.5e-5 };
        data.hydrocarbon_pvt = { oil_table, gas_table };
        data.water_pvt = geode::WaterPvt{ 3.0e7, 1.03, 4.4e-10, 3e-4 };
        return data;
    }

    std::shared_ptr< geode::DeadOilFluid > dead_oil( DeadOilData data )
    {
        return std::make_shared< geode::DeadOilFluid >(
            std::move( data.phases ), std::move( data.components ),
            std::move( data.surface_densities ),
            std::move( data.hydrocarbon_pvt ), std::move( data.water_pvt ) );
    }

    std::shared_ptr< geode::DeadOilFluid > spe10_dead_oil()
    {
        return dead_oil( spe10_dead_oil_data() );
    }

    std::shared_ptr< geode::BrooksCoreyRelativePermeability > brooks_corey(
        std::vector< double > residual_saturations = { 0.1, 0., 0.2 } )
    {
        return std::make_shared< geode::BrooksCoreyRelativePermeability >(
            std::vector< geode::PHASE >{
                geode::PHASE::oil, geode::PHASE::gas, geode::PHASE::water },
            std::move( residual_saturations ),
            std::vector< double >{ 2., 2., 2. },
            std::vector< double >{ 1., 1., 1. } );
    }

    geode::Material reservoir_material( std::string name,
        std::shared_ptr< geode::RelativePermeability > relperm )
    {
        geode::Material material;
        material.name = std::move( name );
        material.pore_compressibility = 1e-9;
        material.reference_pressure = 1e5;
        material.porosity = 0.2;
        material.permeability = std::array< double, 3 >{ 1e-13, 1e-13, 1e-14 };
        material.relative_permeability = std::move( relperm );
        return material;
    }

    geode::PhysicalProblem dead_oil_problem(
        const geode::uuid& model_id, const geode::uuid& block_id )
    {
        geode::PhysicalProblem problem;
        geode::PhysicalProblemBuilder builder{ problem };
        builder.set_name( "spe10" );
        builder.set_model_id( model_id );
        auto flow = std::make_shared< geode::MultiphaseFlow >(
            geode::COMPOSITION_BASIS::mass );
        flow->set_fluid( spe10_dead_oil() );
        builder.set_flow( flow );
        const auto relperm = brooks_corey();
        auto top = reservoir_material( "top", relperm );
        top.regions = { block_id };
        builder.add_material( top );
        builder.add_material( reservoir_material( "default", relperm ) );
        builder.add_initial_condition(
            std::make_shared< geode::UniformInitialCondition >(
                std::vector< geode::uuid >{}, 4.1369e7, 300.,
                std::vector< double >{ 0.9995, 0., 0.0005 } ) );
        builder.set_schedule( { 0., 2e6, 1e3, 5e5 } );
        geode::OutputSettings output;
        output.frequency = 1e5;
        output.restart = true;
        output.restart_frequency = 1e6;
        builder.set_output( output );
        builder.add_source_term( { "injector", "water", { { 0., 10. } } } );
        builder.set_solver_option( "geos", "nonlinear/newtonTol", "1e-4" );
        return problem;
    }

    geode::SimulationReport definition_report(
        const geode::PhysicalProblem& problem )
    {
        const geode::BRep model;
        GenericChecker checker{ problem, model };
        checker.check_physical_problem_definition();
        return std::move( checker.report() );
    }

    // Subject and message, lower case
    std::string issue_text( const geode::SimulationIssue& issue )
    {
        return absl::AsciiStrToLower(
            absl::StrCat( issue.subject, " ", issue.message ) );
    }

    std::vector< const geode::SimulationIssue* > report_issues(
        const geode::SimulationReport& report,
        geode::SIMULATION_ISSUE_SEVERITY severity )
    {
        std::vector< const geode::SimulationIssue* > issues;
        for( const auto& issue : report.issues() )
        {
            if( issue.severity == severity )
            {
                issues.push_back( &issue );
            }
        }
        return issues;
    }

    // Issue of this severity whose subject and message contain the keyword
    const geode::SimulationIssue* find_issue(
        const geode::SimulationReport& report,
        geode::SIMULATION_ISSUE_SEVERITY severity,
        std::string_view keyword )
    {
        const auto lower_keyword = absl::AsciiStrToLower( keyword );
        for( const auto* issue : report_issues( report, severity ) )
        {
            if( absl::StrContains( issue_text( *issue ), lower_keyword ) )
            {
                return issue;
            }
        }
        return nullptr;
    }

    void check_no_issue( const geode::PhysicalProblem& problem )
    {
        const auto report = definition_report( problem );
        Exception::test( report.is_simulable(),
            "[Test] Unexpected issues: ", report.string() );
    }

    void check_issue( const geode::PhysicalProblem& problem,
        std::string_view keyword,
        std::string_view context )
    {
        const auto report = definition_report( problem );
        const auto* issue = find_issue(
            report, geode::SIMULATION_ISSUE_SEVERITY::error, keyword );
        Exception::test( issue != nullptr, "[Test] ", context,
            ": no issue containing \"", keyword, "\" in: ", report.string() );
        Exception::test( issue->stage == geode::SIMULATION_CHECK_STAGE::problem,
            "[Test] ", context, ": problem issues are in the problem stage" );
    }

    void check_dead_oil_fluid( const geode::PhysicalProblem& problem )
    {
        const auto* fluid =
            dynamic_cast< const geode::DeadOilFluid* >( &problem.fluid() );
        Exception::test( fluid != nullptr, "[Test] Fluid should be dead oil" );
        Exception::test(
            fluid->phases().size() == 3
                && fluid->components()[2].name == "water"
                && fluid->hydrocarbon_pvt().size() == 2
                && fluid->hydrocarbon_pvt()[1].viscosities[2] == 2.5e-5
                && fluid->water_pvt()
                && fluid->water_pvt()->compressibility == 4.4e-10,
            "[Test] Wrong dead oil fluid" );
        const auto* flow =
            dynamic_cast< const geode::MultiphaseFlow* >( &problem.flow() );
        Exception::test(
            flow != nullptr && flow->basis() == geode::COMPOSITION_BASIS::mass,
            "[Test] Wrong flow model" );
    }

    void check_materials(
        const geode::PhysicalProblem& problem, const geode::uuid& block_id )
    {
        const auto& materials = problem.materials();
        Exception::test( materials.size() == 2, "[Test] Wrong nb materials" );
        Exception::test(
            nth_item( materials, 0 ).name == "top"
                && nth_item( materials, 0 ).regions.size() == 1
                && nth_item( materials, 0 ).regions[0] == block_id
                && nth_item( materials, 0 ).porosity == 0.2
                && nth_item( materials, 0 ).permeability->at( 2 ) == 1e-14
                && !nth_item( materials, 0 ).capillary_pressure
                && nth_item( materials, 1 ).regions.empty(),
            "[Test] Wrong materials" );
        Exception::test( nth_item( materials, 0 ).relative_permeability
                             == nth_item( materials, 1 ).relative_permeability,
            "[Test] Relative permeability should be shared" );
        const auto* relperm =
            dynamic_cast< const geode::BrooksCoreyRelativePermeability* >(
                nth_item( materials, 0 ).relative_permeability.get() );
        Exception::test(
            relperm != nullptr && relperm->residual_saturations()[2] == 0.2,
            "[Test] Wrong relative permeability" );
    }

    void check_dead_oil_problem( const geode::PhysicalProblem& problem,
        const geode::uuid& model_id,
        const geode::uuid& block_id )
    {
        Exception::test(
            problem.name() == "spe10", "[Test] Wrong problem name" );
        Exception::test( problem.model_id() == model_id, "[Test] Wrong model" );
        check_dead_oil_fluid( problem );
        check_materials( problem, block_id );
        Exception::test( problem.initial_conditions().size() == 1,
            "[Test] Wrong nb initial conditions" );
        const auto* condition =
            dynamic_cast< const geode::UniformInitialCondition* >(
                nth_item( problem.initial_conditions(), 0 ).get() );
        Exception::test( condition != nullptr
                             && condition->pressure() == 4.1369e7
                             && condition->temperature() == 300.
                             && condition->composition()[2] == 0.0005,
            "[Test] Wrong initial condition" );
        Exception::test( problem.schedule().end_time == 2e6
                             && problem.schedule().max_time_step == 5e5,
            "[Test] Wrong schedule" );
        Exception::test( problem.output().frequency == 1e5
                             && problem.output().restart
                             && problem.output().restart_frequency == 1e6,
            "[Test] Wrong output" );
        Exception::test(
            problem.gravity().value( 2 ) == -9.81, "[Test] Wrong gravity" );
        Exception::test(
            problem.solver_options().get( "geos", "nonlinear/newtonTol" )
                == "1e-4",
            "[Test] Wrong solver option" );
        Exception::test( !problem.thermal(), "[Test] Should be isothermal" );
        Exception::test(
            problem.source_terms().size() == 1
                && nth_item( problem.source_terms(), 0 ).well == "injector"
                && nth_item( problem.source_terms(), 0 ).component == "water"
                && has_rates(
                    nth_item( problem.source_terms(), 0 ), { { 0., 10. } } ),
            "[Test] Wrong source term" );
    }

    void test_dead_oil_roundtrip()
    {
        const geode::uuid model_id;
        const geode::uuid block_id;
        const auto problem = dead_oil_problem( model_id, block_id );
        check_no_issue( problem );
        check_dead_oil_problem( problem, model_id, block_id );

        const auto filename = absl::StrCat(
            "dead_oil.", geode::PhysicalProblem::native_extension_static() );
        geode::save_physical_problem( problem, filename );
        const auto reloaded = geode::load_one(
            geode::load_physical_problem( filename ), filename );
        Exception::test( reloaded.id() == problem.id(), "[Test] Wrong id" );
        check_dead_oil_problem( reloaded, model_id, block_id );
        check_no_issue( reloaded );

        const auto clone = reloaded.clone();
        check_dead_oil_problem( clone, model_id, block_id );
        Exception::test( &clone.fluid() == &reloaded.fluid(),
            "[Test] Clone should share the fluid" );
    }

    std::shared_ptr< geode::SinglePhaseFluid > water_fluid( double density )
    {
        return std::make_shared< geode::SinglePhaseFluid >(
            std::vector< geode::PHASE >{ geode::PHASE::water },
            std::vector< geode::FluidComponent >{ { "water", 0.018 } }, density,
            1e-3, 1e-9, 0., 1e5 );
    }

    std::shared_ptr< geode::SinglePhaseFlow > water_flow( double density )
    {
        auto flow = std::make_shared< geode::SinglePhaseFlow >();
        flow->set_fluid( water_fluid( density ) );
        return flow;
    }

    double fluid_density( const geode::FluidModel& fluid )
    {
        const auto* water =
            dynamic_cast< const geode::SinglePhaseFluid* >( &fluid );
        Exception::test( water != nullptr, "[Test] Wrong fluid type" );
        return water->reference_density();
    }

    void test_shared_accessors()
    {
        geode::PhysicalProblem problem;
        geode::PhysicalProblemBuilder builder{ problem };
        builder.set_flow( water_flow( 1000. ) );
        builder.add_initial_condition(
            std::make_shared< geode::UniformInitialCondition >(
                std::vector< geode::uuid >{}, 1.5e7, 320. ) );
        const auto flow = problem.shared_flow();
        const auto fluid = problem.shared_fluid();
        const auto condition = nth_item( problem.initial_conditions(), 0 );
        Exception::test(
            flow.get() == &problem.flow() && fluid.get() == &problem.fluid()
                && condition.get()
                       == nth_item( problem.initial_conditions(), 0 ).get(),
            "[Test] Shared accessors should return the parts of the problem" );
        Exception::test( flow->shared_fluid() == fluid,
            "[Test] The flow should share its fluid" );
        const auto clone = problem.clone();
        Exception::test(
            clone.shared_fluid() == fluid
                && nth_item( clone.initial_conditions(), 0 ) == condition,
            "[Test] The clone should share the parts" );

        builder.set_flow( water_flow( 900. ) );
        builder.remove_initial_condition(
            nth_id( problem.initial_conditions(), 0 ) );
        Exception::test( fluid_density( *fluid ) == 1000.
                             && fluid_density( flow->fluid() ) == 1000.,
            "[Test] The shared flow and fluid should outlive set_flow" );
        Exception::test( fluid_density( *problem.shared_fluid() ) == 900.,
            "[Test] The problem should share its new fluid" );
        const auto* uniform =
            dynamic_cast< const geode::UniformInitialCondition* >(
                condition.get() );
        Exception::test( uniform != nullptr && uniform->pressure() == 1.5e7,
            "[Test] The shared initial condition should outlive its removal" );
        Exception::test( problem.initial_conditions().size() == 0,
            "[Test] The initial condition should be removed" );

        auto own_flow = water_flow( 800. );
        const auto own_fluid = own_flow->shared_fluid();
        own_flow->set_fluid( water_fluid( 700. ) );
        Exception::test(
            fluid_density( *own_fluid ) == 800.
                && fluid_density( *own_flow->shared_fluid() ) == 700.,
            "[Test] The shared fluid should outlive set_fluid" );

        geode::PhysicalProblem empty;
        bool has_thrown{ false };
        try
        {
            const auto none = empty.shared_flow();
        }
        catch( const geode::OpenGeodeException& )
        {
            has_thrown = true;
        }
        Exception::test(
            has_thrown, "[Test] shared_flow without flow should throw" );
        has_thrown = false;
        try
        {
            const auto& none = empty.initial_condition( geode::uuid{} );
            geode_unused( none );
        }
        catch( const geode::OpenGeodeException& )
        {
            has_thrown = true;
        }
        Exception::test( has_thrown,
            "[Test] initial_condition of an unknown id should throw" );
        has_thrown = false;
        try
        {
            const auto none = geode::SinglePhaseFlow{}.shared_fluid();
        }
        catch( const geode::OpenGeodeException& )
        {
            has_thrown = true;
        }
        Exception::test(
            has_thrown, "[Test] shared_fluid without fluid should throw" );
    }

    geode::PhysicalProblem thermal_single_phase_problem()
    {
        geode::PhysicalProblem problem;
        geode::PhysicalProblemBuilder builder{ problem };
        auto fluid = std::make_shared< geode::SinglePhaseFluid >(
            std::vector< geode::PHASE >{ geode::PHASE::water },
            std::vector< geode::FluidComponent >{ { "water", 0.018 } }, 1000.,
            1e-3, 5e-10, 0., 0.,
            geode::FluidThermalProperties{ 4180., 2e-4, 0. } );
        auto flow = std::make_shared< geode::SinglePhaseFlow >();
        flow->set_fluid( fluid );
        builder.set_flow( flow );
        builder.set_thermal( geode::ThermalParameters{ 300. } );
        geode::Material material;
        material.name = "rock";
        material.porosity = 0.1;
        material.permeability = std::array< double, 3 >{ 1e-14, 1e-14, 1e-14 };
        material.thermal =
            geode::RockThermalProperties{ 2e6, { 2.5, 2.5, 2.5 } };
        builder.add_material( material );
        builder.add_initial_condition(
            std::make_shared< geode::UniformInitialCondition >(
                std::vector< geode::uuid >{}, 1e7, 350. ) );
        builder.set_schedule( { 0., 1e6, 1e2, std::nullopt } );
        builder.set_gravity( geode::Vector3D{ { 0., 0., 0. } } );
        return problem;
    }

    void test_thermal_single_phase_roundtrip()
    {
        const auto problem = thermal_single_phase_problem();
        check_no_issue( problem );
        const auto filename = absl::StrCat(
            "thermal.", geode::PhysicalProblem::native_extension_static() );
        geode::save_physical_problem( problem, filename );
        const auto reloaded = geode::load_one(
            geode::load_physical_problem( filename ), filename );
        check_no_issue( reloaded );
        const auto* fluid =
            dynamic_cast< const geode::SinglePhaseFluid* >( &reloaded.fluid() );
        Exception::test(
            fluid != nullptr && fluid->thermal()
                && fluid->thermal()->specific_heat_capacity == 4180.,
            "[Test] Wrong thermal fluid" );
        Exception::test(
            reloaded.thermal()
                && reloaded.thermal()->reference_temperature == 300.,
            "[Test] Wrong thermal parameters" );
        Exception::test(
            nth_item( reloaded.materials(), 0 ).thermal
                && nth_item( reloaded.materials(), 0 )
                           .thermal->thermal_conductivity[1]
                       == 2.5
                && !nth_item( reloaded.materials(), 0 ).relative_permeability,
            "[Test] Wrong rock thermal properties" );
        Exception::test( reloaded.gravity().value( 2 ) == 0.
                             && !reloaded.schedule().max_time_step,
            "[Test] Wrong gravity or schedule" );
    }

    geode::SaturationTable saturation_table( std::vector< double > values )
    {
        return { { 0., 0.5, 1. }, std::move( values ) };
    }

    geode::PhysicalProblem co2_brine_problem()
    {
        geode::PhysicalProblem problem;
        geode::PhysicalProblemBuilder builder{ problem };
        const std::vector< geode::PHASE > phases{ geode::PHASE::gas,
            geode::PHASE::water };
        auto fluid = std::make_shared< geode::Co2BrineFluid >( phases,
            std::vector< geode::FluidComponent >{
                { "co2", 0.044 }, { "water", 0.018 } },
            geode::CO2_BRINE_CORRELATION::ezrokhi, 1.,
            geode::ValidityRange{ 1e5, 7.5e7, 1e5 },
            geode::ValidityRange{ 285., 395., 5. },
            std::vector< double >{ 0.1, -1e-4, 1e-7 } );
        auto flow = std::make_shared< geode::MultiphaseFlow >();
        flow->set_fluid( fluid );
        builder.set_flow( flow );
        auto relperm = std::make_shared< geode::TableRelativePermeability >(
            phases, std::vector< geode::TwoPhaseRelativePermeabilityTable >{
                        { geode::PHASE::water, geode::PHASE::gas,
                            saturation_table( { 0., 0.2, 1. } ),
                            saturation_table( { 0., 0.3, 0.9 } ) } } );
        auto capillary = std::make_shared< geode::TableCapillaryPressure >(
            phases, std::vector< geode::TwoPhaseCapillaryPressureTable >{
                        { geode::PHASE::water, geode::PHASE::gas,
                            saturation_table( { 1e5, 1e4, 0. } ) } } );
        auto material = reservoir_material( "aquifer", relperm );
        material.capillary_pressure = capillary;
        builder.add_material( material );
        builder.add_initial_condition(
            std::make_shared< geode::UniformInitialCondition >(
                std::vector< geode::uuid >{}, 2e7, 330.,
                std::vector< double >{ 0., 1. } ) );
        builder.set_schedule( { 0., 1e7, 1e3, 1e6 } );
        return problem;
    }

    void test_co2_brine_roundtrip()
    {
        const auto problem = co2_brine_problem();
        check_no_issue( problem );
        const auto filename = absl::StrCat(
            "co2_brine.", geode::PhysicalProblem::native_extension_static() );
        geode::save_physical_problem( problem, filename );
        const auto reloaded = geode::load_one(
            geode::load_physical_problem( filename ), filename );
        check_no_issue( reloaded );
        const auto* fluid =
            dynamic_cast< const geode::Co2BrineFluid* >( &reloaded.fluid() );
        Exception::test(
            fluid != nullptr
                && fluid->correlation() == geode::CO2_BRINE_CORRELATION::ezrokhi
                && fluid->temperature_range().max == 395.
                && fluid->ezrokhi_density_coefficients().size() == 3,
            "[Test] Wrong CO2-brine fluid" );
        const auto& material = nth_item( reloaded.materials(), 0 );
        const auto* relperm =
            dynamic_cast< const geode::TableRelativePermeability* >(
                material.relative_permeability.get() );
        Exception::test(
            relperm != nullptr && relperm->tables().size() == 1
                && relperm->tables()[0].non_wetting_kr.values[1] == 0.3,
            "[Test] Wrong table relative permeability" );
        const auto* capillary =
            dynamic_cast< const geode::TableCapillaryPressure* >(
                material.capillary_pressure.get() );
        Exception::test(
            capillary != nullptr
                && capillary->tables()[0].pressure.values[0] == 1e5,
            "[Test] Wrong table capillary pressure" );
    }

    void test_phase_component()
    {
        const auto three_phase = spe10_dead_oil();
        Exception::test(
            geode::phase_component( *three_phase, geode::PHASE::gas ) == 1
                && geode::phase_component( *three_phase, geode::PHASE::water )
                       == 2,
            "[Test] Wrong three-phase components" );
        auto data = spe10_dead_oil_data();
        data.phases = { geode::PHASE::oil, geode::PHASE::water };
        data.components = { { "oil", 0.114 }, { "water", 0.018 } };
        const auto two_phase = dead_oil( data );
        Exception::test(
            geode::phase_component( *two_phase, geode::PHASE::water ) == 1
                && !geode::phase_component( *two_phase, geode::PHASE::gas ),
            "[Test] Wrong two-phase components" );
        data.components.pop_back();
        const auto missing_component = dead_oil( data );
        Exception::test(
            !geode::phase_component( *missing_component, geode::PHASE::oil ),
            "[Test] Phase components need one component per phase" );
    }

    template < typename Modifier >
    void check_broken_problem(
        Modifier modifier, std::string_view keyword, std::string_view context )
    {
        auto problem = dead_oil_problem( geode::uuid{}, geode::uuid{} );
        geode::PhysicalProblemBuilder builder{ problem };
        modifier( problem, builder );
        check_issue( problem, keyword, context );
    }

    std::shared_ptr< geode::MultiphaseFlow > modified_dead_oil_flow(
        const std::function< void( DeadOilData& ) >& modifier )
    {
        auto data = spe10_dead_oil_data();
        modifier( data );
        auto flow = std::make_shared< geode::MultiphaseFlow >();
        flow->set_fluid( dead_oil( std::move( data ) ) );
        return flow;
    }

    void test_fluid_validation()
    {
        check_broken_problem(
            []( auto&, auto& builder ) {
                builder.set_flow(
                    modified_dead_oil_flow( []( DeadOilData& fluid ) {
                        fluid.hydrocarbon_pvt.pop_back();
                    } ) );
            },
            "PVT table for phase gas", "missing gas PVT" );
        check_broken_problem(
            []( auto&, auto& builder ) {
                builder.set_flow(
                    modified_dead_oil_flow( []( DeadOilData& fluid ) {
                        fluid.hydrocarbon_pvt[0].pressures = { 1e7, 1e5, 5e7 };
                    } ) );
            },
            "strictly increasing", "PVT pressures" );
        check_broken_problem(
            []( auto&, auto& builder ) {
                builder.set_flow(
                    modified_dead_oil_flow( []( DeadOilData& fluid ) {
                        fluid.water_pvt.reset();
                    } ) );
            },
            "water PVT", "missing water PVT" );
        check_broken_problem(
            []( auto&, auto& builder ) {
                builder.set_flow(
                    modified_dead_oil_flow( []( DeadOilData& fluid ) {
                        fluid.components[1].name = "oil";
                    } ) );
            },
            "defined several times", "duplicated component" );
    }

    void test_material_validation()
    {
        check_broken_problem(
            []( const auto& problem, auto& builder ) {
                auto material = nth_item( problem.materials(), 0 );
                material.porosity = 1.5;
                builder.set_material(
                    nth_id( problem.materials(), 0 ), material );
            },
            "porosity", "porosity range" );
        check_broken_problem(
            []( const auto& problem, auto& builder ) {
                auto material = nth_item( problem.materials(), 1 );
                material.name = "top";
                builder.set_material(
                    nth_id( problem.materials(), 1 ), material );
            },
            "unique", "duplicated material name" );
        check_broken_problem(
            []( const auto& problem, auto& builder ) {
                auto material = nth_item( problem.materials(), 0 );
                material.regions.clear();
                builder.set_material(
                    nth_id( problem.materials(), 0 ), material );
            },
            "no region", "two default materials" );
        check_broken_problem(
            []( const auto& problem, auto& builder ) {
                auto material = nth_item( problem.materials(), 0 );
                material.relative_permeability.reset();
                builder.set_material(
                    nth_id( problem.materials(), 0 ), material );
            },
            "needs a relative permeability", "missing relperm" );
        check_broken_problem(
            []( const auto& problem, auto& builder ) {
                auto material = nth_item( problem.materials(), 0 );
                material.relative_permeability =
                    brooks_corey( { 0.5, 0.2, 0.4 } );
                builder.set_material(
                    nth_id( problem.materials(), 0 ), material );
            },
            "residual saturations", "residual saturation sum" );
    }

    void test_condition_and_schedule_validation()
    {
        check_broken_problem(
            []( const auto& problem, auto& builder ) {
                builder.remove_initial_condition(
                    nth_id( problem.initial_conditions(), 0 ) );
                builder.add_initial_condition(
                    std::make_shared< geode::UniformInitialCondition >(
                        std::vector< geode::uuid >{}, 1e7, std::nullopt,
                        std::vector< double >{ 0.5, 0.2, 0.2 } ) );
            },
            "sum to 1", "composition sum" );
        check_broken_problem(
            []( const auto& problem, auto& builder ) {
                builder.remove_initial_condition(
                    nth_id( problem.initial_conditions(), 0 ) );
            },
            "No initial condition", "no initial condition" );
        check_broken_problem(
            []( auto&, auto& builder ) {
                builder.set_schedule( { 10., 5., 1., std::nullopt } );
            },
            "end time", "schedule order" );
        check_broken_problem(
            []( auto&, auto& builder ) {
                geode::OutputSettings output;
                output.times = { 1e9 };
                builder.set_output( output );
            },
            "Output times", "output time" );
        check_broken_problem(
            []( auto&, auto& builder ) {
                geode::OutputSettings output;
                output.restart_frequency = 0.;
                builder.set_output( output );
            },
            "Restart frequency", "restart frequency" );
        check_broken_problem(
            []( auto&, auto& builder ) {
                builder.add_source_term(
                    { "injector", "brine", { { 0., 1. } } } );
            },
            "unknown component brine", "source component" );
        check_broken_problem(
            []( auto&, auto& builder ) {
                builder.add_source_term(
                    { "injector", "water", { { 0., -1. } } } );
            },
            "Several source terms", "duplicated source term" );
        check_broken_problem(
            []( const auto& problem, auto& builder ) {
                builder.remove_source_term(
                    nth_id( problem.source_terms(), 0 ) );
                builder.add_source_term( { "", "water", { { 0., 1. } } } );
            },
            "no well", "source well" );
        check_broken_problem(
            []( auto&, auto& builder ) {
                builder.set_thermal( geode::ThermalParameters{ 300. } );
            },
            "needs thermal properties", "thermal material" );
    }

    geode::PhysicalProblem mechanics_problem()
    {
        geode::PhysicalProblem problem;
        geode::PhysicalProblemBuilder builder{ problem };
        builder.set_name( "gravity" );
        builder.set_solid_mechanics( geode::SolidMechanics{} );
        builder.set_schedule( { 0., 1., 1., std::nullopt } );
        return problem;
    }

    template < typename Modifier >
    void check_broken_mechanics_problem(
        Modifier modifier, std::string_view keyword, std::string_view context )
    {
        auto problem = mechanics_problem();
        geode::PhysicalProblemBuilder builder{ problem };
        modifier( builder );
        check_issue( problem, keyword, context );
    }

    void test_solid_mechanics()
    {
        const auto problem = mechanics_problem();
        check_no_issue( problem );
        const auto filename = absl::StrCat(
            "gravity.", geode::PhysicalProblem::native_extension_static() );
        geode::save_physical_problem( problem, filename );
        const auto reloaded = geode::load_one(
            geode::load_physical_problem( filename ), filename );
        Exception::test(
            !reloaded.has_flow() && reloaded.solid_mechanics()
                && reloaded.solid_mechanics()->law
                       == geode::SOLID_MECHANICS_LAW::linear_elastic_isotropic,
            "[Test] Wrong reloaded solid mechanics" );
        check_no_issue( reloaded );
        Exception::test( reloaded.clone().solid_mechanics().has_value(),
            "[Test] Clone should keep the solid mechanics" );
        auto tension_problem = mechanics_problem();
        geode::PhysicalProblemBuilder{ tension_problem }.set_solid_mechanics(
            { geode::SOLID_MECHANICS_LAW::linear_elastic_isotropic,
                geode::STRESS_SIGN_CONVENTION::tension_positive } );
        geode::save_physical_problem( tension_problem, filename );
        Exception::test(
            geode::load_one(
                geode::load_physical_problem( filename ), filename )
                    .solid_mechanics()
                    ->sign_convention
                == geode::STRESS_SIGN_CONVENTION::tension_positive,
            "[Test] Wrong reloaded sign convention" );
        Exception::test(
            !dead_oil_problem( geode::uuid{}, geode::uuid{} ).solid_mechanics(),
            "[Test] Flow problems have no solid mechanics" );

        check_broken_mechanics_problem(
            []( geode::PhysicalProblemBuilder& builder ) {
                builder.set_thermal( { 300. } );
            },
            "Thermal parameters require", "Thermal mechanics" );
        check_broken_mechanics_problem(
            []( geode::PhysicalProblemBuilder& builder ) {
                builder.add_initial_condition(
                    std::make_shared< geode::UniformInitialCondition >(
                        std::vector< geode::uuid >{}, 1e7, 300.,
                        std::vector< double >{ 1. } ) );
            },
            "Initial conditions require", "Mechanics initial condition" );
        check_broken_mechanics_problem(
            []( geode::PhysicalProblemBuilder& builder ) {
                builder.add_source_term(
                    { "injector", "water", { { 0., 10. } } } );
            },
            "Source terms require", "Mechanics source term" );
        check_broken_mechanics_problem(
            []( geode::PhysicalProblemBuilder& builder ) {
                builder.remove_solid_mechanics();
            },
            "No flow model nor solid mechanics", "Empty problem" );
    }

    // Dead oil flow and solid mechanics, without pore compressibility
    geode::PhysicalProblem poromechanics_problem()
    {
        auto problem = dead_oil_problem( geode::uuid{}, geode::uuid{} );
        geode::PhysicalProblemBuilder builder{ problem };
        builder.set_solid_mechanics( geode::SolidMechanics{} );
        const auto materials = problem.materials();
        for( auto [material_id, material] : materials )
        {
            material.pore_compressibility = 0;
            material.reference_pressure = 0;
            builder.set_material( material_id, std::move( material ) );
        }
        return problem;
    }

    void test_poromechanics()
    {
        check_no_issue( poromechanics_problem() );
        auto thermal = thermal_single_phase_problem();
        geode::PhysicalProblemBuilder{ thermal }.set_solid_mechanics(
            geode::SolidMechanics{} );
        check_no_issue( thermal );
        auto compressible = dead_oil_problem( geode::uuid{}, geode::uuid{} );
        geode::PhysicalProblemBuilder{ compressible }.set_solid_mechanics(
            geode::SolidMechanics{} );
        check_issue( compressible, "must be 0 with solid mechanics",
            "Pore compressibility with solid mechanics" );
    }

    // One tetrahedron Block carrying a uniform initial_stress
    geode::BRep stressed_model( const std::array< double, 3 >& stress )
    {
        geode::BRep model;
        geode::BRepBuilder model_builder{ model };
        const auto& block_id = model_builder.add_block();
        auto mesh_builder =
            model_builder.block_mesh_builder( model.block( block_id ) );
        mesh_builder->create_point( geode::Point3D{ { 0., 0., 0. } } );
        mesh_builder->create_point( geode::Point3D{ { 1., 0., 0. } } );
        mesh_builder->create_point( geode::Point3D{ { 0., 1., 0. } } );
        mesh_builder->create_point( geode::Point3D{ { 0., 0., 1. } } );
        const std::array< geode::index_t, 4 > vertices{ 0, 1, 2, 3 };
        const std::vector< std::vector< geode::local_index_t > > facets{
            { 1, 3, 2 }, { 0, 2, 3 }, { 3, 1, 0 }, { 0, 1, 2 }
        };
        mesh_builder->create_polyhedron( vertices, facets );
        const geode::uuid attribute_id;
        geode::AttributeValues< std::array< double, 3 > > values;
        values.default_value = stress;
        model.block( block_id )
            .mesh()
            .polyhedron_attribute_manager()
            .create_attribute< geode::ConstantAttribute,
                std::array< double, 3 > >(
                "initial_stress", attribute_id, values, {} );
        model_builder.set_physical_property(
            geode::PHYSICAL_PROPERTY_NAME::initial_stress,
            geode::Block3D::component_type_static(), attribute_id );
        return model;
    }

    geode::SimulationReport properties_report(
        const geode::PhysicalProblem& problem, const geode::BRep& model )
    {
        GenericChecker checker{ problem, model };
        checker.check_physical_problem_properties();
        return std::move( checker.report() );
    }

    // Warnings are copied: the report is a temporary
    std::vector< std::shared_ptr< geode::SimulationIssue > > property_warnings(
        const geode::PhysicalProblem& problem, const geode::BRep& model )
    {
        std::vector< std::shared_ptr< geode::SimulationIssue > > warnings;
        const auto report = properties_report( problem, model );
        for( const auto* issue :
            report_issues( report, geode::SIMULATION_ISSUE_SEVERITY::warning ) )
        {
            warnings.push_back(
                std::make_shared< geode::SimulationIssue >( *issue ) );
        }
        return warnings;
    }

    void test_stress_sign_warning()
    {
        // In-situ stresses, tension positive
        const auto model = stressed_model( { -1e7, -1e7, -2e7 } );
        auto problem = mechanics_problem();
        const auto warnings = property_warnings( problem, model );
        Exception::test(
            warnings.size() == 1
                && warnings.front()->subject == "initial_stress"
                && absl::StrContains( warnings.front()->fix, "opposite one" ),
            "[Test] Tension positive stresses read as compression positive "
            "should be reported" );
        geode::PhysicalProblemBuilder{ problem }.set_solid_mechanics(
            { geode::SOLID_MECHANICS_LAW::linear_elastic_isotropic,
                geode::STRESS_SIGN_CONVENTION::tension_positive } );
        Exception::test( property_warnings( problem, model ).empty(),
            "[Test] Stresses matching the convention should not be reported" );
        Exception::test(
            property_warnings( mechanics_problem(), geode::BRep{} ).empty(),
            "[Test] A model without initial stress has no warning" );
    }

    template < template < typename > class Attribute, typename T >
    void set_block_property( geode::BRep& model,
        geode::PHYSICAL_PROPERTY_NAME property,
        std::string_view name,
        const T& value )
    {
        const geode::uuid attribute_id;
        geode::AttributeValues< T > values;
        values.default_value = value;
        for( const auto& block : model.blocks() )
        {
            block.mesh()
                .polyhedron_attribute_manager()
                .create_attribute< Attribute, T >(
                    name, attribute_id, values, {} );
        }
        geode::BRepBuilder{ model }.set_physical_property(
            property, geode::Block3D::component_type_static(), attribute_id );
    }

    template < typename T >
    void set_surface_property( geode::BRep& model,
        geode::PHYSICAL_PROPERTY_NAME property,
        std::string_view name,
        absl::Span< const T > polygon_values )
    {
        const geode::uuid attribute_id;
        geode::AttributeValues< T > values;
        values.default_value = polygon_values.front();
        for( const auto& surface : model.surfaces() )
        {
            auto& manager = surface.mesh().polygon_attribute_manager();
            manager.create_attribute< geode::VariableAttribute, T >(
                name, attribute_id, values, {} );
            auto attribute =
                manager.find_attribute< geode::VariableAttribute, T >(
                    attribute_id );
            for( const auto polygon : geode::Indices{ polygon_values } )
            {
                attribute->set_value( polygon, polygon_values[polygon] );
            }
        }
        geode::BRepBuilder{ model }.set_physical_property(
            property, geode::Surface3D::component_type_static(), attribute_id );
    }

    // One tetrahedron Block with elastic moduli and one two-triangle Surface
    geode::BRep elastic_moduli_model()
    {
        auto model = stressed_model( { 1e7, 1e7, 2e7 } );
        set_block_property< geode::ConstantAttribute >( model,
            geode::PHYSICAL_PROPERTY_NAME::bulk_modulus, "bulk_modulus", 5e9 );
        set_block_property< geode::ConstantAttribute >( model,
            geode::PHYSICAL_PROPERTY_NAME::shear_modulus, "shear_modulus",
            4e9 );
        geode::BRepBuilder model_builder{ model };
        const auto& surface_id = model_builder.add_surface();
        auto mesh_builder =
            model_builder.surface_mesh_builder( model.surface( surface_id ) );
        mesh_builder->create_point( geode::Point3D{ { 0., 0., 0. } } );
        mesh_builder->create_point( geode::Point3D{ { 1., 0., 0. } } );
        mesh_builder->create_point( geode::Point3D{ { 1., 1., 0. } } );
        mesh_builder->create_point( geode::Point3D{ { 0., 1., 0. } } );
        mesh_builder->create_polygon(
            std::array< geode::index_t, 3 >{ 0, 1, 2 } );
        mesh_builder->create_polygon(
            std::array< geode::index_t, 3 >{ 0, 2, 3 } );
        return model;
    }

    geode::BRep elastic_model()
    {
        auto model = elastic_moduli_model();
        set_block_property< geode::ConstantAttribute >(
            model, geode::PHYSICAL_PROPERTY_NAME::density, "density", 2650. );
        return model;
    }

    constexpr double FREE{ std::numeric_limits< double >::quiet_NaN() };

    void set_displacement( geode::BRep& model,
        absl::Span< const std::array< double, 3 > > polygon_values )
    {
        set_surface_property( model,
            geode::PHYSICAL_PROPERTY_NAME::boundary_displacement,
            "displacement", polygon_values );
    }

    // Elastic model of poromechanics with a fixed Surface
    geode::BRep poroelastic_model( double biot_coefficient )
    {
        auto model = elastic_moduli_model();
        set_block_property< geode::ConstantAttribute >( model,
            geode::PHYSICAL_PROPERTY_NAME::grain_density, "grain_density",
            2650. );
        set_block_property< geode::ConstantAttribute >( model,
            geode::PHYSICAL_PROPERTY_NAME::biot_coefficient, "biot_coefficient",
            biot_coefficient );
        set_displacement( model,
            std::array< std::array< double, 3 >, 1 >{ { { 0., 0., 0. } } } );
        return model;
    }

    void set_thermal_expansion( geode::BRep& model )
    {
        set_block_property< geode::ConstantAttribute >( model,
            geode::PHYSICAL_PROPERTY_NAME::thermal_expansion_coefficient,
            "thermal_expansion_coefficient", 1e-5 );
    }

    void check_property_issues( const geode::PhysicalProblem& problem,
        const geode::BRep& model,
        absl::Span< const std::string_view > keywords,
        std::string_view context )
    {
        const auto report = properties_report( problem, model );
        Exception::test( report.nb_errors() == keywords.size(), "[Test] ",
            context, ": unexpected issues: ", report.string() );
        for( const auto& keyword : keywords )
        {
            const auto* issue = find_issue(
                report, geode::SIMULATION_ISSUE_SEVERITY::error, keyword );
            Exception::test( issue != nullptr, "[Test] ", context,
                ": missing issue ", keyword, " in ", report.string() );
            Exception::test(
                issue->stage == geode::SIMULATION_CHECK_STAGE::properties,
                "[Test] ", context, ": wrong stage for ", keyword );
        }
    }

    // The only location of the issue: its component elements
    void check_issue_elements( const geode::SimulationReport& report,
        std::string_view keyword,
        absl::Span< const geode::index_t > elements,
        std::string_view context )
    {
        const auto* issue = find_issue(
            report, geode::SIMULATION_ISSUE_SEVERITY::error, keyword );
        Exception::test( issue != nullptr && issue->locations.size() == 1,
            "[Test] ", context, ": one location expected in ",
            report.string() );
        const auto& location = issue->locations.front();
        auto listed = location.elements;
        if( location.all_elements )
        {
            listed.resize( location.nb_elements );
            absl::c_iota( listed, 0 );
        }
        Exception::test( absl::c_equal( listed, elements )
                             && location.element_type
                                    != geode::SIMULATION_ELEMENT_TYPE::none,
            "[Test] ", context, ": wrong elements in ", issue->string() );
    }

    void test_mechanics_properties_validation()
    {
        const auto problem = mechanics_problem();
        auto model = elastic_model();
        check_property_issues(
            problem, model, { "along x, y, z" }, "No displacement" );
        set_displacement( model,
            std::array< std::array< double, 3 >, 1 >{ { { 0., 0., 0. } } } );
        check_property_issues( problem, model, {}, "Fixed Surface" );

        auto partial = elastic_model();
        set_displacement(
            partial, std::array< std::array< double, 3 >, 2 >{
                         { { 0., FREE, FREE }, { 0., FREE, FREE } } } );
        check_property_issues(
            problem, partial, { "along y, z" }, "Free components" );

        auto non_uniform = elastic_model();
        set_displacement(
            non_uniform, std::array< std::array< double, 3 >, 2 >{
                             { { 0., 0., 0. }, { 1., 0., 0. } } } );
        check_property_issues( problem, non_uniform,
            { "not uniform", "along x, y, z" }, "Non uniform displacement" );
        check_issue_elements( properties_report( problem, non_uniform ),
            "not uniform", std::array< geode::index_t, 1 >{ 1 },
            "Non uniform polygon" );

        auto tractions = elastic_model();
        set_displacement( tractions,
            std::array< std::array< double, 3 >, 1 >{ { { 0., 0., 0. } } } );
        set_surface_property< std::array< double, 3 > >( tractions,
            geode::PHYSICAL_PROPERTY_NAME::boundary_traction, "traction",
            std::array< std::array< double, 3 >, 2 >{
                { { 0., 0., 1e6 }, { FREE, 0., 1e6 } } } );
        set_surface_property< double >( tractions,
            geode::PHYSICAL_PROPERTY_NAME::boundary_normal_traction,
            "normal_traction", std::array< double, 1 >{ 1e6 } );
        set_surface_property< double >( tractions,
            geode::PHYSICAL_PROPERTY_NAME::boundary_pressure, "pressure",
            std::array< double, 1 >{ 1e7 } );
        check_property_issues( problem, tractions,
            { "boundary_traction non-finite values",
                "flow boundary condition without flow model" },
            "Invalid tractions" );

        auto invalid_rock = elastic_model();
        set_displacement( invalid_rock,
            std::array< std::array< double, 3 >, 1 >{ { { 0., 0., 0. } } } );
        set_block_property< geode::ConstantAttribute >( invalid_rock,
            geode::PHYSICAL_PROPERTY_NAME::bulk_modulus, "negative_modulus",
            -1. );
        set_block_property< geode::ConstantAttribute >( invalid_rock,
            geode::PHYSICAL_PROPERTY_NAME::initial_stress, "scalar_stress",
            1e7 );
        check_property_issues( problem, invalid_rock,
            { "bulk_modulus values outside (0, +inf)",
                "initial_stress must store std::array< double, 3 > values" },
            "Invalid rock" );

        auto missing_rock = stressed_model( { 1e7, 1e7, 2e7 } );
        check_property_issues( problem, missing_rock,
            { "bulk_modulus missing", "shear_modulus missing",
                "density missing", "along x, y, z" },
            "Missing rock properties" );

        check_property_issues( dead_oil_problem( geode::uuid{}, geode::uuid{} ),
            model, { "mechanical boundary condition without solid mechanics" },
            "Flow with displacement" );
    }

    void test_poromechanics_properties_validation()
    {
        auto problem = thermal_single_phase_problem();
        geode::PhysicalProblemBuilder{ problem }.set_solid_mechanics(
            geode::SolidMechanics{} );
        auto model = poroelastic_model( 0.8 );
        check_property_issues( problem, model,
            { "thermal_expansion_coefficient missing" },
            "Thermal without expansion" );
        set_thermal_expansion( model );
        set_surface_property< double >( model,
            geode::PHYSICAL_PROPERTY_NAME::boundary_pressure, "pressure",
            std::array< double, 1 >{ 1e7 } );
        check_property_issues(
            problem, model, {}, "Poromechanics with boundary pressure" );

        auto invalid_biot = poroelastic_model( 1.5 );
        set_thermal_expansion( invalid_biot );
        check_property_issues( problem, invalid_biot,
            { "biot_coefficient values outside (0, 1]" }, "Invalid Biot" );
        check_issue_elements( properties_report( problem, invalid_biot ),
            "biot_coefficient values outside",
            std::array< geode::index_t, 1 >{ 0 }, "Invalid Biot polyhedron" );

        auto biot_below_porosity = poroelastic_model( 0.05 );
        set_thermal_expansion( biot_below_porosity );
        check_property_issues( problem, biot_below_porosity,
            { "biot_coefficient smaller than the porosity" },
            "Biot below material porosity" );
        set_block_property< geode::ConstantAttribute >( biot_below_porosity,
            geode::PHYSICAL_PROPERTY_NAME::porosity, "porosity", 0.01 );
        check_property_issues(
            problem, biot_below_porosity, {}, "Biot above porosity property" );

        auto bulk_density = elastic_model();
        set_displacement( bulk_density,
            std::array< std::array< double, 3 >, 1 >{ { { 0., 0., 0. } } } );
        check_property_issues( poromechanics_problem(), bulk_density,
            { "bulk density of solid mechanics", "grain_density missing",
                "biot_coefficient missing" },
            "Mechanics only rock" );
    }

    bool has_warning(
        absl::Span< const std::shared_ptr< geode::SimulationIssue > > warnings,
        std::string_view keyword )
    {
        return absl::c_any_of( warnings, [keyword]( const auto& warning ) {
            return absl::StrContains( issue_text( *warning ), keyword );
        } );
    }

    std::string warnings_string(
        absl::Span< const std::shared_ptr< geode::SimulationIssue > > warnings )
    {
        std::vector< std::string > texts;
        for( const auto& warning : warnings )
        {
            texts.push_back( warning->string() );
        }
        return absl::StrJoin( texts, " | " );
    }

    void test_ignored_coupling_properties_warning()
    {
        auto model = poroelastic_model( 0.8 );
        const auto mechanics_warnings =
            property_warnings( mechanics_problem(), model );
        Exception::test(
            mechanics_warnings.size() == 2
                && has_warning( mechanics_warnings, "biot_coefficient ignored" )
                && has_warning( mechanics_warnings, "grain_density ignored" ),
            "[Test] Poromechanics properties of a mechanics problem should be "
            "reported: ",
            warnings_string( mechanics_warnings ) );
        set_thermal_expansion( model );
        const auto isothermal_warnings =
            property_warnings( poromechanics_problem(), model );
        Exception::test( isothermal_warnings.size() == 1
                             && has_warning( isothermal_warnings,
                                 "thermal_expansion_coefficient ignored" ),
            "[Test] Thermal expansion of an isothermal problem should be "
            "reported: ",
            warnings_string( isothermal_warnings ) );
    }

    void test_ignored_materials_warning()
    {
        auto problem = mechanics_problem();
        geode::Material material;
        material.name = "rock";
        geode::PhysicalProblemBuilder{ problem }.add_material( material );
        const auto report = definition_report( problem );
        const auto warnings =
            report_issues( report, geode::SIMULATION_ISSUE_SEVERITY::warning );
        Exception::test( report.is_simulable() && warnings.size() == 1
                             && warnings.front()->subject == "Materials",
            "[Test] Materials of a mechanics problem should be reported: ",
            report.string() );
    }

    geode::SimulationReport region_report(
        const geode::PhysicalProblem& problem, const geode::BRep& model )
    {
        GenericChecker checker{ problem, model };
        checker.check_physical_problem_regions();
        return std::move( checker.report() );
    }

    geode::PhysicalProblem heat_source_problem( const geode::uuid& block_id )
    {
        auto problem = thermal_single_phase_problem();
        geode::PhysicalProblemBuilder builder{ problem };
        builder.add_heat_source( { "probe", std::nullopt, { { 0., 150. } } } );
        builder.add_heat_source(
            { "canister", block_id, { { 0., 1837. }, { 3.15e7, 1545. } } } );
        return problem;
    }

    void check_heat_sources( const geode::PhysicalProblem& problem,
        const geode::uuid& block_id,
        std::string_view context )
    {
        const auto& sources = problem.heat_sources();
        Exception::test(
            sources.size() == 2, "[Test] Wrong nb heat sources ", context );
        const auto& probe = nth_item( sources, 0 );
        Exception::test( probe.name == "probe" && !probe.block
                             && has_powers( probe, { { 0., 150. } } ),
            "[Test] Wrong point heat source ", context );
        const auto& canister = nth_item( sources, 1 );
        Exception::test(
            canister.name == "canister" && canister.block == block_id
                && has_powers( canister, { { 0., 1837. }, { 3.15e7, 1545. } } ),
            "[Test] Wrong Block heat source ", context );
    }

    void test_heat_source_serialization()
    {
        const geode::uuid block_id;
        const auto problem = heat_source_problem( block_id );
        check_no_issue( problem );
        const auto filename = absl::StrCat(
            "heat.", geode::PhysicalProblem::native_extension_static() );
        geode::save_physical_problem( problem, filename );
        const auto reloaded = geode::load_one(
            geode::load_physical_problem( filename ), filename );
        check_heat_sources( reloaded, block_id, "after reload" );
        check_heat_sources( reloaded.clone(), block_id, "in a clone" );
        Exception::test( nth_id( reloaded.heat_sources(), 0 )
                                 == nth_id( problem.heat_sources(), 0 )
                             && nth_id( reloaded.heat_sources(), 1 )
                                    == nth_id( problem.heat_sources(), 1 ),
            "[Test] Heat source ids should be saved" );
    }

    void check_scheduled_source( const geode::PhysicalProblem& problem,
        const geode::uuid& source_id,
        std::string_view context )
    {
        const auto& source = problem.source_term( source_id );
        Exception::test( source.well == "producer" && source.component == "oil"
                             && has_rates( source,
                                 { { 0., 10. }, { 30., 0. }, { 40., 5. } } ),
            "[Test] Wrong scheduled source term ", context );
    }

    void test_source_term_schedule_serialization()
    {
        auto problem = dead_oil_problem( geode::uuid{}, geode::uuid{} );
        const auto source_id =
            geode::PhysicalProblemBuilder{ problem }.add_source_term(
                { "producer", "oil",
                    { { 0., 10. }, { 30., 0. }, { 40., 5. } } } );
        const auto filename = absl::StrCat( "source_schedule.",
            geode::PhysicalProblem::native_extension_static() );
        geode::save_physical_problem( problem, filename );
        const auto reloaded = geode::load_one(
            geode::load_physical_problem( filename ), filename );
        check_scheduled_source( reloaded, source_id, "after reload" );
        check_scheduled_source( reloaded.clone(), source_id, "in a clone" );
    }

    geode::PhysicalProblem source_term_problem(
        std::vector< geode::RateStep > rates )
    {
        auto problem = thermal_single_phase_problem();
        geode::PhysicalProblemBuilder{ problem }.add_source_term(
            { "well", "water", std::move( rates ) } );
        return problem;
    }

    void check_broken_source_term(
        std::vector< geode::RateStep > rates, std::string_view keyword )
    {
        const auto report =
            definition_report( source_term_problem( std::move( rates ) ) );
        const auto* issue = find_issue(
            report, geode::SIMULATION_ISSUE_SEVERITY::error, keyword );
        Exception::test( issue != nullptr && report.nb_errors() == 1,
            "[Test] Source term: exactly one issue containing \"", keyword,
            "\" expected in: ", report.string() );
    }

    void test_source_term_checks()
    {
        check_no_issue( source_term_problem( { { 0., 10. } } ) );
        check_no_issue(
            source_term_problem( { { 0., 10. }, { 30., 0. }, { 40., 5. } } ) );
        // Before the start and after the end of the simulation
        check_no_issue( source_term_problem( { { -5., 1. }, { 1e30, 2. } } ) );

        constexpr auto FINITE = "times and rates must be finite";
        constexpr auto INCREASING = "times must be strictly increasing";
        check_broken_source_term( {}, "needs at least one rate" );
        check_broken_source_term( { { 0., 1. }, { 0., 2. } }, INCREASING );
        check_broken_source_term( { { 0., 1. }, { -1., 2. } }, INCREASING );
        check_broken_source_term(
            { { 0., 1. }, { std::numeric_limits< double >::infinity(), 2. } },
            FINITE );
        check_broken_source_term(
            { { 0., std::numeric_limits< double >::quiet_NaN() } }, FINITE );
        check_broken_source_term( { { 10., 1. } },
            "the first time must not be after the simulation start" );
    }

    // Items of each kind keep their id and their order when another one is
    // removed
    void test_item_ids()
    {
        auto problem = dead_oil_problem( geode::uuid{}, geode::uuid{} );
        geode::PhysicalProblemBuilder builder{ problem };
        const auto first_material = nth_id( problem.materials(), 0 );
        const auto second_material = nth_id( problem.materials(), 1 );
        auto third = nth_item( problem.materials(), 1 );
        third.name = "third";
        const auto third_material = builder.add_material( third );
        Exception::test(
            problem.material( third_material ).name == "third"
                && nth_id( problem.materials(), 2 ) == third_material,
            "[Test] add_material should return the id of the new material" );
        builder.remove_material( second_material );
        Exception::test(
            problem.materials().size() == 2
                && problem.material( first_material ).name == "top"
                && problem.material( third_material ).name == "third"
                && nth_id( problem.materials(), 1 ) == third_material,
            "[Test] Removing a material should keep the other ids" );
        auto renamed = problem.material( first_material );
        renamed.name = "renamed";
        builder.set_material( first_material, renamed );
        Exception::test(
            nth_id( problem.materials(), 0 ) == first_material
                && problem.material( first_material ).name == "renamed",
            "[Test] set_material should keep the position of the material" );
        Exception::test( throws_data_error( [&problem, &second_material] {
            geode_unused( problem.material( second_material ) );
        } ),
            "[Test] A removed material should not be found" );
        Exception::test( throws_data_error( [&builder, &second_material] {
            builder.set_material( second_material, geode::Material{} );
        } ),
            "[Test] set_material of an unknown id should throw" );
        Exception::test( throws_data_error( [&builder, &second_material] {
            builder.remove_material( second_material );
        } ),
            "[Test] remove_material of an unknown id should throw" );

        const auto first_condition = nth_id( problem.initial_conditions(), 0 );
        const auto second_condition = builder.add_initial_condition(
            std::make_shared< geode::UniformInitialCondition >(
                std::vector< geode::uuid >{ geode::uuid{} }, 2e7, 310.,
                std::vector< double >{ 1., 0., 0. } ) );
        const auto third_condition = builder.add_initial_condition(
            std::make_shared< geode::UniformInitialCondition >(
                std::vector< geode::uuid >{ geode::uuid{} }, 3e7, 320.,
                std::vector< double >{ 1., 0., 0. } ) );
        builder.remove_initial_condition( second_condition );
        const auto* third_uniform =
            dynamic_cast< const geode::UniformInitialCondition* >(
                &problem.initial_condition( third_condition ) );
        Exception::test(
            problem.initial_conditions().size() == 2
                && nth_id( problem.initial_conditions(), 0 ) == first_condition
                && nth_id( problem.initial_conditions(), 1 ) == third_condition
                && third_uniform != nullptr && third_uniform->pressure() == 3e7,
            "[Test] Removing an initial condition should keep the other ids" );
        Exception::test(
            problem.initial_conditions().at( third_condition ).get()
                == &problem.initial_condition( third_condition ),
            "[Test] initial_conditions should share the conditions" );
        Exception::test( throws_data_error( [&problem, &second_condition] {
            geode_unused( problem.initial_condition( second_condition ) );
        } ) && throws_data_error( [&builder, &second_condition] {
            builder.remove_initial_condition( second_condition );
        } ),
            "[Test] A removed initial condition should not be found" );

        const auto first_source = nth_id( problem.source_terms(), 0 );
        const auto second_source =
            builder.add_source_term( { "producer", "oil", { { 0., -5. } } } );
        const auto third_source =
            builder.add_source_term( { "producer", "gas", { { 0., -1. } } } );
        builder.remove_source_term( second_source );
        Exception::test(
            problem.source_terms().size() == 2
                && problem.source_term( first_source ).well == "injector"
                && problem.source_term( third_source ).component == "gas"
                && nth_id( problem.source_terms(), 1 ) == third_source,
            "[Test] Removing a source term should keep the other ids" );
        Exception::test( throws_data_error( [&problem, &second_source] {
            geode_unused( problem.source_term( second_source ) );
        } ) && throws_data_error( [&builder, &second_source] {
            builder.remove_source_term( second_source );
        } ),
            "[Test] A removed source term should not be found" );

        const auto first_heat = builder.add_heat_source(
            { "first", std::nullopt, { { 0., 1. } } } );
        const auto second_heat = builder.add_heat_source(
            { "second", std::nullopt, { { 0., 2. } } } );
        const auto third_heat = builder.add_heat_source(
            { "third", std::nullopt, { { 0., 3. } } } );
        builder.remove_heat_source( second_heat );
        Exception::test(
            problem.heat_sources().size() == 2
                && problem.heat_source( first_heat ).name == "first"
                && problem.heat_source( third_heat ).name == "third"
                && nth_id( problem.heat_sources(), 1 ) == third_heat,
            "[Test] Removing a heat source should keep the other ids" );
        Exception::test( throws_data_error( [&problem, &second_heat] {
            geode_unused( problem.heat_source( second_heat ) );
        } ) && throws_data_error( [&builder, &second_heat] {
            builder.remove_heat_source( second_heat );
        } ),
            "[Test] A removed heat source should not be found" );

        const auto filename = absl::StrCat(
            "item_ids.", geode::PhysicalProblem::native_extension_static() );
        geode::save_physical_problem( problem, filename );
        const auto reloaded = geode::load_one(
            geode::load_physical_problem( filename ), filename );
        const auto check_copy = [&first_material, &third_material,
                                    &third_condition, &third_source,
                                    &third_heat](
                                    const geode::PhysicalProblem& copy,
                                    std::string_view context ) {
            Exception::test(
                nth_id( copy.materials(), 0 ) == first_material
                    && nth_id( copy.materials(), 1 ) == third_material
                    && nth_id( copy.initial_conditions(), 1 ) == third_condition
                    && nth_id( copy.source_terms(), 1 ) == third_source
                    && nth_id( copy.heat_sources(), 1 ) == third_heat,
                "[Test] The ids and the order should be kept ", context );
        };
        check_copy( reloaded, "after reload" );
        check_copy( problem.clone(), "in a clone" );
    }

    template < typename Modifier >
    void check_broken_heat_source( Modifier modifier, std::string_view keyword )
    {
        auto problem = thermal_single_phase_problem();
        geode::HeatSource source{ "probe", std::nullopt, { { 0., 150. } } };
        geode::PhysicalProblemBuilder builder{ problem };
        modifier( problem, builder, source );
        builder.add_heat_source( source );
        const auto report = definition_report( problem );
        const auto* issue = find_issue(
            report, geode::SIMULATION_ISSUE_SEVERITY::error, keyword );
        Exception::test( issue != nullptr && report.nb_errors() == 1,
            "[Test] Heat source: exactly one issue containing \"", keyword,
            "\" expected in: ", report.string() );
    }

    void test_heat_source_checks()
    {
        auto valid = thermal_single_phase_problem();
        geode::PhysicalProblemBuilder{ valid }.add_heat_source(
            { "sink", std::nullopt, { { 0., -5. }, { 10., -1. } } } );
        check_no_issue( valid );

        check_broken_heat_source(
            []( auto& problem, auto&, auto& ) {
                problem = dead_oil_problem( geode::uuid{}, geode::uuid{} );
            },
            "heat sources require thermal parameters" );
        check_broken_heat_source(
            []( auto&, auto&, auto& source ) {
                source.name.clear();
            },
            "a heat source has no name" );
        check_broken_heat_source(
            []( auto&, auto& builder, auto& source ) {
                builder.add_heat_source( source );
            },
            "several heat sources are named probe" );
        check_broken_heat_source(
            []( auto&, auto&, auto& source ) {
                source.powers.clear();
            },
            "needs at least one power" );
        check_broken_heat_source(
            []( auto&, auto&, auto& source ) {
                source.powers = { { 1., 1. }, { 1., 2. } };
            },
            "times must be strictly increasing" );
        check_broken_heat_source(
            []( auto&, auto&, auto& source ) {
                source.powers = { { 0., 1. },
                    { std::numeric_limits< double >::infinity(), 2. } };
            },
            "times and powers must be finite" );
        check_broken_heat_source(
            []( auto&, auto&, auto& source ) {
                source.powers = { { 0.,
                    std::numeric_limits< double >::quiet_NaN() } };
            },
            "times and powers must be finite" );
    }

    void test_heat_source_block_region()
    {
        geode::BRep model;
        geode::BRepBuilder model_builder{ model };
        const auto& block_id = model_builder.add_block();
        const auto& surface_id = model_builder.add_surface();
        auto problem = heat_source_problem( block_id );
        Exception::test( region_report( problem, model ).is_simulable(),
            "[Test] Heat source in a Block should be valid: ",
            region_report( problem, model ).string() );
        auto source = nth_item( problem.heat_sources(), 1 );
        geode::PhysicalProblemBuilder builder{ problem };
        builder.remove_heat_source( nth_id( problem.heat_sources(), 1 ) );
        source.block = surface_id;
        builder.add_heat_source( source );
        const auto report = region_report( problem, model );
        const auto* issue =
            find_issue( report, geode::SIMULATION_ISSUE_SEVERITY::error,
                "is not a block of the model" );
        Exception::test(
            report.nb_errors() == 1 && issue != nullptr
                && issue->stage == geode::SIMULATION_CHECK_STAGE::regions,
            "[Test] Heat source in a Surface should be reported: ",
            report.string() );
    }

    void test_region_validation()
    {
        geode::BRep model;
        geode::BRepBuilder model_builder{ model };
        const auto& block_id = model_builder.add_block();
        const auto& collection_id = model_builder.add_block_collection();
        model_builder.add_block_in_block_collection(
            model.block( block_id ), model.block_collection( collection_id ) );

        auto problem = dead_oil_problem( model.id(), block_id );
        Exception::test( region_report( problem, model ).is_simulable(),
            "[Test] Block region should be valid" );
        geode::PhysicalProblemBuilder builder{ problem };
        auto material = nth_item( problem.materials(), 0 );
        material.regions = { collection_id };
        builder.set_material( nth_id( problem.materials(), 0 ), material );
        Exception::test( region_report( problem, model ).is_simulable(),
            "[Test] Collection region should be valid" );
        auto overlapping = nth_item( problem.materials(), 1 );
        overlapping.regions = { block_id };
        builder.set_material( nth_id( problem.materials(), 1 ), overlapping );
        const auto overlap_report = region_report( problem, model );
        const auto* overlap = find_issue( overlap_report,
            geode::SIMULATION_ISSUE_SEVERITY::error, "cover the same 1 block" );
        Exception::test(
            overlap_report.nb_errors() == 1 && overlap != nullptr
                && overlap->stage == geode::SIMULATION_CHECK_STAGE::regions
                && overlap->locations.size() == 1
                && overlap->locations.front().component.id == block_id,
            "[Test] Block covered by a collection and by another material "
            "should be reported: ",
            overlap_report.string() );

        // Without default material, the second Block has none
        const auto& other_block = model_builder.add_block();
        overlapping.regions = { collection_id };
        builder.set_material( nth_id( problem.materials(), 1 ), overlapping );
        const auto uncovered_report = region_report( problem, model );
        const auto* uncovered = find_issue( uncovered_report,
            geode::SIMULATION_ISSUE_SEVERITY::error,
            "1 block has no material" );
        Exception::test(
            uncovered != nullptr && !uncovered->fix.empty()
                && uncovered->locations.size() == 1
                && uncovered->locations.front().component.id == other_block,
            "[Test] Block without material should be reported: ",
            uncovered_report.string() );
        geode::BRepBuilder{ model }.remove_block( model.block( other_block ) );

        overlapping.regions.clear();
        builder.set_material( nth_id( problem.materials(), 1 ), overlapping );
        material.regions = { model_builder.add_surface() };
        builder.set_material( nth_id( problem.materials(), 0 ), material );
        Exception::test( region_report( problem, model ).nb_errors() == 1,
            "[Test] Surface region should be reported" );
        material.regions = { geode::uuid{} };
        builder.set_material( nth_id( problem.materials(), 0 ), material );
        Exception::test( region_report( problem, model ).nb_errors() == 1,
            "[Test] Unknown region should be reported" );
        builder.set_model_id( geode::uuid{} );
        Exception::test( region_report( problem, model ).nb_errors() == 2,
            "[Test] Wrong model id should be reported" );
    }

    class UnregisteredFluid final : public geode::FluidModel
    {
    public:
        [[nodiscard]] std::string_view type_name() const final
        {
            return "UnregisteredFluid";
        }
    };

    void test_unregistered_type()
    {
        auto problem = dead_oil_problem( geode::uuid{}, geode::uuid{} );
        auto flow = std::make_shared< geode::MultiphaseFlow >();
        flow->set_fluid( std::make_shared< UnregisteredFluid >() );
        geode::PhysicalProblemBuilder{ problem }.set_flow( flow );
        const auto filename = absl::StrCat( "unregistered.",
            geode::PhysicalProblem::native_extension_static() );
        bool has_thrown{ false };
        try
        {
            geode::save_physical_problem( problem, filename );
        }
        catch( const geode::OpenGeodeException& )
        {
            has_thrown = true;
        }
        Exception::test(
            has_thrown, "[Test] Saving an unregistered type should throw" );
        Exception::test( !std::filesystem::exists( filename ),
            "[Test] No partial file should remain" );
    }
} // namespace

int main()
{
    try
    {
        geode::OpenGeodeGeosciencesSimulationLibrary::initialize();
        geode::OpenGeodeModelLibrary::initialize();
        test_dead_oil_roundtrip();
        test_shared_accessors();
        test_thermal_single_phase_roundtrip();
        test_co2_brine_roundtrip();
        test_phase_component();
        test_fluid_validation();
        test_material_validation();
        test_condition_and_schedule_validation();
        test_region_validation();
        test_solid_mechanics();
        test_stress_sign_warning();
        test_mechanics_properties_validation();
        test_ignored_materials_warning();
        test_poromechanics();
        test_poromechanics_properties_validation();
        test_ignored_coupling_properties_warning();
        test_unregistered_type();
        test_heat_source_serialization();
        test_source_term_schedule_serialization();
        test_source_term_checks();
        test_item_ids();
        test_heat_source_checks();
        test_heat_source_block_region();

        geode::Logger::info( "TEST SUCCESS" );
        return 0;
    }
    catch( ... )
    {
        return geode::geode_lippincott();
    }
}
