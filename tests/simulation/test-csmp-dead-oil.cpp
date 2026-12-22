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

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <absl/strings/str_cat.h>

#include <geode/basic/logger.hpp>

#include <geode/geosciences/simulation/builder/physical_problem_builder.hpp>
#include <geode/geosciences/simulation/common.hpp>
#include <geode/geosciences/simulation/core/flow_model.hpp>
#include <geode/geosciences/simulation/core/fluid.hpp>
#include <geode/geosciences/simulation/core/physical_problem.hpp>
#include <geode/geosciences/simulation/helpers/detail/csmp_dead_oil.hpp>
#include <geode/geosciences/simulation/helpers/detail/csmp_options.hpp>
#include <geode/geosciences/simulation/helpers/detail/linear_table.hpp>

namespace
{
    using Exception = geode::OpenGeodeGeosciencesSimulationException;

    constexpr double OIL_MOLAR_WEIGHT{ 0.2 };
    constexpr double WATER_MOLAR_WEIGHT{ 0.018 };
    constexpr double OIL_SURFACE_DENSITY{ 800. };
    constexpr double WATER_SURFACE_DENSITY{ 1000. };
    constexpr double WATER_REFERENCE_PRESSURE{ 1e7 };
    constexpr double WATER_FORMATION_VOLUME_FACTOR{ 1.02 };
    constexpr double WATER_VISCOSITY{ 5e-4 };
    constexpr double INITIAL_PRESSURE{ 1e7 };
    constexpr double TOLERANCE{ 1e-12 };

    void check_value( double value, double expected, std::string_view what )
    {
        Exception::test(
            std::fabs( value - expected )
                <= TOLERANCE * std::max( 1., std::fabs( expected ) ),
            "[Test] Wrong ", what, ": ", value, " instead of ", expected );
    }

    geode::HydrocarbonPvtTable oil_table()
    {
        return { geode::PHASE::oil, { 1e6, 2e7 }, { 1.2, 1.1 },
            { 2e-3, 1e-3 } };
    }

    // Oil then water, constant oil properties without oil table slope
    std::shared_ptr< geode::DeadOilFluid > oil_water_fluid(
        geode::HydrocarbonPvtTable oil_pvt, double water_compressibility )
    {
        return std::make_shared< geode::DeadOilFluid >(
            std::vector< geode::PHASE >{
                geode::PHASE::oil, geode::PHASE::water },
            std::vector< geode::FluidComponent >{
                { "oil", OIL_MOLAR_WEIGHT }, { "water", WATER_MOLAR_WEIGHT } },
            std::vector< double >{ OIL_SURFACE_DENSITY, WATER_SURFACE_DENSITY },
            std::vector< geode::HydrocarbonPvtTable >{ std::move( oil_pvt ) },
            geode::WaterPvt{ WATER_REFERENCE_PRESSURE,
                WATER_FORMATION_VOLUME_FACTOR, water_compressibility,
                WATER_VISCOSITY } );
    }

    void test_dead_oil_properties()
    {
        constexpr double WATER_COMPRESSIBILITY{ 4e-10 };
        const auto fluid =
            oil_water_fluid( oil_table(), WATER_COMPRESSIBILITY );
        const geode::detail::DeadOilPvt pvt{ *fluid,
            geode::COMPOSITION_BASIS::mass };
        constexpr double PRESSURE{ 1.05e7 };
        const auto oil_slope = ( 1.1 - 1.2 ) / ( 2e7 - 1e6 );
        const auto oil_factor = 1.2 + oil_slope * ( PRESSURE - 1e6 );
        check_value( pvt.formation_volume_factor( 0, PRESSURE ), oil_factor,
            "oil formation volume factor" );
        check_value( pvt.compressibility( 0, PRESSURE ),
            -oil_slope / oil_factor, "oil compressibility" );
        check_value( pvt.viscosity( 0, PRESSURE ),
            2e-3 + ( 1e-3 - 2e-3 ) / ( 2e7 - 1e6 ) * ( PRESSURE - 1e6 ),
            "oil viscosity" );
        check_value( pvt.density( 0, PRESSURE ),
            OIL_SURFACE_DENSITY / oil_factor, "oil density" );
        check_value( pvt.formation_volume_factor( 0, 1e5 ), 1.2,
            "oil formation volume factor below the table" );
        check_value( pvt.compressibility( 0, 3e7 ), 0.,
            "oil compressibility above the table" );
        const auto water_factor =
            WATER_FORMATION_VOLUME_FACTOR
            * std::exp( -WATER_COMPRESSIBILITY
                        * ( PRESSURE - WATER_REFERENCE_PRESSURE ) );
        check_value( pvt.formation_volume_factor( 1, PRESSURE ), water_factor,
            "water formation volume factor" );
        check_value( pvt.compressibility( 1, PRESSURE ), WATER_COMPRESSIBILITY,
            "water compressibility" );
        check_value(
            pvt.viscosity( 1, PRESSURE ), WATER_VISCOSITY, "water viscosity" );
    }

    void test_pvt_outliving_fluid()
    {
        auto fluid = oil_water_fluid( oil_table(), 4e-10 );
        const geode::detail::DeadOilPvt pvt{ *fluid,
            geode::COMPOSITION_BASIS::mass };
        const auto factor = pvt.formation_volume_factor( 0, INITIAL_PRESSURE );
        const auto viscosity = pvt.viscosity( 0, INITIAL_PRESSURE );
        fluid.reset();
        check_value( pvt.formation_volume_factor( 0, INITIAL_PRESSURE ), factor,
            "oil formation volume factor without the fluid" );
        check_value( pvt.viscosity( 0, INITIAL_PRESSURE ), viscosity,
            "oil viscosity without the fluid" );
    }

    void check_saturations(
        geode::COMPOSITION_BASIS basis, double oil_weight, double water_weight )
    {
        const auto fluid = oil_water_fluid( oil_table(), 4e-10 );
        const geode::detail::DeadOilPvt pvt{ *fluid, basis };
        const std::vector< double > composition{ 0.3, 0.7 };
        const auto oil_volume =
            0.3 * oil_weight / pvt.density( 0, INITIAL_PRESSURE );
        const auto water_volume =
            0.7 * water_weight / pvt.density( 1, INITIAL_PRESSURE );
        const auto saturations =
            pvt.saturations( composition, INITIAL_PRESSURE );
        check_value( saturations[0], oil_volume / ( oil_volume + water_volume ),
            "oil saturation" );
        check_value( saturations[0] + saturations[1], 1., "saturation sum" );
    }

    void test_saturations_from_composition()
    {
        check_saturations( geode::COMPOSITION_BASIS::mass, 1., 1. );
        check_saturations( geode::COMPOSITION_BASIS::mole, OIL_MOLAR_WEIGHT,
            WATER_MOLAR_WEIGHT );
    }

    void check_wetting_phase( const std::vector< geode::PHASE >& phases,
        geode::PHASE expected,
        std::string_view name )
    {
        Exception::test(
            geode::detail::geos_wetting_phase( phases ) == expected,
            "[Test] Wrong GEOS wetting phase of the ", name, " fluid" );
    }

    void test_geos_wetting_phase()
    {
        check_wetting_phase( { geode::PHASE::oil, geode::PHASE::water },
            geode::PHASE::water, "oil-water" );
        check_wetting_phase( { geode::PHASE::water, geode::PHASE::oil },
            geode::PHASE::water, "water-oil" );
        check_wetting_phase( { geode::PHASE::gas, geode::PHASE::water },
            geode::PHASE::water, "gas-water" );
        check_wetting_phase( { geode::PHASE::oil, geode::PHASE::gas },
            geode::PHASE::oil, "oil-gas" );
        check_wetting_phase( { geode::PHASE::gas, geode::PHASE::oil },
            geode::PHASE::oil, "gas-oil" );
    }

    void check_table_value( double coordinate,
        double expected_value,
        double expected_derivative,
        std::string_view where )
    {
        static const std::vector< double > coordinates{ 1., 2., 4. };
        static const std::vector< double > values{ 10., 20., 0. };
        const auto result = geode::detail::linear_table_value(
            coordinates, values, coordinate );
        check_value( result.value, expected_value,
            absl::StrCat( "table value ", where ) );
        check_value( result.derivative, expected_derivative,
            absl::StrCat( "table derivative ", where ) );
    }

    void test_linear_table_value()
    {
        check_table_value( 0.5, 10., 0., "below the table" );
        check_table_value( 1., 10., 0., "on the first coordinate" );
        check_table_value( 1.5, 15., 10., "in the first interval" );
        check_table_value( 2., 20., -10., "on an inner coordinate" );
        check_table_value( 3., 10., -10., "in the last interval" );
        check_table_value( 4., 0., 0., "on the last coordinate" );
        check_table_value( 5., 0., 0., "above the table" );
    }

    geode::detail::CsmpOptionsReport read_options(
        const std::vector< std::pair< std::string, std::string > >& options )
    {
        geode::PhysicalProblem problem;
        geode::PhysicalProblemBuilder builder{ problem };
        for( const auto& [key, value] : options )
        {
            builder.set_solver_option( "csmp", key, value );
        }
        return geode::detail::read_csmp_options( problem );
    }

    void check_default_options(
        const geode::detail::CsmpOptions& options, std::string_view name )
    {
        const geode::detail::CsmpOptions defaults;
        check_value( options.time_step_growth_factor,
            defaults.time_step_growth_factor,
            absl::StrCat( "time step growth factor ", name ) );
        Exception::test( options.coupling == defaults.coupling,
            "[Test] Wrong coupling ", name );
        check_value( options.coupling_tolerance, defaults.coupling_tolerance,
            absl::StrCat( "coupling tolerance ", name ) );
        Exception::test(
            options.coupling_max_iterations == defaults.coupling_max_iterations,
            "[Test] Wrong coupling max iterations ", name );
        check_value( options.transport_cfl, defaults.transport_cfl,
            absl::StrCat( "transport CFL ", name ) );
    }

    void test_default_options()
    {
        const auto report = read_options( {} );
        Exception::test( report.errors.empty(),
            "[Test] No CSMP solver option should give no error" );
        check_default_options( report.options, "without options" );
        const geode::detail::CsmpOptions defaults;
        check_value( defaults.time_step_growth_factor, 2.,
            "default time step growth factor" );
        Exception::test(
            defaults.coupling == geode::detail::CSMP_COUPLING::monolithic,
            "[Test] Default coupling should be monolithic" );
        check_value(
            defaults.coupling_tolerance, 1e-8, "default coupling tolerance" );
        Exception::test( defaults.coupling_max_iterations == 100,
            "[Test] Default coupling max iterations should be 100" );
        check_value( defaults.transport_cfl, 0.5, "default transport CFL" );

        geode::PhysicalProblem problem;
        geode::PhysicalProblemBuilder{ problem }.set_solver_option(
            "geos", "coupling", "unknown" );
        const auto other_simulator =
            geode::detail::read_csmp_options( problem );
        Exception::test( other_simulator.errors.empty(),
            "[Test] Options of another simulator should be ignored" );
        check_default_options(
            other_simulator.options, "with options of another simulator" );
    }

    void test_read_options()
    {
        const auto report = read_options( { { "time_step/growth_factor",
                                                "1.5" },
            { "coupling", "fixed_stress" }, { "coupling/tolerance", "1e-6" },
            { "coupling/max_iterations", "20" }, { "transport/cfl", "0.3" } } );
        Exception::test( report.errors.empty(),
            "[Test] Valid CSMP solver options should give no error" );
        check_value( report.options.time_step_growth_factor, 1.5,
            "read time step growth factor" );
        Exception::test( report.options.coupling
                             == geode::detail::CSMP_COUPLING::fixed_stress,
            "[Test] Coupling should be read as fixed_stress" );
        check_value( report.options.coupling_tolerance, 1e-6,
            "read coupling tolerance" );
        Exception::test( report.options.coupling_max_iterations == 20,
            "[Test] Coupling max iterations should be read as 20" );
        check_value( report.options.transport_cfl, 0.3, "read transport CFL" );

        const auto monolithic = read_options( { { "coupling", "monolithic" },
            { "time_step/growth_factor", "1" }, { "transport/cfl", "1" } } );
        Exception::test( monolithic.errors.empty(),
            "[Test] Monolithic coupling and bound values should give no "
            "error" );
        Exception::test( monolithic.options.coupling
                             == geode::detail::CSMP_COUPLING::monolithic,
            "[Test] Coupling should be read as monolithic" );
        check_value( monolithic.options.time_step_growth_factor, 1.,
            "time step growth factor of 1" );
        check_value(
            monolithic.options.transport_cfl, 1., "transport CFL of 1" );
    }

    void check_option_error( std::string_view key,
        std::string_view value,
        std::string_view expected_error )
    {
        const auto report =
            read_options( { { std::string{ key }, std::string{ value } } } );
        Exception::test( report.errors.size() == 1,
            "[Test] CSMP solver option \"", key, "\" = \"", value,
            "\" should give one error, not ", report.errors.size() );
        Exception::test( report.errors.front() == expected_error,
            "[Test] Wrong error for CSMP solver option \"", key, "\" = \"",
            value, "\": ", report.errors.front() );
        check_default_options(
            report.options, absl::StrCat( "after a bad ", key ) );
    }

    void test_option_errors()
    {
        check_option_error( "time_step/growth_factor", "0.5",
            "CSMP solver option \"time_step/growth_factor\" is \"0.5\": "
            "expected a number >= 1" );
        check_option_error( "time_step/growth_factor", "fast",
            "CSMP solver option \"time_step/growth_factor\" is \"fast\": "
            "expected a number >= 1" );
        check_option_error( "coupling", "sequential",
            "CSMP solver option \"coupling\" is \"sequential\": expected "
            "monolithic or fixed_stress" );
        check_option_error( "coupling/tolerance", "-1e-6",
            "CSMP solver option \"coupling/tolerance\" is \"-1e-6\": expected "
            "a positive number" );
        check_option_error( "coupling/tolerance", "inf",
            "CSMP solver option \"coupling/tolerance\" is \"inf\": expected "
            "a positive number" );
        check_option_error( "coupling/max_iterations", "0",
            "CSMP solver option \"coupling/max_iterations\" is \"0\": expected "
            "a positive integer" );
        check_option_error( "coupling/max_iterations", "2.5",
            "CSMP solver option \"coupling/max_iterations\" is \"2.5\": "
            "expected a positive integer" );
        check_option_error( "transport/cfl", "2",
            "CSMP solver option \"transport/cfl\" is \"2\": expected a number "
            "in ]0, 1]" );
        check_option_error( "transport/cfl", "0",
            "CSMP solver option \"transport/cfl\" is \"0\": expected a number "
            "in ]0, 1]" );
        check_option_error( "time_step/max", "10",
            "Unknown CSMP solver option \"time_step/max\"" );
    }

    void test_several_option_errors()
    {
        const auto report = read_options( { { "coupling", "sequential" },
            { "unknown", "1" }, { "transport/cfl", "0.3" } } );
        Exception::test( report.errors.size() == 2,
            "[Test] Two bad CSMP solver options should give two errors, not ",
            report.errors.size() );
        check_value( report.options.transport_cfl, 0.3,
            "transport CFL read next to bad options" );
    }
} // namespace

int main()
{
    try
    {
        geode::OpenGeodeGeosciencesSimulationLibrary::initialize();
        test_dead_oil_properties();
        test_pvt_outliving_fluid();
        test_saturations_from_composition();
        test_geos_wetting_phase();
        test_linear_table_value();
        test_default_options();
        test_read_options();
        test_option_errors();
        test_several_option_errors();

        geode::Logger::info( "TEST SUCCESS" );
        return 0;
    }
    catch( ... )
    {
        return geode::geode_lippincott();
    }
}
