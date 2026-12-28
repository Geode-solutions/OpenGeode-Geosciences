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
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <absl/strings/match.h>
#include <absl/strings/str_cat.h>

#include <geode/basic/logger.hpp>
#include <geode/basic/variable_attribute.hpp>

#include <geode/mesh/builder/polyhedral_solid_builder.hpp>
#include <geode/mesh/core/polyhedral_solid.hpp>

#include <geode/geosciences/explicit/common.hpp>
#include <geode/geosciences/explicit/representation/core/structural_model.hpp>
#include <geode/geosciences/simulation/core/saturation_functions.hpp>
#include <geode/geosciences/simulation/core/solid_mechanics.hpp>
#include <geode/geosciences/simulation/core/source_term.hpp>
#include <geode/geosciences/simulation/core/thermal_parameters.hpp>
#include <geode/geosciences/simulation/helpers/csmp_simulator.hpp>
#include <geode/geosciences/simulation/helpers/simulation_catalog.hpp>
#include <geode/geosciences/simulation/helpers/simulation_report.hpp>
#include <geode/geosciences/simulation/helpers/simulator.hpp>

#include "csmp_test_helpers.hpp"

namespace
{
    using Exception = geode::OpenGeodeGeosciencesSimulationException;
    using Parameters = std::vector< geode::ParameterDescription >;
    using Vector = std::array< double, 3 >;
    using SurfaceValues =
        std::vector< std::pair< std::vector< geode::uuid >, Vector > >;
    using geode::PHYSICAL_PROPERTY_NAME;
    using geode::test::add_block_property;
    using geode::test::add_rollers;
    using geode::test::add_surface_property;
    using geode::test::face;
    using geode::test::FREE;

    constexpr double WEST_PRESSURE{ 2e7 };
    constexpr double EAST_PRESSURE{ 1e7 };
    constexpr double PERMEABILITY{ 1e-13 };
    constexpr double BULK_MODULUS{ 1e10 };
    constexpr double SHEAR_MODULUS{ 6e9 };
    constexpr double DENSITY{ 2500. };
    constexpr double GRAVITY{ 9.81 };
    constexpr double PRESSURE{ 1e6 };
    constexpr double BIOT{ 0.8 };
    constexpr double POROSITY{ 0.2 };
    constexpr double FLUID_COMPRESSIBILITY{ 4.4e-10 };
    constexpr double INITIAL_PRESSURE{ 1e7 };

    geode::SimulationReport csmp_check(
        const geode::BRep& model, const geode::PhysicalProblem& problem )
    {
        return geode::BRepCsmpSimulator{}.check( model, problem );
    }

    void check_simulable( const geode::BRep& model,
        const geode::PhysicalProblem& problem,
        std::string_view what )
    {
        const auto report = csmp_check( model, problem );
        Exception::test( report.is_simulable(), "[Test] ", what,
            " should be simulable: ", report.string() );
    }

    // Same message fragment as the one of the error of an openCSMP run
    void check_refused( const geode::BRep& model,
        const geode::PhysicalProblem& problem,
        std::string_view fragment )
    {
        const auto report = csmp_check( model, problem );
        Exception::test( !report.is_simulable(), "[Test] Problem with \"",
            fragment, "\" should not be simulable" );
        Exception::test( absl::StrContains( report.string(), fragment ),
            "[Test] Report does not mention \"", fragment,
            "\": ", report.string() );
    }

    const geode::ParameterDescription* search_parameter(
        const Parameters& parameters, std::string_view name )
    {
        for( const auto& parameter : parameters )
        {
            if( parameter.name == name )
            {
                return &parameter;
            }
            for( const auto& option : parameter.options )
            {
                if( const auto* nested =
                        search_parameter( option.parameters, name ) )
                {
                    return nested;
                }
            }
        }
        return nullptr;
    }

    // Single phase flow

    void add_cube_boundary_pressures( geode::BRep& model )
    {
        geode::test::add_boundary_pressures(
            model, { { face( model, 0, false ), WEST_PRESSURE },
                       { face( model, 0, true ), EAST_PRESSURE } } );
    }

    geode::BRep flow_model()
    {
        auto model = geode::test::box_model( { 2, 1, 1 }, { 1., 1., 1. }, 2 );
        add_cube_boundary_pressures( model );
        return model;
    }

    // Incompressible flow without gravity between two faces at fixed pressure
    geode::PhysicalProblem incompressible_problem()
    {
        geode::PhysicalProblem problem;
        geode::PhysicalProblemBuilder builder{ problem };
        builder.set_flow( geode::test::water_flow( 0. ) );
        geode::Material rock;
        rock.name = "rock";
        rock.porosity = 0.2;
        rock.permeability =
            std::array< double, 3 >{ PERMEABILITY, PERMEABILITY, PERMEABILITY };
        builder.add_material( rock );
        builder.add_initial_condition(
            std::make_shared< geode::UniformInitialCondition >(
                std::vector< geode::uuid >{}, 1.5e7 ) );
        builder.set_schedule( { 0., 100., 100., std::nullopt } );
        builder.set_gravity( geode::Vector3D{ { 0., 0., 0. } } );
        return problem;
    }

    void test_supported_simulations()
    {
        const geode::BRepCsmpSimulator simulator;
        const auto supported = simulator.supported_simulations();
        const std::vector< geode::SIMULATION > expected{
            geode::SIMULATION::single_phase_flow,
            geode::SIMULATION::solid_mechanics, geode::SIMULATION::poromechanics
        };
        Exception::test( std::vector< geode::SIMULATION >(
                             supported.begin(), supported.end() )
                             == expected,
            "[Test] Wrong CSMP supported simulations" );
        Exception::test(
            geode::StructuralModelCsmpSimulator{}.supported_simulations().size()
                == expected.size(),
            "[Test] Wrong CSMP StructuralModel supported simulations" );
    }

    void check_solver_option( const Parameters& parameters,
        std::string_view name,
        const geode::ParameterValue& default_value )
    {
        const auto* parameter = search_parameter( parameters, name );
        Exception::test(
            parameter != nullptr, "[Test] Missing CSMP parameter ", name );
        Exception::test(
            parameter->group == geode::PARAMETER_GROUP::simulator_parameters
                && parameter->target == geode::PARAMETER_TARGET::problem
                && parameter->default_value == default_value
                && !parameter->description.empty(),
            "[Test] Wrong CSMP parameter ", name );
    }

    void test_parameters()
    {
        const geode::BRepCsmpSimulator simulator;
        // Must not throw for any simulation, supported or not
        for( const auto& simulation : geode::simulations() )
        {
            const auto parameters = simulator.parameters( simulation );
            for( const auto& parameter : parameters )
            {
                Exception::test(
                    parameter.item != geode::PARAMETER_ITEM::source_term,
                    "[Test] CSMP parameters of ",
                    geode::simulation_name( simulation.type ),
                    " should not have the source term parameter ",
                    parameter.name );
            }
            check_solver_option( parameters, "time_step/growth_factor",
                geode::ParameterValue{ 2. } );
            const auto* growth =
                search_parameter( parameters, "time_step/growth_factor" );
            Exception::test( growth->minimum && growth->minimum->value == 1.
                                 && growth->minimum->inclusive,
                "[Test] Wrong growth factor range" );
            // Read by CSMP whenever flow and mechanics are coupled
            const auto coupled = simulation.flow != geode::SIMULATION_FLOW::none
                                 && simulation.mechanics;
            Exception::test(
                ( search_parameter( parameters, "coupling" ) != nullptr )
                    == coupled,
                "[Test] coupling should only be a parameter of coupled flow "
                "and mechanics: ",
                geode::simulation_name( simulation.type ) );
        }
        const auto single_phase_flow = geode::simulation_description(
            geode::SIMULATION::single_phase_flow );
        const auto defaults =
            simulator.geode::BRepSimulator::parameters( single_phase_flow );
        Exception::test( search_parameter( defaults, "source_well" ) != nullptr,
            "[Test] Default single_phase_flow parameters should have the "
            "source terms" );
        const auto single_phase = simulator.parameters( single_phase_flow );
        Exception::test(
            search_parameter( single_phase, "porosity" ) != nullptr
                || search_parameter( single_phase, "material_porosity" )
                       != nullptr,
            "[Test] CSMP single_phase_flow parameters should keep the default "
            "ones" );
        Exception::test(
            search_parameter( single_phase, "source_well" ) == nullptr
                && search_parameter( single_phase, "source_rates" ) == nullptr,
            "[Test] CSMP single_phase_flow parameters should not have the "
            "source terms" );
        const auto poromechanics = simulator.parameters(
            geode::simulation_description( geode::SIMULATION::poromechanics ) );
        check_solver_option(
            poromechanics, "coupling", geode::ParameterValue{ "monolithic" } );
        const auto* coupling = search_parameter( poromechanics, "coupling" );
        Exception::test( coupling->options.size() == 2
                             && coupling->options[0].value
                                    == geode::ParameterValue{ "monolithic" }
                             && coupling->options[1].value
                                    == geode::ParameterValue{ "fixed_stress" },
            "[Test] Wrong CSMP coupling options" );
        check_solver_option( poromechanics, "coupling/tolerance",
            geode::ParameterValue{ 1e-8 } );
        check_solver_option( poromechanics, "coupling/max_iterations",
            geode::ParameterValue{ std::int64_t{ 100 } } );
        Exception::test(
            search_parameter( poromechanics, "coupling/max_iterations" )
                    ->value_type
                == geode::PARAMETER_VALUE_TYPE::integer,
            "[Test] coupling/max_iterations should be an integer" );
    }

    void test_check()
    {
        const auto model = flow_model();
        const auto problem = incompressible_problem();
        const auto report = csmp_check( model, problem );
        Exception::test( report.is_simulable() && report.simulator() == "CSMP",
            "[Test] Problem should be simulable by CSMP: ", report.string() );
    }

    void test_structural_model_check()
    {
        const geode::StructuralModel model{ flow_model() };
        const auto problem = incompressible_problem();
        const geode::StructuralModelCsmpSimulator simulator;
        const auto report = simulator.check( model, problem );
        Exception::test( report.is_simulable() && report.simulator() == "CSMP",
            "[Test] StructuralModel problem should be simulable: ",
            report.string() );
        auto refused = incompressible_problem();
        geode::PhysicalProblemBuilder{ refused }.set_thermal(
            geode::ThermalParameters{ 300. } );
        Exception::test( !simulator.check( model, refused ).is_simulable(),
            "[Test] StructuralModel thermal problem should be refused" );
    }

    // Derived as a library running openCSMP derives from it
    class DerivedBRepCsmpSimulator : public geode::BRepCsmpSimulator
    {
    };

    class DerivedStructuralModelCsmpSimulator
        : public geode::StructuralModelCsmpSimulator
    {
    };

    template < typename Model >
    void check_derived_simulator( const geode::Simulator< Model >& simulator,
        const Model& model,
        std::string_view what )
    {
        Exception::test( simulator.supported_simulations().size() == 3,
            "[Test] Wrong supported simulations of the derived ", what,
            " simulator" );
        const auto report = simulator.check( model, incompressible_problem() );
        Exception::test( report.is_simulable() && report.simulator() == "CSMP",
            "[Test] Problem should be simulable by the derived ", what,
            " simulator: ", report.string() );
    }

    void test_derived_simulators()
    {
        const DerivedBRepCsmpSimulator brep_simulator;
        check_derived_simulator< geode::BRep >(
            brep_simulator, flow_model(), "BRep" );
        const DerivedStructuralModelCsmpSimulator structural_model_simulator;
        check_derived_simulator< geode::StructuralModel >(
            structural_model_simulator, geode::StructuralModel{ flow_model() },
            "StructuralModel" );
    }

    void test_refused_source_term()
    {
        const auto model = flow_model();
        auto problem = incompressible_problem();
        geode::PhysicalProblemBuilder{ problem }.add_source_term(
            { "injector", "water", { geode::RateStep{ 0., 1. } } } );
        check_refused( model, problem, "Source terms" );
    }

    void test_invalid_problem()
    {
        const auto model = flow_model();
        auto problem = incompressible_problem();
        geode::PhysicalProblemBuilder builder{ problem };
        builder.set_thermal( geode::ThermalParameters{ 300. } );
        builder.add_source_term(
            { "injector", "water", { geode::RateStep{ 0., 1. } } } );
        check_refused( model, problem, "Thermal" );
        check_refused( model, problem, "Source terms" );
        const auto report = csmp_check( model, problem );
        const auto unsupported =
            report.issues( geode::SIMULATION_CHECK_STAGE::simulator );
        Exception::test( report.simulator() == "CSMP" && unsupported.size() == 3
                             && absl::StrContains( report.string(),
                                 "thermal_single_phase_flow is not supported "
                                 "by CSMP yet, only single_phase_flow, "
                                 "solid_mechanics, poromechanics are" ),
            "[Test] The CSMP simulator check should report the thermal "
            "parameters, the source terms and the unsupported simulation: ",
            report.string() );
    }

    geode::PhysicalProblem compressible_problem()
    {
        auto problem = incompressible_problem();
        geode::PhysicalProblemBuilder builder{ problem };
        builder.set_flow( geode::test::water_flow( 1e-9 ) );
        builder.set_schedule( { 0., 100., 0.1, 5. } );
        return problem;
    }

    void test_invalid_solver_options()
    {
        const auto model = flow_model();
        auto valid = compressible_problem();
        geode::PhysicalProblemBuilder{ valid }.set_solver_option(
            "csmp", "time_step/growth_factor", "1" );
        check_simulable( model, valid, "Constant time step" );

        auto small_growth = compressible_problem();
        geode::PhysicalProblemBuilder{ small_growth }.set_solver_option(
            "csmp", "time_step/growth_factor", "0.5" );
        check_refused( model, small_growth, "growth_factor" );

        auto unknown = compressible_problem();
        geode::PhysicalProblemBuilder unknown_builder{ unknown };
        unknown_builder.set_solver_option(
            "csmp", "time_step/growth_factor", "0.5" );
        unknown_builder.set_solver_option( "csmp", "time_step/growth", "2" );
        check_refused( model, unknown, "Unknown CSMP solver" );
    }

    // Two by two by two cells, the west and east faces being Surfaces made
    // of the cell faces, of two triangles per cell face, or of one hexagon
    // per pair of cell faces
    enum struct GRID_FACES : std::uint8_t
    {
        quadrangles,
        triangles,
        hexagons
    };

    geode::BRep grid_cube_model( GRID_FACES faces )
    {
        geode::BRep model;
        geode::BRepBuilder builder{ model };
        const auto& block =
            model.block( builder.add_block( geode::MeshFactory::default_impl(
                geode::RegularGrid3D::type_name_static() ) ) );
        builder.block_mesh_builder< geode::RegularGrid3D >( block )
            ->initialize_grid( geode::Point3D{ { 0, 0, 0 } }, { 2, 2, 2 }, 1. );
        const auto& grid = block.mesh< geode::RegularGrid3D >();
        static_cast< void >(
            builder.create_unique_vertices( grid.nb_vertices() ) );
        for( const auto vertex : geode::Range{ grid.nb_vertices() } )
        {
            builder.set_unique_vertex(
                { block.component_id(), vertex }, vertex );
        }
        for( const geode::index_t x_index : { 0, 2 } )
        {
            const auto& surface = model.surface(
                builder.add_surface( geode::MeshFactory::default_impl(
                    geode::PolygonalSurface3D::type_name_static() ) ) );
            auto surface_builder =
                builder.surface_mesh_builder< geode::PolygonalSurface3D >(
                    surface );
            std::array< std::array< geode::index_t, 3 >, 3 > rows;
            for( const auto y_index : geode::Range{ 3 } )
            {
                for( const auto z_index : geode::Range{ 3 } )
                {
                    const auto vertex =
                        grid.vertex_index( { x_index, y_index, z_index } );
                    const auto surface_vertex =
                        surface_builder->create_point( grid.point( vertex ) );
                    builder.set_unique_vertex(
                        { surface.component_id(), surface_vertex }, vertex );
                    rows[y_index][z_index] = surface_vertex;
                }
            }
            for( const auto y_index : geode::Range{ 2 } )
            {
                if( faces == GRID_FACES::hexagons )
                {
                    surface_builder->create_polygon(
                        { rows[y_index][0], rows[y_index + 1][0],
                            rows[y_index + 1][1], rows[y_index + 1][2],
                            rows[y_index][2], rows[y_index][1] } );
                    continue;
                }
                for( const auto z_index : geode::Range{ 2 } )
                {
                    if( faces == GRID_FACES::triangles )
                    {
                        surface_builder->create_polygon(
                            { rows[y_index][z_index],
                                rows[y_index + 1][z_index],
                                rows[y_index + 1][z_index + 1] } );
                        surface_builder->create_polygon(
                            { rows[y_index][z_index],
                                rows[y_index + 1][z_index + 1],
                                rows[y_index][z_index + 1] } );
                        continue;
                    }
                    surface_builder->create_polygon(
                        { rows[y_index][z_index], rows[y_index + 1][z_index],
                            rows[y_index + 1][z_index + 1],
                            rows[y_index][z_index + 1] } );
                }
            }
            builder.add_surface_block_boundary_relationship( surface, block );
        }
        add_cube_boundary_pressures( model );
        return model;
    }

    // Boundary Surfaces must be made of Block polyhedron facets, triangles
    // or quadrangles
    void test_grid_block()
    {
        const auto problem = incompressible_problem();
        check_simulable(
            grid_cube_model( GRID_FACES::quadrangles ), problem, "Grid cube" );
        check_refused( grid_cube_model( GRID_FACES::triangles ), problem,
            "boundary polygons which are not Block polyhedron facets" );
        const auto hexagons = grid_cube_model( GRID_FACES::hexagons );
        check_refused( hexagons, problem,
            "boundary polygons which are not triangles or quadrangles" );
        check_refused( hexagons, problem,
            "boundary polygons which are not Block polyhedron facets" );
    }

    // One Block made of a hexagonal prism, no Surface
    geode::BRep hexagonal_prism_model()
    {
        geode::BRep model;
        geode::BRepBuilder builder{ model };
        const auto& block =
            model.block( builder.add_block( geode::MeshFactory::default_impl(
                geode::PolyhedralSolid3D::type_name_static() ) ) );
        auto mesh_builder =
            builder.block_mesh_builder< geode::PolyhedralSolid3D >( block );
        const std::array< std::array< double, 2 >, 6 > hexagon{ { { 1., 0. },
            { 0.5, 0.866 }, { -0.5, 0.866 }, { -1., 0. }, { -0.5, -0.866 },
            { 0.5, -0.866 } } };
        std::vector< geode::index_t > vertices;
        for( const auto height : { 0., 1. } )
        {
            for( const auto& corner : hexagon )
            {
                vertices.push_back( mesh_builder->create_point(
                    geode::Point3D{ { corner[0], corner[1], height } } ) );
            }
        }
        std::vector< std::vector< geode::local_index_t > > facets{
            { 5, 4, 3, 2, 1, 0 }, { 6, 7, 8, 9, 10, 11 }
        };
        for( const geode::local_index_t side : geode::LRange{ 6 } )
        {
            const auto next =
                static_cast< geode::local_index_t >( ( side + 1 ) % 6 );
            facets.push_back(
                { side, next, static_cast< geode::local_index_t >( next + 6 ),
                    static_cast< geode::local_index_t >( side + 6 ) } );
        }
        static_cast< void >(
            mesh_builder->create_polyhedron( vertices, facets ) );
        static_cast< void >(
            builder.create_unique_vertices( vertices.size() ) );
        for( const auto vertex : vertices )
        {
            builder.set_unique_vertex(
                { block.component_id(), vertex }, vertex );
        }
        return model;
    }

    void test_invalid_volume_elements()
    {
        check_refused( hexagonal_prism_model(), incompressible_problem(),
            "polyhedra which are not tetrahedra, pyramids, prisms or "
            "hexahedra" );
    }

    // Solid mechanics

    geode::BRep elastic_cube()
    {
        auto model = geode::test::box_model( { 1, 2, 2 }, { 1., 1., 1. }, 2 );
        add_block_property( model, PHYSICAL_PROPERTY_NAME::bulk_modulus,
            "bulk_modulus", BULK_MODULUS );
        add_block_property( model, PHYSICAL_PROPERTY_NAME::shear_modulus,
            "shear_modulus", SHEAR_MODULUS );
        add_block_property(
            model, PHYSICAL_PROPERTY_NAME::density, "density", DENSITY );
        return model;
    }

    void add_min_rollers( geode::BRep& model )
    {
        add_rollers( model, { { 0, false }, { 1, false }, { 2, false } } );
    }

    geode::PhysicalProblem mechanics_problem( double gravity )
    {
        geode::PhysicalProblem problem;
        geode::PhysicalProblemBuilder builder{ problem };
        builder.set_solid_mechanics( geode::SolidMechanics{} );
        builder.set_gravity( geode::Vector3D{ { 0., 0., -gravity } } );
        builder.set_schedule( { 0., 1., 1., std::nullopt } );
        return problem;
    }

    void test_valid_mechanics()
    {
        auto model = elastic_cube();
        add_min_rollers( model );
        add_surface_property< double >( model,
            PHYSICAL_PROPERTY_NAME::boundary_normal_traction,
            "boundary_normal_traction",
            { { face( model, 0, true ), PRESSURE } } );
        check_simulable(
            model, mechanics_problem( 0 ), "Uniaxial compression" );
        check_simulable( model, mechanics_problem( GRAVITY ), "Gravity" );
    }

    void test_invalid_properties()
    {
        auto model = geode::test::box_model( { 1, 2, 2 }, { 1., 1., 1. }, 2 );
        add_block_property( model, PHYSICAL_PROPERTY_NAME::bulk_modulus,
            "bulk_modulus", BULK_MODULUS );
        add_block_property(
            model, PHYSICAL_PROPERTY_NAME::shear_modulus, "shear_modulus", 0. );
        add_min_rollers( model );
        check_refused( model, mechanics_problem( 0 ),
            "shear_modulus: values outside (0, +inf)" );
        check_refused(
            model, mechanics_problem( GRAVITY ), "density: missing" );
    }

    void test_invalid_boundaries()
    {
        auto model = elastic_cube();
        add_rollers( model, { { 0, false }, { 1, false } } );
        check_refused( model, mechanics_problem( 0 ), "along z" );

        auto conflicting = elastic_cube();
        add_surface_property( conflicting,
            PHYSICAL_PROPERTY_NAME::boundary_displacement,
            "boundary_displacement",
            SurfaceValues{ { face( conflicting, 0, false ), { 0., 0., 0. } },
                { face( conflicting, 1, false ), { 1e-3, 0., 0. } } } );
        check_refused(
            conflicting, mechanics_problem( 0 ), "different displacements" );

        auto internal = elastic_cube();
        add_min_rollers( internal );
        std::vector< geode::uuid > internal_surfaces;
        for( const auto& surface : internal.surfaces() )
        {
            if( internal.nb_incidences( surface.id() ) == 2 )
            {
                internal_surfaces.push_back( surface.id() );
            }
        }
        Exception::test( internal_surfaces.size() == 1,
            "[Test] The cube should have one internal Surface" );
        add_surface_property< double >( internal,
            PHYSICAL_PROPERTY_NAME::boundary_normal_traction,
            "boundary_normal_traction", { { internal_surfaces, PRESSURE } } );
        check_refused( internal, mechanics_problem( 0 ),
            "only supported on the model boundary" );

        auto pressure = elastic_cube();
        add_min_rollers( pressure );
        geode::test::add_boundary_pressures(
            pressure, { { face( pressure, 0, true ), PRESSURE } } );
        check_refused(
            pressure, mechanics_problem( 0 ), "flow boundary condition" );
    }

    // Variable displacement on one Surface: one value per polygon
    void test_non_uniform_displacement()
    {
        auto model = elastic_cube();
        add_min_rollers( model );
        const auto& surface = model.surface( face( model, 0, true ).front() );
        const auto& info = model.physical_property_info(
            PHYSICAL_PROPERTY_NAME::boundary_displacement );
        auto& manager = surface.mesh().polygon_attribute_manager();
        geode::AttributeValues< Vector > values;
        values.default_value = Vector{ 0., FREE, FREE };
        manager.create_attribute< geode::VariableAttribute, Vector >(
            "boundary_displacement", info.attribute_id, values, {} );
        manager
            .find_attribute< geode::VariableAttribute, Vector >(
                info.attribute_id )
            ->set_value( 0, { 1e-3, FREE, FREE } );
        check_refused( model, mechanics_problem( 0 ), "not uniform" );
    }

    void test_problem_kinds()
    {
        auto model = elastic_cube();
        add_min_rollers( model );
        // Flow makes it poromechanics, which reads the grain density
        auto poromechanics = mechanics_problem( 0 );
        geode::PhysicalProblemBuilder{ poromechanics }.set_flow(
            geode::test::water_flow( 1e-9 ) );
        check_refused( model, poromechanics, "grain_density" );

        auto flow = mechanics_problem( 0 );
        geode::PhysicalProblemBuilder flow_builder{ flow };
        flow_builder.set_flow( geode::test::water_flow( 1e-9 ) );
        flow_builder.remove_solid_mechanics();
        check_refused( model, flow,
            "mechanical boundary condition without solid mechanics" );
    }

    // Poromechanics

    geode::BRep poroelastic_box()
    {
        auto model = geode::test::box_model( { 4, 2, 2 }, { 1., 1., 1. } );
        add_block_property( model, PHYSICAL_PROPERTY_NAME::bulk_modulus,
            "bulk_modulus", BULK_MODULUS );
        add_block_property( model, PHYSICAL_PROPERTY_NAME::shear_modulus,
            "shear_modulus", SHEAR_MODULUS );
        add_block_property( model, PHYSICAL_PROPERTY_NAME::biot_coefficient,
            "biot_coefficient", BIOT );
        // Compressed along x on the max face, rollers everywhere else
        add_rollers( model, { { 0, false }, { 1, false }, { 1, true },
                                { 2, false }, { 2, true } } );
        add_surface_property< double >( model,
            PHYSICAL_PROPERTY_NAME::boundary_normal_traction,
            "boundary_normal_traction",
            { { face( model, 0, true ), PRESSURE } } );
        return model;
    }

    geode::PhysicalProblem poromechanics_problem(
        double porosity, double initial_pressure )
    {
        geode::PhysicalProblem problem;
        geode::PhysicalProblemBuilder builder{ problem };
        builder.set_flow( geode::test::water_flow( FLUID_COMPRESSIBILITY ) );
        geode::Material rock;
        rock.name = "rock";
        rock.porosity = porosity;
        rock.permeability =
            std::array< double, 3 >{ PERMEABILITY, PERMEABILITY, PERMEABILITY };
        builder.add_material( rock );
        builder.add_initial_condition(
            std::make_shared< geode::UniformInitialCondition >(
                std::vector< geode::uuid >{}, initial_pressure ) );
        builder.set_solid_mechanics( geode::SolidMechanics{} );
        builder.set_gravity( geode::Vector3D{ { 0., 0., 0. } } );
        builder.set_schedule( { 0., 1., 1., std::nullopt } );
        return problem;
    }

    void test_invalid_poromechanics()
    {
        const auto model = poroelastic_box();
        check_simulable(
            model, poromechanics_problem( POROSITY, 0. ), "Poromechanics" );
        auto fixed_stress = poromechanics_problem( POROSITY, 0. );
        geode::PhysicalProblemBuilder{ fixed_stress }.set_solver_option(
            "csmp", "coupling", "fixed_stress" );
        check_simulable( model, fixed_stress, "Fixed-stress poromechanics" );

        check_refused( model, poromechanics_problem( 0.9, INITIAL_PRESSURE ),
            "smaller than the porosity" );

        auto thermal = poromechanics_problem( POROSITY, 0. );
        geode::PhysicalProblemBuilder{ thermal }.set_thermal(
            geode::ThermalParameters{ 300. } );
        check_refused( model, thermal, "thermal problems are not supported" );

        auto sequential = poromechanics_problem( POROSITY, 0. );
        geode::PhysicalProblemBuilder{ sequential }.set_solver_option(
            "csmp", "coupling", "sequential" );
        check_refused( model, sequential, "monolithic or fixed_stress" );

        auto dense_model = poroelastic_box();
        add_block_property(
            dense_model, PHYSICAL_PROPERTY_NAME::density, "density", 2500. );
        check_refused( dense_model, poromechanics_problem( POROSITY, 0. ),
            "bulk density" );
    }

    // Two-phase dead oil

    geode::HydrocarbonPvtTable oil_table()
    {
        return { geode::PHASE::oil, { 1e6, 2e7 }, { 1.2, 1.1 },
            { 2e-3, 1e-3 } };
    }

    // Oil then water
    std::shared_ptr< geode::DeadOilFluid > oil_water_fluid(
        geode::HydrocarbonPvtTable oil_pvt )
    {
        return std::make_shared< geode::DeadOilFluid >(
            std::vector< geode::PHASE >{
                geode::PHASE::oil, geode::PHASE::water },
            std::vector< geode::FluidComponent >{
                { "oil", 0.2 }, { "water", 0.018 } },
            std::vector< double >{ 800., 1000. },
            std::vector< geode::HydrocarbonPvtTable >{ std::move( oil_pvt ) },
            geode::WaterPvt{ 1e7, 1.02, 0., 5e-4 } );
    }

    geode::Material oil_water_rock()
    {
        geode::Material rock;
        rock.name = "rock";
        rock.porosity = 0.2;
        rock.permeability =
            std::array< double, 3 >{ PERMEABILITY, PERMEABILITY, PERMEABILITY };
        rock.relative_permeability =
            std::make_shared< geode::BrooksCoreyRelativePermeability >(
                std::vector< geode::PHASE >{
                    geode::PHASE::oil, geode::PHASE::water },
                std::vector< double >{ 0., 0. },
                std::vector< double >{ 2., 2. },
                std::vector< double >{ 1., 1. } );
        return rock;
    }

    geode::PhysicalProblem oil_water_problem(
        std::shared_ptr< geode::DeadOilFluid > fluid,
        const geode::Material& rock = oil_water_rock() )
    {
        geode::PhysicalProblem problem;
        geode::PhysicalProblemBuilder builder{ problem };
        auto flow = std::make_shared< geode::MultiphaseFlow >(
            geode::COMPOSITION_BASIS::mass );
        flow->set_fluid( std::move( fluid ) );
        builder.set_flow( std::move( flow ) );
        builder.add_material( rock );
        builder.add_initial_condition(
            std::make_shared< geode::UniformInitialCondition >(
                std::vector< geode::uuid >{}, INITIAL_PRESSURE, std::nullopt,
                std::vector< double >{ 0.8, 0.2 } ) );
        builder.set_gravity( geode::Vector3D{ { 0., 0., 0. } } );
        builder.set_schedule( { 0., 100., 10., std::nullopt } );
        return problem;
    }

    geode::BRep oil_water_box()
    {
        return geode::test::box_model( { 2, 1, 1 }, { 1., 1., 1. } );
    }

    // Water injected on the min x face, produced on the max x face
    void add_injection( geode::BRep& model )
    {
        const auto inlet = face( model, 0, false );
        const auto outlet = face( model, 0, true );
        geode::test::add_boundary_pressures(
            model, { { inlet, 2e7 }, { outlet, 1e7 } } );
        add_surface_property< double >( model,
            PHYSICAL_PROPERTY_NAME::boundary_oil_fraction,
            "boundary_oil_fraction", { { inlet, 0. }, { outlet, 0.8 } } );
        add_surface_property< double >( model,
            PHYSICAL_PROPERTY_NAME::boundary_water_fraction,
            "boundary_water_fraction", { { inlet, 1. }, { outlet, 0.2 } } );
    }

    // multiphase_flow is checked but not a supported simulation
    void check_only_unsupported_multiphase(
        const geode::BRep& model, const geode::PhysicalProblem& problem )
    {
        const auto report = csmp_check( model, problem );
        Exception::test(
            !report.is_simulable() && report.nb_errors() == 1
                && absl::StrContains( report.string(), "multiphase_flow" ),
            "[Test] The only error should be the unsupported multiphase_flow: ",
            report.string() );
    }

    void test_unsupported_simulation()
    {
        auto model = oil_water_box();
        add_injection( model );
        check_only_unsupported_multiphase(
            model, oil_water_problem( oil_water_fluid( oil_table() ) ) );
    }

    void test_invalid_fluids()
    {
        auto model = oil_water_box();
        add_injection( model );
        auto three_phases = std::make_shared< geode::DeadOilFluid >(
            std::vector< geode::PHASE >{
                geode::PHASE::oil, geode::PHASE::gas, geode::PHASE::water },
            std::vector< geode::FluidComponent >{
                { "oil", 0.2 }, { "gas", 0.016 }, { "water", 0.018 } },
            std::vector< double >{ 800., 1., 1000. },
            std::vector< geode::HydrocarbonPvtTable >{
                oil_table(), { geode::PHASE::gas, { 1e6, 2e7 }, { 0.1, 0.005 },
                                 { 1e-5, 2e-5 } } },
            geode::WaterPvt{ 1e7, 1., 4e-10, 5e-4 } );
        auto problem = oil_water_problem( oil_water_fluid( oil_table() ) );
        auto flow = std::make_shared< geode::MultiphaseFlow >();
        flow->set_fluid( three_phases );
        geode::PhysicalProblemBuilder{ problem }.set_flow( flow );
        check_refused( model, problem, "needs two fluid phases" );
    }

    void check_refused_fluid( std::vector< geode::FluidComponent > components,
        std::vector< double > surface_densities,
        geode::HydrocarbonPvtTable oil_pvt,
        std::string_view fragment )
    {
        // Closed boundaries: the check reads the fluid compressibility
        check_refused( oil_water_box(),
            oil_water_problem( std::make_shared< geode::DeadOilFluid >(
                std::vector< geode::PHASE >{
                    geode::PHASE::oil, geode::PHASE::water },
                std::move( components ), std::move( surface_densities ),
                std::vector< geode::HydrocarbonPvtTable >{
                    std::move( oil_pvt ) },
                geode::WaterPvt{ 1e7, 1.02, 0., 5e-4 } ) ),
            fragment );
    }

    // Invalid fluids are reported, without computing their properties
    void test_inconsistent_dead_oil()
    {
        const std::vector< geode::FluidComponent > components{ { "oil", 0.2 },
            { "water", 0.018 } };
        const std::vector< double > densities{ 800., 1000. };
        check_refused_fluid( { { "oil", 0.2 } }, densities, oil_table(),
            "one component per phase" );
        check_refused_fluid(
            components, {}, oil_table(), "one positive surface density" );
        check_refused_fluid( components, densities,
            { geode::PHASE::oil, {}, {}, {} }, "at least 2 rows" );
        check_refused_fluid( components, densities,
            { geode::PHASE::oil, { 1e6, 2e7 }, {}, {} }, "at least 2 rows" );
    }

    void check_ignored_option( const geode::BRep& model,
        geode::PhysicalProblem problem,
        std::string_view key,
        std::string_view value,
        bool ignored )
    {
        geode::PhysicalProblemBuilder{ problem }.set_solver_option(
            "csmp", key, value );
        const auto report = csmp_check( model, problem );
        const auto warned = absl::StrContains( report.string(),
            absl::StrCat( "warning: Solver options: \"", key, "\"" ) );
        Exception::test( warned == ignored, "[Test] CSMP solver option ", key,
            ignored ? " should" : " should not",
            " be reported as ignored: ", report.string() );
    }

    void test_ignored_solver_options()
    {
        const auto flow = flow_model();
        for( const auto& [key, value] :
            { std::pair{ "coupling", "fixed_stress" },
                std::pair{ "coupling/tolerance", "1e-6" },
                std::pair{ "coupling/max_iterations", "10" },
                std::pair{ "transport/cfl", "0.3" } } )
        {
            check_ignored_option(
                flow, compressible_problem(), key, value, true );
        }
        check_ignored_option( flow, compressible_problem(),
            "time_step/growth_factor", "1.5", false );
        const auto box = poroelastic_box();
        check_ignored_option( box, poromechanics_problem( POROSITY, 0. ),
            "coupling", "fixed_stress", false );
        check_ignored_option( box, poromechanics_problem( POROSITY, 0. ),
            "transport/cfl", "0.3", true );
        check_ignored_option( oil_water_box(),
            oil_water_problem( oil_water_fluid( oil_table() ) ),
            "transport/cfl", "0.3", false );
    }

    void test_invalid_table_phases()
    {
        auto model = oil_water_box();
        add_injection( model );
        auto rock = oil_water_rock();
        geode::TwoPhaseRelativePermeabilityTable table;
        table.wetting_phase = geode::PHASE::oil;
        table.non_wetting_phase = geode::PHASE::water;
        table.wetting_kr = { { 0., 1. }, { 0., 1. } };
        table.non_wetting_kr = { { 0., 1. }, { 0., 1. } };
        rock.relative_permeability =
            std::make_shared< geode::TableRelativePermeability >(
                std::vector< geode::PHASE >{
                    geode::PHASE::oil, geode::PHASE::water },
                std::vector< geode::TwoPhaseRelativePermeabilityTable >{
                    table } );
        const auto problem =
            oil_water_problem( oil_water_fluid( oil_table() ), rock );
        check_refused(
            model, problem, "water as wetting phase and oil as non-wetting" );
    }

    void test_invalid_multiphase_boundaries()
    {
        const auto problem =
            oil_water_problem( oil_water_fluid( oil_table() ) );
        auto without_fraction = oil_water_box();
        geode::test::add_boundary_pressures(
            without_fraction, { { face( without_fraction, 0, false ), 2e7 } } );
        check_refused( without_fraction, problem,
            "boundary_oil_fraction: missing on Surfaces with a "
            "boundary_pressure" );

        auto without_pressure = oil_water_box();
        add_injection( without_pressure );
        add_surface_property< double >( without_pressure,
            PHYSICAL_PROPERTY_NAME::boundary_gas_fraction,
            "boundary_gas_fraction",
            { { face( without_pressure, 1, false ), 1. } } );
        check_refused(
            without_pressure, problem, "the fluid has no gas phase" );
    }

    void test_singular_closed_problem()
    {
        const auto model = oil_water_box();
        const geode::HydrocarbonPvtTable incompressible_oil{ geode::PHASE::oil,
            { 1e6, 2e7 }, { 1.2, 1.2 }, { 2e-3, 2e-3 } };
        check_refused( model,
            oil_water_problem( oil_water_fluid( incompressible_oil ) ),
            "singular" );
    }

    void test_valid_multiphase_problem()
    {
        auto model = oil_water_box();
        add_injection( model );
        auto large_cfl = oil_water_problem( oil_water_fluid( oil_table() ) );
        geode::PhysicalProblemBuilder{ large_cfl }.set_solver_option(
            "csmp", "transport/cfl", "2" );
        check_refused( model, large_cfl, "transport/cfl" );

        auto problem = oil_water_problem( oil_water_fluid( oil_table() ) );
        geode::PhysicalProblemBuilder{ problem }.set_solver_option(
            "csmp", "transport/cfl", "0.3" );
        check_only_unsupported_multiphase( model, problem );
    }
} // namespace

int main()
{
    try
    {
        geode::OpenGeodeGeosciencesExplicitLibrary::initialize();
        geode::OpenGeodeGeosciencesSimulationLibrary::initialize();
        test_supported_simulations();
        test_parameters();
        test_check();
        test_structural_model_check();
        test_derived_simulators();
        test_refused_source_term();
        test_invalid_problem();
        test_invalid_solver_options();
        test_grid_block();
        test_invalid_volume_elements();
        test_valid_mechanics();
        test_invalid_properties();
        test_invalid_boundaries();
        test_non_uniform_displacement();
        test_problem_kinds();
        test_invalid_poromechanics();
        test_unsupported_simulation();
        test_invalid_fluids();
        test_inconsistent_dead_oil();
        test_ignored_solver_options();
        test_invalid_table_phases();
        test_invalid_multiphase_boundaries();
        test_singular_closed_problem();
        test_valid_multiphase_problem();

        geode::Logger::info( "TEST SUCCESS" );
        return 0;
    }
    catch( ... )
    {
        return geode::geode_lippincott();
    }
}
