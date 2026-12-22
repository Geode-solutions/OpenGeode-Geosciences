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

"""The openCSMP simulators (BRepCsmpSimulator, StructuralModelCsmpSimulator):
classes, supported simulations, parameters and checks. They do not run
openCSMP."""

import geode_test_env

import opengeode
import opengeode_geosciences_py_explicit as explicit
import opengeode_geosciences_py_simulation as simulation

SIMULATORS = {
    "BRepCsmpSimulator": (simulation.BRepSimulator, opengeode.BRep),
    "StructuralModelCsmpSimulator": (
        simulation.StructuralModelSimulator,
        explicit.StructuralModel,
    ),
}
SUPPORTED = [
    simulation.Simulation.single_phase_flow,
    simulation.Simulation.solid_mechanics,
    simulation.Simulation.poromechanics,
]


def check(condition, message):
    if not condition:
        raise ValueError(f"[Test] {message}")


def search_parameter(parameters, name):
    for parameter in parameters:
        if parameter.name == name:
            return parameter
        for option in parameter.options:
            nested = search_parameter(option.parameters, name)
            if nested is not None:
                return nested
    return None


def water_flow():
    flow = simulation.SinglePhaseFlow()
    flow.set_fluid(
        simulation.SinglePhaseFluid(
            [simulation.Phase.water],
            [simulation.FluidComponent("water", 0.018)],
            reference_density=1000.0,
            reference_viscosity=1e-3,
            compressibility=1e-9,
            viscosibility=0.0,
            reference_pressure=1e5,
        )
    )
    return flow


def single_phase_problem():
    problem = simulation.PhysicalProblem()
    builder = simulation.PhysicalProblemBuilder(problem)
    builder.set_flow(water_flow())
    rock = simulation.Material()
    rock.name = "rock"
    rock.porosity = 0.2
    rock.permeability = [1e-13, 1e-13, 1e-13]
    builder.add_material(rock)
    builder.add_initial_condition(simulation.UniformInitialCondition([], 1.5e7))
    builder.set_schedule(simulation.Schedule(0.0, 100.0, 10.0))
    builder.set_gravity(opengeode.Vector3D([0.0, 0.0, 0.0]))
    return problem


def dead_oil_problem():
    oil_table = simulation.HydrocarbonPvtTable()
    oil_table.phase = simulation.Phase.oil
    oil_table.pressures = [1e6, 2e7]
    oil_table.formation_volume_factors = [1.2, 1.1]
    oil_table.viscosities = [2e-3, 1e-3]
    water_pvt = simulation.WaterPvt()
    water_pvt.reference_pressure = 1e7
    water_pvt.formation_volume_factor = 1.02
    water_pvt.compressibility = 0.0
    water_pvt.viscosity = 5e-4
    phases = [simulation.Phase.oil, simulation.Phase.water]
    fluid = simulation.DeadOilFluid(
        phases,
        [
            simulation.FluidComponent("oil", 0.2),
            simulation.FluidComponent("water", 0.018),
        ],
        [800.0, 1000.0],
        [oil_table],
        water_pvt,
    )
    rock = simulation.Material()
    rock.name = "rock"
    rock.porosity = 0.2
    rock.permeability = [1e-13, 1e-13, 1e-13]
    rock.relative_permeability = simulation.BrooksCoreyRelativePermeability(
        phases, [0.0, 0.0], [2.0, 2.0], [1.0, 1.0]
    )
    problem = simulation.PhysicalProblem()
    builder = simulation.PhysicalProblemBuilder(problem)
    flow = simulation.MultiphaseFlow(simulation.CompositionBasis.mass)
    flow.set_fluid(fluid)
    builder.set_flow(flow)
    builder.add_material(rock)
    builder.add_initial_condition(
        simulation.UniformInitialCondition([], 1e7, None, [0.8, 0.2])
    )
    builder.set_gravity(opengeode.Vector3D([0.0, 0.0, 0.0]))
    builder.set_schedule(simulation.Schedule(0.0, 100.0, 10.0))
    return problem


def simulator_issues(report):
    return report.stage_issues(stage=simulation.SimulationCheckStage.simulator)


def check_refused(report, subject, fragment, what):
    check(not report.is_simulable(), f"{what} should be refused: {report}")
    check(report.simulator() == "CSMP", f"{what} report simulator")
    issues = [
        issue
        for issue in simulator_issues(report)
        if issue.subject == subject and issue.is_error()
    ]
    check(len(issues) == 1, f"{what}: one {subject} simulator error: {report}")
    check(fragment in issues[0].message, f"{what}: {issues[0].message}")


def test_classes():
    for name, (base, model) in SIMULATORS.items():
        cls = getattr(simulation, name, None)
        check(cls is not None, f"{name} is bound")
        check(cls.__module__ == simulation.__name__, f"{name} module")
        check(issubclass(cls, base), f"{name} derives from {base.__name__}")
        doc = cls.__doc__
        check("openCSMP" in doc and "not run openCSMP" in doc, f"{name} docstring")
        check(
            ("StructuralModel is checked as its BRep" in doc)
            == (model is explicit.StructuralModel),
            f"{name} docstring on the StructuralModel",
        )
        init_doc = cls.__init__.__doc__
        signature = f"__init__(self: {simulation.__name__}.{name}) -> None"
        check(
            init_doc.splitlines()[0] == signature,
            f"{name}.__init__ signature: {init_doc.splitlines()[0]}",
        )
        check("abstract" not in init_doc, f"{name}.__init__ is not the abstract one")
        simulator = cls()
        check(isinstance(simulator, base), f"{name}() is a {base.__name__}")
        check(
            simulator.supported_simulations() == SUPPORTED,
            f"{name} supported simulations: {simulator.supported_simulations()}",
        )
    check(
        not issubclass(
            simulation.StructuralModelCsmpSimulator, simulation.BRepCsmpSimulator
        )
        and not issubclass(
            simulation.BRepCsmpSimulator, simulation.StructuralModelSimulator
        ),
        "the BRep and StructuralModel simulators are unrelated",
    )


def test_abstract_bases_point_to_csmp():
    for name, (base, _) in SIMULATORS.items():
        try:
            base()
        except TypeError as error:
            check(name in str(error), f"{base.__name__}() message: {error}")
        else:
            raise ValueError(f"[Test] {base.__name__}() should raise TypeError")
        check(name in base.__doc__, f"{base.__name__} docstring names {name}")


def test_parameters():
    for name in SIMULATORS:
        simulator = getattr(simulation, name)()
        # Must not raise for any simulation, supported or not
        for description in simulation.simulations():
            parameters = simulator.parameters(simulation=description)
            check(
                all(
                    parameter.item != simulation.ParameterItem.source_term
                    for parameter in parameters
                ),
                f"{name}: no source term parameter for {description.type.name}",
            )
            growth = search_parameter(parameters, "time_step/growth_factor")
            check(
                growth is not None
                and growth.group == simulation.ParameterGroup.simulator_parameters
                and growth.target == simulation.ParameterTarget.problem
                and growth.default_value == 2.0
                and growth.minimum.value == 1.0
                and growth.minimum.inclusive,
                f"{name}: time_step/growth_factor of {description.type.name}",
            )
            coupled = (
                description.flow != simulation.SimulationFlow.none
                and description.mechanics
            )
            check(
                (search_parameter(parameters, "coupling") is not None) == coupled,
                f"{name}: coupling only with flow and mechanics ({description.type.name})",
            )
        poromechanics = simulator.parameters(
            simulation.simulation_description(simulation.Simulation.poromechanics)
        )
        coupling = search_parameter(poromechanics, "coupling")
        check(
            coupling.default_value == "monolithic"
            and [option.value for option in coupling.options]
            == ["monolithic", "fixed_stress"],
            f"{name}: coupling options",
        )
        check(
            [parameter.name for parameter in coupling.options[1].parameters]
            == ["coupling/tolerance", "coupling/max_iterations"],
            f"{name}: fixed-stress parameters",
        )
        tolerance = search_parameter(poromechanics, "coupling/tolerance")
        max_iterations = search_parameter(poromechanics, "coupling/max_iterations")
        check(tolerance.default_value == 1e-8, f"{name}: coupling/tolerance")
        check(
            max_iterations.default_value == 100
            and max_iterations.value_type == simulation.ParameterValueType.integer,
            f"{name}: coupling/max_iterations",
        )


def test_refused_source_term():
    problem = single_phase_problem()
    simulation.PhysicalProblemBuilder(problem).add_source_term(
        simulation.SourceTerm("injector", "water", [simulation.RateStep(0.0, 1.0)])
    )
    check(
        simulation.simulation_of(problem) is simulation.Simulation.single_phase_flow,
        "the source term problem is a single_phase_flow",
    )
    report = simulation.BRepCsmpSimulator().check(
        model=opengeode.BRep(), problem=problem
    )
    check_refused(report, "Source terms", "not supported by CSMP", "A source term")


def test_refused_thermal():
    problem = single_phase_problem()
    simulation.PhysicalProblemBuilder(problem).set_thermal(
        simulation.ThermalParameters(300.0)
    )
    report = simulation.BRepCsmpSimulator().check(opengeode.BRep(), problem)
    check_refused(report, "Thermal parameters", "not supported by CSMP", "Thermal")
    check_refused(
        report, "Simulation", "thermal_single_phase_flow is not supported", "Thermal"
    )


def test_unsupported_simulation():
    problem = dead_oil_problem()
    check(
        simulation.simulation_of(problem) is simulation.Simulation.multiphase_flow,
        "the dead oil problem is a multiphase_flow",
    )
    report = simulation.BRepCsmpSimulator().check(opengeode.BRep(), problem)
    check_refused(
        report,
        "Simulation",
        "multiphase_flow is not supported by CSMP yet, only "
        + ", ".join(supported.name for supported in SUPPORTED),
        "multiphase_flow",
    )


def test_invalid_solver_option():
    problem = single_phase_problem()
    simulation.PhysicalProblemBuilder(problem).set_solver_option(
        "csmp", "time_step/growth_factor", "0.5"
    )
    report = simulation.BRepCsmpSimulator().check(opengeode.BRep(), problem)
    check_refused(report, "Solver options", "growth_factor", "A growth factor below 1")


def test_structural_model_check():
    simulator = simulation.StructuralModelCsmpSimulator()
    report = simulator.check(
        model=explicit.StructuralModel(), problem=single_phase_problem()
    )
    check(
        not report.is_simulable() and report.simulator() == "CSMP",
        f"A StructuralModel without Blocks should not be simulable: {report}",
    )
    refused = single_phase_problem()
    simulation.PhysicalProblemBuilder(refused).add_source_term(
        simulation.SourceTerm("injector", "water", [simulation.RateStep(0.0, 1.0)])
    )
    check_refused(
        simulator.check(explicit.StructuralModel(), refused),
        "Source terms",
        "not supported by CSMP",
        "A StructuralModel source term",
    )


if __name__ == "__main__":
    simulation.OpenGeodeGeosciencesSimulationLibrary.initialize()
    test_classes()
    test_abstract_bases_point_to_csmp()
    test_parameters()
    test_refused_source_term()
    test_refused_thermal()
    test_unsupported_simulation()
    test_invalid_solver_option()
    test_structural_model_check()
