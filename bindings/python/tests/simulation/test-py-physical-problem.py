# -*- coding: utf-8 -*-
# Copyright (c) 2019 - 2026 Geode-solutions
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.


import gc
import os
import tempfile

import geode_test_env

import opengeode
import opengeode_geosciences_py_simulation as simulation

# The files written by the test, removed at exit
OUTPUT_DIRECTORY = tempfile.TemporaryDirectory()


def output_path(name):
    return os.path.join(OUTPUT_DIRECTORY.name, name)


PHASES = [simulation.Phase.oil, simulation.Phase.gas, simulation.Phase.water]


def spe10_dead_oil():
    oil_table = simulation.HydrocarbonPvtTable()
    oil_table.phase = simulation.Phase.oil
    oil_table.pressures = [1e5, 1e7, 5e7]
    oil_table.formation_volume_factors = [1.02, 1.01, 0.99]
    oil_table.viscosities = [2.9e-3, 3e-3, 3.1e-3]
    gas_table = simulation.HydrocarbonPvtTable()
    gas_table.phase = simulation.Phase.gas
    gas_table.pressures = [1e5, 1e7, 5e7]
    gas_table.formation_volume_factors = [0.9, 0.012, 0.003]
    gas_table.viscosities = [1e-5, 1.5e-5, 2.5e-5]
    water_pvt = simulation.WaterPvt()
    water_pvt.reference_pressure = 3.0e7
    water_pvt.formation_volume_factor = 1.03
    water_pvt.compressibility = 4.4e-10
    water_pvt.viscosity = 3e-4
    return simulation.DeadOilFluid(
        PHASES,
        [
            simulation.FluidComponent("oil", 0.114),
            simulation.FluidComponent("gas", 0.016),
            simulation.FluidComponent("water", 0.018),
        ],
        [800.0, 0.9907, 1022.0],
        [oil_table, gas_table],
        water_pvt,
    )


def reservoir_material(name, relperm, capillary_pressure=None):
    material = simulation.Material()
    material.name = name
    material.pore_compressibility = 1e-9
    material.reference_pressure = 1e5
    material.porosity = 0.2
    material.permeability = [1e-13, 1e-13, 1e-14]
    material.relative_permeability = relperm
    material.capillary_pressure = capillary_pressure
    return material


def table_capillary_pressure():
    table = simulation.TwoPhaseCapillaryPressureTable()
    table.wetting_phase = simulation.Phase.water
    table.non_wetting_phase = simulation.Phase.oil
    table.pressure = simulation.SaturationTable([0.2, 0.6, 1.0], [1e5, 1e4, 0.0])
    return simulation.TableCapillaryPressure(
        [simulation.Phase.oil, simulation.Phase.water], [table]
    )


def dead_oil_problem(model_id, block_id):
    problem = simulation.PhysicalProblem()
    builder = simulation.PhysicalProblemBuilder(problem)
    builder.set_name("spe10")
    builder.set_model_id(model_id)
    flow = simulation.MultiphaseFlow(simulation.CompositionBasis.mass)
    flow.set_fluid(spe10_dead_oil())
    builder.set_flow(flow)
    relperm = simulation.BrooksCoreyRelativePermeability(
        PHASES, [0.1, 0.0, 0.2], [2.0, 2.0, 2.0], [1.0, 1.0, 1.0]
    )
    top = reservoir_material("top", relperm, table_capillary_pressure())
    top.regions = [block_id]
    builder.add_material(top)
    builder.add_material(reservoir_material("default", relperm))
    builder.add_initial_condition(
        simulation.UniformInitialCondition([], 4.1369e7, 300.0, [0.9995, 0.0, 0.0005])
    )
    builder.set_schedule(simulation.Schedule(0.0, 2e6, 1e3, 5e5))
    output = simulation.OutputSettings()
    output.frequency = 1e5
    output.restart = True
    output.restart_frequency = 1e6
    builder.set_output(output)
    builder.add_source_term(simulation.SourceTerm("injector", "water", [simulation.RateStep(0.0, 10.0)]))
    builder.set_solver_option("geos", "nonlinear/newtonTol", "1e-4")
    return problem


def check_multiphase_flow(problem):
    if problem.name() != "spe10":
        raise ValueError("[Test] Wrong problem name")
    if problem.flow().type_name() != simulation.MultiphaseFlow.type_name_static():
        raise ValueError("[Test] Wrong flow type")
    if problem.flow().basis() != simulation.CompositionBasis.mass:
        raise ValueError("[Test] Wrong composition basis")


def check_dead_oil_fluid(problem):
    fluid = problem.fluid()
    if not isinstance(fluid, simulation.DeadOilFluid):
        raise ValueError("[Test] Fluid should be returned as a DeadOilFluid")
    if [component.name for component in fluid.components()] != [
        "oil",
        "gas",
        "water",
    ]:
        raise ValueError("[Test] Wrong fluid components")
    if [table.phase for table in fluid.hydrocarbon_pvt()] != [
        simulation.Phase.oil,
        simulation.Phase.gas,
    ]:
        raise ValueError("[Test] Wrong hydrocarbon PVT tables")
    if fluid.water_pvt().formation_volume_factor != 1.03:
        raise ValueError("[Test] Wrong water PVT")
    if simulation.phase_component(fluid, simulation.Phase.water) != 2:
        raise ValueError("[Test] Wrong water component")


def check_top_material(material, block_id):
    if material.regions != [block_id]:
        raise ValueError("[Test] Wrong material regions")
    if material.permeability != [1e-13, 1e-13, 1e-14] or material.porosity != 0.2:
        raise ValueError("[Test] Wrong rock properties")
    if not isinstance(
        material.relative_permeability, simulation.BrooksCoreyRelativePermeability
    ):
        raise ValueError("[Test] Wrong relative permeability type")
    if material.relative_permeability.residual_saturations() != [0.1, 0.0, 0.2]:
        raise ValueError("[Test] Wrong relative permeability values")
    pc_tables = material.capillary_pressure.tables()
    if len(pc_tables) != 1 or pc_tables[0].pressure.values != [1e5, 1e4, 0.0]:
        raise ValueError("[Test] Wrong capillary pressure table")


def check_materials(problem, block_id):
    materials = list(problem.materials().values())
    if [material.name for material in materials] != ["top", "default"]:
        raise ValueError("[Test] Wrong material names")
    check_top_material(materials[0], block_id)
    if materials[1].capillary_pressure is not None:
        raise ValueError("[Test] Default material should have no capillary pressure")


def check_dead_oil_initial_condition(problem):
    conditions = problem.initial_conditions()
    if len(conditions) != 1:
        raise ValueError("[Test] Wrong number of initial conditions")
    condition_id, condition = next(iter(conditions.items()))
    if problem.initial_condition(initial_condition_id=condition_id) is not condition:
        raise ValueError("[Test] initial_condition should return the shared condition")
    if not isinstance(condition, simulation.UniformInitialCondition):
        raise ValueError("[Test] Wrong initial condition type")
    if condition.pressure() != 4.1369e7 or condition.temperature() != 300.0:
        raise ValueError("[Test] Wrong initial condition values")
    if condition.composition() != [0.9995, 0.0, 0.0005]:
        raise ValueError("[Test] Wrong initial composition")


def check_schedule_and_output(problem):
    schedule = problem.schedule()
    if schedule.end_time != 2e6 or schedule.max_time_step != 5e5:
        raise ValueError("[Test] Wrong schedule")
    output = problem.output()
    if output.frequency != 1e5 or not output.restart:
        raise ValueError("[Test] Wrong output settings")


def check_source_terms(problem):
    source_terms = list(problem.source_terms().values())
    if len(source_terms) != 1 or source_terms[0].well != "injector":
        raise ValueError("[Test] Wrong source terms")


def check_solver_settings(problem):
    if problem.solver_options().get("geos", "nonlinear/newtonTol") != "1e-4":
        raise ValueError("[Test] Wrong solver option")
    if problem.gravity().value(2) != -9.81:
        raise ValueError("[Test] Wrong default gravity")


def check_dead_oil_problem(problem, block_id):
    check_multiphase_flow(problem)
    check_dead_oil_fluid(problem)
    check_materials(problem, block_id)
    check_dead_oil_initial_condition(problem)
    check_schedule_and_output(problem)
    check_source_terms(problem)
    check_solver_settings(problem)


def save_and_reload(problem, filename):
    if not simulation.is_physical_problem_saveable(problem, filename):
        raise ValueError("[Test] Problem should be saveable")
    simulation.save_physical_problem(problem, filename)
    if simulation.is_physical_problem_loadable(filename).value() != 1:
        raise ValueError("[Test] Problem should be loadable")
    return opengeode.load_one(simulation.load_physical_problem(filename), filename)


def check_model_id(problem, model_id):
    if problem.model_id().string() != model_id.string():
        raise ValueError("[Test] Wrong model id")


def test_dead_oil_roundtrip():
    model_id = opengeode.uuid()
    block_id = opengeode.uuid()
    problem = dead_oil_problem(model_id, block_id)
    check_dead_oil_problem(problem, block_id)
    # Reading Span getters twice checks that they copy the C++ elements
    check_dead_oil_problem(problem, block_id)
    reloaded = save_and_reload(
        problem, output_path("dead_oil." + problem.native_extension())
    )
    check_dead_oil_problem(reloaded, block_id)
    check_model_id(reloaded, model_id)
    check_dead_oil_problem(reloaded.clone(), block_id)


def thermal_water_fluid():
    thermal = simulation.FluidThermalProperties()
    thermal.specific_heat_capacity = 4180.0
    return simulation.SinglePhaseFluid(
        [simulation.Phase.water],
        [simulation.FluidComponent("water", 0.018)],
        reference_density=1000.0,
        reference_viscosity=1e-3,
        compressibility=1e-9,
        viscosibility=0.0,
        reference_pressure=1e5,
        thermal=thermal,
    )


def thermal_rock():
    material = simulation.Material()
    material.name = "rock"
    material.porosity = 0.2
    material.permeability = [1e-13, 1e-13, 1e-13]
    rock_thermal = simulation.RockThermalProperties()
    rock_thermal.volumetric_heat_capacity = 2e6
    rock_thermal.thermal_conductivity = [2.0, 2.0, 2.0]
    material.thermal = rock_thermal
    return material


def thermal_single_phase_problem():
    problem = simulation.PhysicalProblem()
    builder = simulation.PhysicalProblemBuilder(problem)
    flow = simulation.SinglePhaseFlow()
    flow.set_fluid(thermal_water_fluid())
    builder.set_flow(flow)
    builder.set_thermal(simulation.ThermalParameters(300.0))
    builder.add_material(thermal_rock())
    builder.add_initial_condition(
        simulation.UniformInitialCondition([], 1.5e7, temperature=320.0)
    )
    builder.set_schedule(simulation.Schedule(0.0, 100.0, 10.0))
    builder.set_gravity(opengeode.Vector3D([0.0, 0.0, 0.0]))
    return problem


def check_thermal_properties(problem):
    if problem.fluid().thermal().specific_heat_capacity != 4180.0:
        raise ValueError("[Test] Wrong fluid thermal properties")
    if problem.thermal().reference_temperature != 300.0:
        raise ValueError("[Test] Wrong thermal parameters")
    rock = next(iter(problem.materials().values()))
    if rock.thermal.thermal_conductivity != [2.0, 2.0, 2.0]:
        raise ValueError("[Test] Wrong rock thermal properties")


def check_zero_gravity(problem):
    if problem.gravity().value(2) != 0.0:
        raise ValueError("[Test] Wrong gravity")


def test_single_phase_problem():
    problem = thermal_single_phase_problem()
    check_thermal_properties(problem)
    check_zero_gravity(problem)


def co2_brine_fluid():
    return simulation.Co2BrineFluid(
        [simulation.Phase.gas, simulation.Phase.water],
        [
            simulation.FluidComponent("co2", 0.044),
            simulation.FluidComponent("water", 0.018),
        ],
        simulation.Co2BrineCorrelation.phillips,
        1.0,
        simulation.ValidityRange(1e6, 5e7, 1e6),
        simulation.ValidityRange(290.0, 400.0, 5.0),
    )


def check_co2_brine_values(fluid):
    if fluid.pressure_range().max != 5e7 or fluid.salinity() != 1.0:
        raise ValueError("[Test] Wrong CO2-brine fluid")


def check_co2_brine_phases(fluid):
    if simulation.phase_component(fluid, simulation.Phase.oil) is not None:
        raise ValueError("[Test] CO2-brine fluid should have no oil component")
    if simulation.phase_name(simulation.Phase.gas) != "gas":
        raise ValueError("[Test] Wrong phase name")


def test_co2_brine_fluid():
    fluid = co2_brine_fluid()
    check_co2_brine_values(fluid)
    check_co2_brine_phases(fluid)


def mechanics_problem():
    problem = simulation.PhysicalProblem()
    builder = simulation.PhysicalProblemBuilder(problem)
    law = simulation.SolidMechanicsLaw.linear_elastic_isotropic
    builder.set_solid_mechanics(simulation.SolidMechanics(law))
    builder.set_schedule(simulation.Schedule(0.0, 1.0, 1.0))
    return problem


def test_solid_mechanics():
    problem = mechanics_problem()
    reloaded = save_and_reload(
        problem, output_path("gravity." + problem.native_extension())
    )
    mechanics = reloaded.solid_mechanics()
    if reloaded.has_flow() or mechanics is None:
        raise ValueError("[Test] Reloaded problem should be mechanics only")
    if mechanics.law != simulation.SolidMechanicsLaw.linear_elastic_isotropic:
        raise ValueError("[Test] Wrong solid mechanics law")
    if (
        mechanics.sign_convention
        != simulation.StressSignConvention.compression_positive
    ):
        raise ValueError("[Test] Wrong default sign convention")
    tension = simulation.SolidMechanics(
        simulation.SolidMechanicsLaw.linear_elastic_isotropic,
        simulation.StressSignConvention.tension_positive,
    )
    if tension.sign_convention != simulation.StressSignConvention.tension_positive:
        raise ValueError("[Test] Wrong sign convention")


def test_poromechanics():
    problem = thermal_single_phase_problem()
    simulation.PhysicalProblemBuilder(problem).set_solid_mechanics(
        simulation.SolidMechanics()
    )
    if not problem.has_flow() or problem.solid_mechanics() is None:
        raise ValueError("[Test] Problem should couple flow and mechanics")


def block_location(model, block_id):
    location = simulation.SimulationIssueLocation()
    location.component = model.block(block_id).component_id()
    location.element_type = simulation.SimulationElementType.polyhedron
    location.elements = [0, 2]
    location.nb_elements = 3
    return location


def test_simulation_report():
    model = opengeode.BRep()
    block_id = opengeode.BRepBuilder(model).add_block()
    report = simulation.SimulationReport()
    report.set_simulator("Python")
    report.set_model_name("model")
    report.add_warning(simulation.SimulationCheckStage.problem, "Schedule", "is long")
    report.add_error(
        simulation.SimulationCheckStage.properties,
        "porosity",
        "out of (0, 1]",
        fix="Set a porosity in (0, 1]",
        locations=[block_location(model, block_id)],
    )
    if report.is_simulable() or report.nb_errors() != 1 or report.nb_warnings() != 1:
        raise ValueError("[Test] Wrong report verdict: " + str(report))
    if report.simulator() != "Python" or report.model_name() != "model":
        raise ValueError("[Test] Wrong report names")
    error = report.stage_issues(simulation.SimulationCheckStage.properties)[0]
    if error.fix != "Set a porosity in (0, 1]" or error.locations[0].elements != [0, 2]:
        raise ValueError("[Test] Wrong report error: " + str(error))
    for item in (report, error, error.locations[0]):
        if str(item) != item.string():
            raise ValueError("[Test] Wrong report string: " + str(item))
        if repr(item) == item.string() or type(item).__name__ not in repr(item):
            raise ValueError("[Test] Wrong report representation: " + repr(item))


def water_fluid(density):
    return simulation.SinglePhaseFluid(
        [simulation.Phase.water],
        [simulation.FluidComponent("water", 0.018)],
        reference_density=density,
        reference_viscosity=1e-3,
        compressibility=1e-9,
        viscosibility=0.0,
        reference_pressure=1e5,
    )


def water_flow(density):
    flow = simulation.SinglePhaseFlow()
    flow.set_fluid(water_fluid(density))
    return flow


def churn_memory():
    # Reuse the freed memory so that a dangling object would read garbage
    gc.collect()
    return [bytearray(64) for _ in range(100000)]


def check_shared_parts_outlive_changes(problem):
    """The flow, fluid and initial condition returned by a problem created in
    C++ (loaded or cloned) stay valid after the builder replaces or removes
    them, and keep their values"""
    builder = simulation.PhysicalProblemBuilder(problem)
    flow = problem.flow()
    fluid = problem.fluid()
    flow_fluid = flow.fluid()
    condition_id, condition = next(iter(problem.initial_conditions().items()))
    for density in range(50):
        builder.set_flow(water_flow(float(density)))
    builder.remove_initial_condition(condition_id)
    junk = churn_memory()
    if not flow.has_fluid() or flow.type_name() != "SinglePhaseFlow":
        raise ValueError("[Test] The flow should outlive set_flow")
    for item in (fluid, flow_fluid, flow.fluid()):
        if item.reference_density() != 1000.0 or item.phases() != [
            simulation.Phase.water
        ]:
            raise ValueError("[Test] The fluid should outlive set_flow")
    if condition.pressure() != 1.5e7 or condition.temperature() != 320.0:
        raise ValueError("[Test] The initial condition should outlive its removal")
    if problem.fluid().reference_density() != 49.0:
        raise ValueError("[Test] The problem should return its new fluid")
    if problem.initial_conditions():
        raise ValueError("[Test] The initial condition should be removed")
    del junk


def test_shared_parts_lifetime():
    problem = simulation.PhysicalProblem()
    builder = simulation.PhysicalProblemBuilder(problem)
    builder.set_flow(water_flow(1000.0))
    builder.add_initial_condition(
        simulation.UniformInitialCondition([], 1.5e7, temperature=320.0)
    )
    with tempfile.TemporaryDirectory() as directory:
        filename = os.path.join(directory, "shared." + problem.native_extension())
        loaded = save_and_reload(problem, filename)
    check_shared_parts_outlive_changes(loaded)
    check_shared_parts_outlive_changes(problem.clone())
    check_shared_parts_outlive_changes(problem)

    flow = water_flow(800.0)
    fluid = flow.fluid()
    flow.set_fluid(water_fluid(700.0))
    junk = churn_memory()
    if fluid.reference_density() != 800.0 or flow.fluid().reference_density() != 700.0:
        raise ValueError("[Test] The fluid of a flow should outlive set_fluid")
    del junk
    for method in (
        simulation.PhysicalProblem.flow,
        simulation.PhysicalProblem.fluid,
        simulation.PhysicalProblem.initial_condition,
        simulation.PhysicalProblem.initial_conditions,
        simulation.FlowModel.fluid,
    ):
        if "shared" not in method.__doc__:
            raise ValueError("[Test] " + method.__name__ + " should say it is shared")
    if "PhysicalProblemBuilder.set_flow" not in simulation.PhysicalProblem.flow.__doc__:
        raise ValueError("[Test] flow should say how to change the flow")


def powers_of(source):
    return [(value.time, value.power) for value in source.powers]


def rates_of(source):
    return [(step.time, step.rate) for step in source.rates]


def test_heat_sources():
    block_id = opengeode.uuid()
    source = simulation.HeatSource(
        name="canister",
        block=block_id,
        powers=[
            simulation.TimedPower(time=0.0, power=1837.0),
            simulation.TimedPower(time=3.15e7, power=1545.0),
        ],
    )
    if source.block != block_id or powers_of(source) != [(0.0, 1837.0), (3.15e7, 1545.0)]:
        raise ValueError("[Test] Wrong HeatSource fields")
    # Vector fields are copies: changing the returned list does not change the
    # source, assigning the field does
    source.powers.append(simulation.TimedPower(4e7, 1.0))
    source.powers[0].power = 1.0
    if powers_of(source) != [(0.0, 1837.0), (3.15e7, 1545.0)]:
        raise ValueError("[Test] HeatSource.powers should be a copy")
    source.powers = [simulation.TimedPower(0.0, 1000.0), simulation.TimedPower(1e7, 900.0)]
    if powers_of(source) != [(0.0, 1000.0), (1e7, 900.0)]:
        raise ValueError("[Test] HeatSource.powers should be assignable")
    source.block = None
    if source.block is not None:
        raise ValueError("[Test] HeatSource.block should accept None")
    source.block = block_id
    problem = simulation.PhysicalProblem()
    builder = simulation.PhysicalProblemBuilder(problem)
    point = simulation.HeatSource("probe", None, [simulation.TimedPower(0.0, 150.0)])
    probe_id = builder.add_heat_source(heat_source=point)
    canister_id = builder.add_heat_source(heat_source=source)
    if not isinstance(probe_id, opengeode.uuid) or probe_id == canister_id:
        raise ValueError("[Test] add_heat_source should return a new uuid")
    copies = problem.heat_sources()
    if list(copies) != [probe_id, canister_id]:
        raise ValueError("[Test] heat_sources should be in insertion order")
    copies[probe_id].name = "changed"
    problem.heat_source(heat_source_id=probe_id).name = "changed"
    if [s.name for s in problem.heat_sources().values()] != ["probe", "canister"]:
        raise ValueError("[Test] heat_sources and heat_source should return copies")
    if "nb_heat_sources=2" not in repr(problem):
        raise ValueError("[Test] PhysicalProblem repr should count heat sources")
    reloaded = save_and_reload(problem, output_path("heat_sources.og_phpb"))
    sources = reloaded.heat_sources()
    if (
        list(sources) != [probe_id, canister_id]
        or sources[canister_id].block != block_id
        or powers_of(sources[canister_id]) != [(0.0, 1000.0), (1e7, 900.0)]
        or sources[probe_id].block is not None
    ):
        raise ValueError("[Test] Heat sources and their ids should round-trip")
    builder.remove_heat_source(heat_source_id=probe_id)
    if problem.heat_source(canister_id).name != "canister" or list(
        problem.heat_sources()
    ) != [canister_id]:
        raise ValueError("[Test] remove_heat_source should keep the other ids")
    for call in (
        lambda: builder.remove_heat_source(heat_source_id=probe_id),
        lambda: problem.heat_source(heat_source_id=probe_id),
    ):
        try:
            call()
            raise ValueError("[Test] A removed heat source should not be found")
        except opengeode.OpenGeodeDataError:
            pass


def test_source_term_schedule():
    source = simulation.SourceTerm(
        well="injector",
        component="water",
        rates=[
            simulation.RateStep(time=0.0, rate=10.0),
            simulation.RateStep(time=30.0, rate=0.0),
        ],
    )
    if hasattr(source, "rate"):
        raise ValueError("[Test] SourceTerm.rate is replaced by rates")
    # Vector fields are copies, as for HeatSource.powers
    source.rates.append(simulation.RateStep(40.0, 5.0))
    source.rates[0].rate = 1.0
    if rates_of(source) != [(0.0, 10.0), (30.0, 0.0)]:
        raise ValueError("[Test] SourceTerm.rates should be a copy")
    source.rates = source.rates + [simulation.RateStep(40.0, 5.0)]
    problem = simulation.PhysicalProblem()
    source_id = simulation.PhysicalProblemBuilder(problem).add_source_term(source)
    reloaded = save_and_reload(problem, output_path("source_schedule.og_phpb"))
    for copy in (problem.source_term(source_id), reloaded.source_term(source_id)):
        if rates_of(copy) != [(0.0, 10.0), (30.0, 0.0), (40.0, 5.0)]:
            raise ValueError("[Test] Wrong SourceTerm schedule")


def test_item_ids():
    """Ids stay valid when another item is removed, in every collection"""
    problem = simulation.PhysicalProblem()
    builder = simulation.PhysicalProblemBuilder(problem)
    materials = []
    for name in ("first", "second", "third"):
        material = simulation.Material()
        material.name = name
        materials.append(builder.add_material(material))
    conditions = [
        builder.add_initial_condition(
            simulation.UniformInitialCondition([], pressure)
        )
        for pressure in (1e5, 2e5, 3e5)
    ]
    sources = [
        builder.add_source_term(simulation.SourceTerm(well, "water", [simulation.RateStep(0.0, 1.0)]))
        for well in ("a", "b", "c")
    ]
    builder.remove_material(material_id=materials[1])
    builder.remove_initial_condition(initial_condition_id=conditions[1])
    builder.remove_source_term(source_term_id=sources[1])
    if list(problem.materials()) != [materials[0], materials[2]] or (
        problem.material(material_id=materials[2]).name != "third"
    ):
        raise ValueError("[Test] Removing a material should keep the other ids")
    if list(problem.initial_conditions()) != [conditions[0], conditions[2]] or (
        problem.initial_condition(conditions[2]).pressure() != 3e5
    ):
        raise ValueError("[Test] Removing a condition should keep the other ids")
    if list(problem.source_terms()) != [sources[0], sources[2]] or (
        problem.source_term(source_term_id=sources[2]).well != "c"
    ):
        raise ValueError("[Test] Removing a source term should keep the other ids")
    renamed = simulation.Material()
    renamed.name = "renamed"
    builder.set_material(material_id=materials[0], material=renamed)
    if list(problem.materials()) != [materials[0], materials[2]] or (
        problem.material(materials[0]).name != "renamed"
    ):
        raise ValueError("[Test] set_material should keep the material position")


if __name__ == "__main__":
    simulation.OpenGeodeGeosciencesSimulationLibrary.initialize()
    test_heat_sources()
    test_source_term_schedule()
    test_item_ids()
    test_dead_oil_roundtrip()
    test_single_phase_problem()
    test_co2_brine_fluid()
    test_solid_mechanics()
    test_poromechanics()
    test_simulation_report()
    test_shared_parts_lifetime()
