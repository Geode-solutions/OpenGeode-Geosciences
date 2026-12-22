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

#include <geode/geosciences/simulation/helpers/internal/csmp_simulation_checker.hpp>

#include <array>
#include <string_view>
#include <utility>
#include <vector>

#include <absl/algorithm/container.h>
#include <absl/container/flat_hash_map.h>
#include <absl/container/inlined_vector.h>
#include <absl/strings/str_cat.h>

#include <geode/basic/range.hpp>

#include <geode/mesh/core/solid_mesh.hpp>
#include <geode/mesh/core/surface_mesh.hpp>

#include <geode/model/mixin/core/block.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/core/brep.hpp>

#include <geode/geosciences/simulation/core/flow_model.hpp>
#include <geode/geosciences/simulation/core/fluid.hpp>
#include <geode/geosciences/simulation/core/initial_condition.hpp>
#include <geode/geosciences/simulation/core/material.hpp>
#include <geode/geosciences/simulation/core/physical_problem.hpp>
#include <geode/geosciences/simulation/core/saturation_functions.hpp>
#include <geode/geosciences/simulation/core/schedule.hpp>
#include <geode/geosciences/simulation/helpers/detail/csmp_dead_oil.hpp>
#include <geode/geosciences/simulation/helpers/detail/csmp_mechanics_boundaries.hpp>
#include <geode/geosciences/simulation/helpers/detail/csmp_mesh.hpp>
#include <geode/geosciences/simulation/helpers/detail/csmp_options.hpp>
#include <geode/geosciences/simulation/helpers/internal/physical_problem_blocks.hpp>
#include <geode/geosciences/simulation/helpers/internal/simulation_checker_helpers.hpp>

namespace
{
    using geode::PHYSICAL_PROPERTY_NAME;
    using geode::SIMULATION_CHECK_STAGE;
    using geode::internal::component_location;
    using geode::internal::material_subject;
    using CsmpFacetVertices = absl::InlinedVector< geode::index_t, 4 >;

    // boundary_<phase>_fraction property of a phase
    geode::PHYSICAL_PROPERTY_NAME csmp_boundary_fraction_property(
        geode::PHASE phase )
    {
        switch( phase )
        {
            case geode::PHASE::oil:
                return PHYSICAL_PROPERTY_NAME::boundary_oil_fraction;
            case geode::PHASE::gas:
                return PHYSICAL_PROPERTY_NAME::boundary_gas_fraction;
            case geode::PHASE::water:
                return PHYSICAL_PROPERTY_NAME::boundary_water_fraction;
        }
        return PHYSICAL_PROPERTY_NAME::boundary_water_fraction;
    }

    // A flow problem, or an empty problem, which is reported as such
    bool is_flow_or_empty_problem( const geode::PhysicalProblem& problem )
    {
        return problem.has_flow() || !problem.solid_mechanics();
    }

    // CSMP checks which do not rely on the shared SimulationChecker ones
    class CsmpProblemChecker
    {
    public:
        CsmpProblemChecker( const geode::PhysicalProblem& problem,
            const geode::BRep& model,
            geode::SimulationReport& report )
            : problem_( problem ), model_( model ), report_( report )
        {
        }

        void check_problem()
        {
            if( is_flow_or_empty_problem( problem_ ) )
            {
                check_problem_type();
                check_ignored_fields();
            }
            check_solver_options();
            check_ignored_output();
        }

        void check_mesh()
        {
            check_block_elements();
            for( const auto& surface : model_.surfaces() )
            {
                if( geode::detail::is_csmp_boundary_surface( model_, surface ) )
                {
                    check_boundary_polygons( surface );
                }
            }
            for( const auto& block : model_.blocks() )
            {
                check_boundary_facets( block );
            }
            report_located( SIMULATION_CHECK_STAGE::mesh, "Blocks",
                "polyhedra which are not tetrahedra, pyramids, prisms or "
                "hexahedra",
                std::move( invalid_elements_ ),
                "CSMP only meshes these volume elements" );
            report_located( SIMULATION_CHECK_STAGE::mesh, "Surfaces",
                "boundary polygons which are not triangles or quadrangles",
                std::move( invalid_polygons_ ),
                "CSMP boundaries need triangles and quadrangles" );
            report_located( SIMULATION_CHECK_STAGE::mesh, "Surfaces",
                "boundary polygons which are not Block polyhedron facets",
                std::move( outside_facets_ ),
                "CSMP boundaries must match the Block meshes" );
        }

        void check_flow_boundaries()
        {
            if( !model_.has_physical_property(
                    PHYSICAL_PROPERTY_NAME::boundary_pressure )
                && !problem_.solid_mechanics()
                && ( is_incompressible() || is_multiphase_incompressible() ) )
            {
                geode::SimulationIssue issue{
                    geode::SIMULATION_ISSUE_SEVERITY::error,
                    SIMULATION_CHECK_STAGE::properties, "boundary_pressure",
                    "the pressure system is singular without boundary "
                    "pressure, the fluid and the pore space are incompressible"
                };
                issue.fix = "impose a boundary pressure, or give a fluid or "
                            "pore compressibility";
                report_.add_issue( std::move( issue ) );
            }
            if( dead_oil_fluid() != nullptr )
            {
                check_boundary_fractions();
            }
        }

        void check_mechanics_boundaries()
        {
            const geode::detail::MechanicsBoundaries boundaries{ model_ };
            for( const auto& issue : boundaries.issues() )
            {
                report_.add_error( SIMULATION_CHECK_STAGE::properties,
                    "Mechanical boundaries", issue );
            }
        }

    private:
        template < typename... Args >
        void add_error( std::string subject, const Args&... message )
        {
            report_.add_error( SIMULATION_CHECK_STAGE::simulator,
                std::move( subject ), message... );
        }

        template < typename... Args >
        void add_warning( std::string subject, const Args&... message )
        {
            report_.add_warning( SIMULATION_CHECK_STAGE::simulator,
                std::move( subject ), message... );
        }

        void report_located( SIMULATION_CHECK_STAGE stage,
            std::string_view subject,
            std::string_view message,
            std::vector< geode::SimulationIssueLocation > locations,
            std::string_view fix )
        {
            if( locations.empty() )
            {
                return;
            }
            geode::SimulationIssue issue{
                geode::SIMULATION_ISSUE_SEVERITY::error, stage,
                std::string{ subject }, std::string{ message }
            };
            issue.locations = std::move( locations );
            issue.fix = std::string{ fix };
            report_.add_issue( std::move( issue ) );
        }

        [[nodiscard]] const geode::SinglePhaseFluid* fluid() const
        {
            if( !problem_.has_flow() || !problem_.flow().has_fluid() )
            {
                return nullptr;
            }
            return dynamic_cast< const geode::SinglePhaseFluid* >(
                &problem_.fluid() );
        }

        [[nodiscard]] const geode::MultiphaseFlow* multiphase_flow() const
        {
            if( !problem_.has_flow() )
            {
                return nullptr;
            }
            return dynamic_cast< const geode::MultiphaseFlow* >(
                &problem_.flow() );
        }

        // Two-phase dead oil, the only multiphase fluid CSMP supports
        [[nodiscard]] const geode::DeadOilFluid* dead_oil_fluid() const
        {
            if( multiphase_flow() == nullptr || !problem_.flow().has_fluid() )
            {
                return nullptr;
            }
            const auto* dead_oil =
                dynamic_cast< const geode::DeadOilFluid* >( &problem_.fluid() );
            if( dead_oil == nullptr || dead_oil->phases().size() != 2 )
            {
                return nullptr;
            }
            return dead_oil;
        }

        void check_problem_type()
        {
            if( multiphase_flow() != nullptr )
            {
                check_multiphase_fluid();
            }
            else
            {
                check_single_phase_fluid();
            }
            if( problem_.thermal() )
            {
                add_error( "Thermal parameters",
                    "thermal problems are not supported by CSMP yet" );
            }
            if( !problem_.source_terms().empty() )
            {
                add_error( "Source terms",
                    "source terms (wells) are not supported by CSMP yet" );
            }
            for( const auto& [condition_id, condition] :
                problem_.initial_conditions() )
            {
                if( dynamic_cast< const geode::UniformInitialCondition* >(
                        condition.get() )
                    == nullptr )
                {
                    add_error( geode::internal::initial_condition_subject(
                                   condition_id ),
                        condition->type_name(), " is not supported by CSMP" );
                }
            }
        }

        void check_single_phase_fluid()
        {
            if( problem_.has_flow()
                && dynamic_cast< const geode::SinglePhaseFlow* >(
                       &problem_.flow() )
                       == nullptr )
            {
                add_error( "Flow model", problem_.flow().type_name(),
                    " is not supported by CSMP, only SinglePhaseFlow and "
                    "MultiphaseFlow are" );
            }
            if( problem_.has_flow() && problem_.flow().has_fluid()
                && fluid() == nullptr )
            {
                add_error( "Fluid", problem_.fluid().type_name(),
                    " is not supported by CSMP single phase flow, only "
                    "SinglePhaseFluid is" );
            }
        }

        void check_multiphase_fluid()
        {
            if( !problem_.flow().has_fluid() )
            {
                return;
            }
            const auto& fluid_model = problem_.fluid();
            if( dynamic_cast< const geode::DeadOilFluid* >( &fluid_model )
                == nullptr )
            {
                add_error( "Fluid", fluid_model.type_name(),
                    " is not supported by CSMP multiphase flow, only "
                    "DeadOilFluid is" );
                return;
            }
            if( fluid_model.phases().size() != 2 )
            {
                add_error( "Fluid",
                    "CSMP multiphase flow needs two fluid phases, the fluid "
                    "has ",
                    fluid_model.phases().size() );
                return;
            }
            check_saturation_table_phases();
        }

        // GEOS gives the wetting tables to its own wetting phase whatever
        // the tables say: CSMP does the same, so both must agree
        void check_saturation_table_phases()
        {
            const auto phases = problem_.fluid().phases();
            const auto wetting = geode::detail::geos_wetting_phase( phases );
            const auto non_wetting =
                phases[0] == wetting ? phases[1] : phases[0];
            const auto check_phases = [&]( const geode::Material& material,
                                          geode::PHASE table_wetting,
                                          geode::PHASE table_non_wetting,
                                          std::string_view law ) {
                if( table_wetting != wetting
                    || table_non_wetting != non_wetting )
                {
                    add_error( material_subject( material.name ), law,
                        " table must have ", geode::phase_name( wetting ),
                        " as wetting phase and ",
                        geode::phase_name( non_wetting ),
                        " as non-wetting phase, as CSMP and GEOS use it" );
                }
            };
            for( const auto& [material_id, material] : problem_.materials() )
            {
                if( const auto* relperm =
                        dynamic_cast< const geode::TableRelativePermeability* >(
                            material.relative_permeability.get() ) )
                {
                    for( const auto& table : relperm->tables() )
                    {
                        check_phases( material, table.wetting_phase,
                            table.non_wetting_phase, "relative permeability" );
                    }
                }
                if( const auto* capillary =
                        dynamic_cast< const geode::TableCapillaryPressure* >(
                            material.capillary_pressure.get() ) )
                {
                    for( const auto& table : capillary->tables() )
                    {
                        check_phases( material, table.wetting_phase,
                            table.non_wetting_phase, "capillary pressure" );
                    }
                }
            }
        }

        void check_ignored_fields()
        {
            if( const auto* single_phase = fluid() )
            {
                if( single_phase->viscosibility() != 0 )
                {
                    add_warning( "Fluid", "viscosibility is ignored by CSMP: "
                                          "the viscosity is constant" );
                }
                if( single_phase->reference_pressure() != 0 )
                {
                    add_warning(
                        "Fluid", "reference pressure is ignored by CSMP" );
                }
                if( single_phase->thermal() )
                {
                    add_warning(
                        "Fluid", "thermal properties are ignored by CSMP" );
                }
            }
            for( const auto& [material_id, material] : problem_.materials() )
            {
                const auto subject = material_subject( material.name );
                if( material.reference_pressure != 0 )
                {
                    add_warning(
                        subject, "reference pressure is ignored by CSMP" );
                }
                if( multiphase_flow() == nullptr
                    && ( material.relative_permeability
                         || material.capillary_pressure ) )
                {
                    add_warning( subject, "saturation functions are ignored "
                                          "by CSMP single phase flow" );
                }
                if( material.thermal )
                {
                    add_warning(
                        subject, "thermal properties are ignored by CSMP" );
                }
            }
            for( const auto& [condition_id, condition] :
                problem_.initial_conditions() )
            {
                const auto* uniform =
                    dynamic_cast< const geode::UniformInitialCondition* >(
                        condition.get() );
                if( uniform != nullptr && uniform->temperature() )
                {
                    add_warning( geode::internal::initial_condition_subject(
                                     condition_id ),
                        "temperature is ignored by CSMP" );
                }
            }
        }

        void check_solver_options()
        {
            const auto options = geode::detail::read_csmp_options( problem_ );
            for( const auto& error : options.errors )
            {
                add_error( "Solver options", error );
            }
            for( const auto& warning : options.warnings )
            {
                add_warning( "Solver options", warning );
            }
        }

        void check_ignored_output()
        {
            const auto& output = problem_.output();
            if( !output.binary || output.restart || output.restart_frequency )
            {
                add_warning(
                    "Output", "format and restarts are ignored by CSMP" );
            }
        }

        void check_block_elements()
        {
            for( const auto& block : model_.blocks() )
            {
                const auto& mesh = block.mesh();
                std::vector< geode::index_t > invalid;
                for( const auto polyhedron :
                    geode::Range{ mesh.nb_polyhedra() } )
                {
                    if( !geode::detail::csmp_volume_element(
                            mesh, polyhedron ) )
                    {
                        invalid.push_back( polyhedron );
                    }
                }
                if( !invalid.empty() )
                {
                    auto& location = invalid_elements_.emplace_back(
                        component_location( block ) );
                    location.element_type =
                        geode::SIMULATION_ELEMENT_TYPE::polyhedron;
                    location.elements = std::move( invalid );
                    location.nb_elements = mesh.nb_polyhedra();
                }
            }
        }

        void check_boundary_polygons( const geode::Surface3D& surface )
        {
            const auto& mesh = surface.mesh();
            std::vector< geode::index_t > invalid;
            for( const auto polygon : geode::Range{ mesh.nb_polygons() } )
            {
                const auto nb_vertices = mesh.nb_polygon_vertices( polygon );
                if( nb_vertices != 3 && nb_vertices != 4 )
                {
                    invalid.push_back( polygon );
                }
            }
            if( !invalid.empty() )
            {
                auto& location = invalid_polygons_.emplace_back(
                    component_location( surface ) );
                location.element_type = geode::SIMULATION_ELEMENT_TYPE::polygon;
                location.elements = std::move( invalid );
                location.nb_elements = mesh.nb_polygons();
            }
        }

        // CSMP boundary elements must be faces of the volume elements
        void check_boundary_facets( const geode::Block3D& block )
        {
            // Boundary polygons, true once found among the Block facets
            absl::flat_hash_map< CsmpFacetVertices, bool > boundary_polygons;
            for( const auto& surface : model_.boundaries( block ) )
            {
                if( !geode::detail::is_csmp_boundary_surface(
                        model_, surface ) )
                {
                    continue;
                }
                const auto& mesh = surface.mesh();
                for( const auto polygon : geode::Range{ mesh.nb_polygons() } )
                {
                    boundary_polygons.try_emplace(
                        sorted_unique_vertices(
                            surface, mesh.polygon_vertices( polygon ) ),
                        false );
                }
            }
            if( boundary_polygons.empty() )
            {
                return;
            }
            find_block_facets( block, boundary_polygons );
            for( const auto& surface : model_.boundaries( block ) )
            {
                if( geode::detail::is_csmp_boundary_surface( model_, surface ) )
                {
                    report_outside_facets( surface, block, boundary_polygons );
                }
            }
        }

        void find_block_facets( const geode::Block3D& block,
            absl::flat_hash_map< CsmpFacetVertices, bool >& boundary_polygons )
            const
        {
            const auto& mesh = block.mesh();
            for( const auto polyhedron : geode::Range{ mesh.nb_polyhedra() } )
            {
                for( const auto facet :
                    geode::LRange{ mesh.nb_polyhedron_facets( polyhedron ) } )
                {
                    const auto polygon =
                        boundary_polygons.find( sorted_unique_vertices(
                            block, mesh.polyhedron_facet_vertices(
                                       { polyhedron, facet } ) ) );
                    if( polygon != boundary_polygons.end() )
                    {
                        polygon->second = true;
                    }
                }
            }
        }

        void report_outside_facets( const geode::Surface3D& surface,
            const geode::Block3D& block,
            const absl::flat_hash_map< CsmpFacetVertices, bool >&
                boundary_polygons )
        {
            const auto& mesh = surface.mesh();
            std::vector< geode::index_t > outside;
            for( const auto polygon : geode::Range{ mesh.nb_polygons() } )
            {
                if( !boundary_polygons.at( sorted_unique_vertices(
                        surface, mesh.polygon_vertices( polygon ) ) ) )
                {
                    outside.push_back( polygon );
                }
            }
            if( outside.empty() )
            {
                return;
            }
            auto& location =
                outside_facets_.emplace_back( component_location( surface ) );
            location.element_type = geode::SIMULATION_ELEMENT_TYPE::polygon;
            location.elements = std::move( outside );
            location.nb_elements = mesh.nb_polygons();
            location.detail = absl::StrCat( "not facets of Block ",
                block.name() ? absl::StrCat( "\"", block.name().value(), "\"" )
                             : block.id().string() );
        }

        template < typename Vertices >
        CsmpFacetVertices sorted_unique_vertices(
            const geode::Component3D& component,
            const Vertices& vertices ) const
        {
            CsmpFacetVertices unique_vertices;
            for( const auto vertex : vertices )
            {
                unique_vertices.push_back( model_.unique_vertex(
                    { component.component_id(), vertex } ) );
            }
            absl::c_sort( unique_vertices );
            return unique_vertices;
        }

        // Every imposed pressure needs the composition of the fluid entering
        // there, and compositions without pressure would be ignored
        void check_boundary_fractions()
        {
            const auto phases = problem_.fluid().phases();
            for( const auto phase :
                { geode::PHASE::oil, geode::PHASE::gas, geode::PHASE::water } )
            {
                if( !absl::c_linear_search( phases, phase )
                    && model_.has_physical_property(
                        csmp_boundary_fraction_property( phase ) ) )
                {
                    report_.add_error( SIMULATION_CHECK_STAGE::properties,
                        fraction_name( phase ), "the fluid has no ",
                        geode::phase_name( phase ), " phase" );
                }
            }
            for( const auto phase : phases )
            {
                check_boundary_fraction_surfaces( phase );
            }
        }

        [[nodiscard]] static std::string fraction_name( geode::PHASE phase )
        {
            return absl::StrCat(
                "boundary_", geode::phase_name( phase ), "_fraction" );
        }

        void check_boundary_fraction_surfaces( geode::PHASE phase )
        {
            std::vector< geode::SimulationIssueLocation > without_fraction;
            std::vector< geode::SimulationIssueLocation > without_pressure;
            for( const auto& surface : model_.surfaces() )
            {
                const auto has_pressure = surface_has_property(
                    surface, PHYSICAL_PROPERTY_NAME::boundary_pressure );
                const auto has_fraction = surface_has_property(
                    surface, csmp_boundary_fraction_property( phase ) );
                if( has_pressure && !has_fraction )
                {
                    without_fraction.push_back( component_location( surface ) );
                }
                if( !has_pressure && has_fraction )
                {
                    without_pressure.push_back( component_location( surface ) );
                }
            }
            report_located( SIMULATION_CHECK_STAGE::properties,
                fraction_name( phase ),
                "missing on Surfaces with a boundary_pressure",
                std::move( without_fraction ),
                "CSMP multiphase flow needs the composition entering through "
                "every imposed pressure" );
            report_located( SIMULATION_CHECK_STAGE::properties,
                fraction_name( phase ),
                "given on Surfaces without boundary_pressure",
                std::move( without_pressure ),
                "remove it or impose a pressure there" );
        }

        [[nodiscard]] bool surface_has_property(
            const geode::Surface3D& surface,
            PHYSICAL_PROPERTY_NAME property ) const
        {
            if( !model_.has_physical_property( property ) )
            {
                return false;
            }
            return surface.mesh().polygon_attribute_manager().attribute_exists(
                model_.physical_property_info( property ).attribute_id );
        }

        [[nodiscard]] bool has_problem_error() const
        {
            return absl::c_any_of(
                report_.issues( SIMULATION_CHECK_STAGE::problem ),
                []( const geode::SimulationIssue* issue ) {
                    return issue->is_error();
                } );
        }

        // Total compressibility of the initial state, pores included
        [[nodiscard]] bool is_multiphase_incompressible() const
        {
            const auto* dead_oil = dead_oil_fluid();
            // The PVT of an invalid fluid, already reported, is undefined
            if( dead_oil == nullptr || has_problem_error() )
            {
                return false;
            }
            const geode::detail::DeadOilPvt pvt{ *dead_oil,
                multiphase_flow()->basis() };
            const auto block_materials =
                geode::internal::physical_problem_block_materials(
                    problem_, model_ );
            const auto block_conditions =
                geode::internal::physical_problem_block_initial_conditions(
                    problem_, model_ );
            bool has_meshed_block{ false };
            for( const auto& block : model_.blocks() )
            {
                const auto material = block_materials.find( block.id() );
                const auto condition = block_conditions.find( block.id() );
                if( block.mesh().nb_polyhedra() == 0
                    || material == block_materials.end()
                    || condition == block_conditions.end() )
                {
                    continue;
                }
                const auto* uniform =
                    dynamic_cast< const geode::UniformInitialCondition* >(
                        &problem_.initial_condition( condition->second ) );
                if( uniform == nullptr
                    || uniform->composition().size()
                           != dead_oil->components().size() )
                {
                    continue;
                }
                has_meshed_block = true;
                const auto saturations = pvt.saturations(
                    uniform->composition(), uniform->pressure() );
                auto compressibility =
                    problem_.material( material->second ).pore_compressibility;
                for( const auto phase : geode::Indices{ saturations } )
                {
                    compressibility +=
                        saturations[phase]
                        * pvt.compressibility( phase, uniform->pressure() );
                }
                if( compressibility > 0 )
                {
                    return false;
                }
            }
            return has_meshed_block;
        }

        [[nodiscard]] bool is_incompressible() const
        {
            const auto* single_phase = fluid();
            if( single_phase == nullptr )
            {
                return false;
            }
            const auto block_materials =
                geode::internal::physical_problem_block_materials(
                    problem_, model_ );
            bool has_meshed_block{ false };
            for( const auto& block : model_.blocks() )
            {
                const auto material = block_materials.find( block.id() );
                if( block.mesh().nb_polyhedra() == 0
                    || material == block_materials.end() )
                {
                    continue;
                }
                has_meshed_block = true;
                if( single_phase->compressibility()
                        + problem_.material( material->second )
                            .pore_compressibility
                    > 0 )
                {
                    return false;
                }
            }
            return has_meshed_block;
        }

    private:
        const geode::PhysicalProblem& problem_;
        const geode::BRep& model_;
        geode::SimulationReport& report_;
        std::vector< geode::SimulationIssueLocation > invalid_elements_;
        std::vector< geode::SimulationIssueLocation > invalid_polygons_;
        std::vector< geode::SimulationIssueLocation > outside_facets_;
    };
} // namespace

namespace geode::internal
{
    CsmpSimulationChecker::CsmpSimulationChecker(
        const PhysicalProblem& problem, const BRep& model )
        : SimulationChecker( problem, model )
    {
    }

    void CsmpSimulationChecker::check_simulator()
    {
        const auto& problem = this->problem();
        report().set_simulator( "CSMP" );
        CsmpProblemChecker checker{ problem, model(), report() };
        checker.check_problem();
        check_blocks();
        checker.check_mesh();
        if( is_flow_or_empty_problem( problem ) )
        {
            check_flow_properties();
            checker.check_flow_boundaries();
        }
        if( problem.solid_mechanics() )
        {
            checker.check_mechanics_boundaries();
        }
    }

    // Model rock properties, completed by the material values, and flow
    // boundary conditions
    void CsmpSimulationChecker::check_flow_properties()
    {
        std::vector< PhysicalPropertyCoverage > coverages;
        for( const auto property : { PHYSICAL_PROPERTY_NAME::porosity,
                 PHYSICAL_PROPERTY_NAME::permeability } )
        {
            PhysicalPropertyRequirement requirement{ property };
            requirement.value_on_every_element = false;
            coverages.push_back( check_physical_property( requirement ) );
        }
        check_rock_property_availability( coverages );
        const auto pressure =
            check_physical_property( PhysicalPropertyRequirement{
                PHYSICAL_PROPERTY_NAME::boundary_pressure } );
        check_physical_property_presence(
            pressure, "every boundary is closed (no flow)" );
        if( is_multiphase( problem() ) )
        {
            for( const auto phase : { PHASE::oil, PHASE::gas, PHASE::water } )
            {
                check_physical_property( PhysicalPropertyRequirement{
                    csmp_boundary_fraction_property( phase ) } );
            }
        }
        const std::array< PHYSICAL_PROPERTY_NAME, 1 > ignored{
            PHYSICAL_PROPERTY_NAME::boundary_temperature
        };
        warn_ignored_physical_properties( ignored );
    }
} // namespace geode::internal
