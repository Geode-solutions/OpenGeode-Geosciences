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

"""The simulation catalogue: the simulations a PhysicalProblem can describe,
the simulation of a problem, and the simulators and parameters registered by
the simulator libraries (none with OpenGeode-Geosciences alone)."""

import geode_test_env

import opengeode
import opengeode_geosciences_py_simulation as simulation

SIMULATIONS = [
    ("single_phase_flow", "single_phase", False, False),
    ("thermal_single_phase_flow", "single_phase", True, False),
    ("multiphase_flow", "multiphase", False, False),
    ("thermal_multiphase_flow", "multiphase", True, False),
    ("solid_mechanics", "none", False, True),
    ("poromechanics", "single_phase", False, True),
    ("thermal_poromechanics", "single_phase", True, True),
    ("multiphase_poromechanics", "multiphase", False, True),
    ("thermal_multiphase_poromechanics", "multiphase", True, True),
]


def check(condition, message):
    if not condition:
        raise ValueError(f"[Test] {message}")


def check_raises(function, error, message):
    try:
        function()
    except error:
        return
    except Exception as other:
        raise ValueError(
            f"[Test] {message} should raise {error.__name__}, not "
            f"{type(other).__name__}: {other}"
        )
    raise ValueError(f"[Test] {message} should raise {error.__name__}")


def test_enums():
    expected = {
        simulation.SimulationFlow: ["none", "single_phase", "multiphase"],
        simulation.ParameterGroup: [
            "physical_properties",
            "boundary_conditions",
            "time_and_outputs",
            "simulator_parameters",
        ],
        simulation.ParameterItem: [
            "none",
            "material",
            "initial_condition",
            "component",
            "pvt_table",
            "relative_permeability_table",
            "capillary_pressure_table",
            "source_term",
            "heat_source",
        ],
        simulation.ParameterTarget: ["problem", "block_property", "surface_property"],
        simulation.ParameterValueType: [
            "boolean",
            "integer",
            "number",
            "string",
            "vector3",
            "scalar_or_vector3",
        ],
    }
    for enum_class, names in expected.items():
        check([member.name for member in enum_class] == names, enum_class.__name__)
        for name in names:
            check(not hasattr(simulation, name), f"{name} should not be exported")


def test_simulations():
    descriptions = simulation.simulations()
    check(isinstance(descriptions, list), "simulations returns a list")
    check(len(descriptions) == 9, "9 simulations")
    for description, (name, flow, thermal, mechanics) in zip(descriptions, SIMULATIONS):
        check(description.name == name, f"simulation name {description.name}")
        check(description.flow == simulation.SimulationFlow[flow], f"{name} flow")
        check(description.thermal is thermal, f"{name} thermal")
        check(description.mechanics is mechanics, f"{name} mechanics")
        found = simulation.simulation_description(name=name)
        check(
            (found.name, found.flow, found.thermal, found.mechanics)
            == (description.name, description.flow, thermal, mechanics),
            f"simulation_description({name})",
        )
    check(
        repr(simulation.simulation_description("thermal_poromechanics"))
        == "SimulationDescription(name='thermal_poromechanics', "
        "flow=SimulationFlow.single_phase, thermal=True, mechanics=True)",
        repr(simulation.simulation_description("thermal_poromechanics")),
    )
    check_raises(
        lambda: simulation.simulation_description("nope"),
        opengeode.OpenGeodeDataError,
        "simulation of an unknown name",
    )


def water():
    return simulation.SinglePhaseFluid(
        phases=[simulation.Phase.water],
        components=[simulation.FluidComponent("water", 0.018)],
        reference_density=1000.0,
        reference_viscosity=1e-3,
        compressibility=1e-9,
        viscosibility=0.0,
        reference_pressure=1e5,
    )


def problem_with(flow=None, fluid=True, thermal=False, mechanics=False):
    problem = simulation.PhysicalProblem()
    builder = simulation.PhysicalProblemBuilder(problem=problem)
    if flow is not None:
        if fluid:
            flow.set_fluid(fluid=water())
        builder.set_flow(flow=flow)
    if thermal:
        builder.set_thermal(thermal=simulation.ThermalParameters(300.0))
    if mechanics:
        builder.set_solid_mechanics(
            mechanics=simulation.SolidMechanics(
                simulation.SolidMechanicsLaw.linear_elastic_isotropic
            )
        )
    return problem


def test_simulation_of():
    check(
        simulation.simulation_of(problem=problem_with(simulation.SinglePhaseFlow()))
        == "single_phase_flow",
        "simulation_of a single phase problem",
    )
    check(
        simulation.simulation_of(simulation.PhysicalProblem()) is None,
        "simulation_of an empty problem",
    )
    cases = [
        (problem_with(simulation.SinglePhaseFlow(), thermal=True), "thermal_single_phase_flow"),
        (
            problem_with(simulation.MultiphaseFlow(simulation.CompositionBasis.mass)),
            "multiphase_flow",
        ),
        (problem_with(mechanics=True), "solid_mechanics"),
        (problem_with(simulation.SinglePhaseFlow(), mechanics=True), "poromechanics"),
        (
            problem_with(
                simulation.MultiphaseFlow(simulation.CompositionBasis.mole),
                thermal=True,
                mechanics=True,
            ),
            "thermal_multiphase_poromechanics",
        ),
        # A flow without fluid, or thermal parameters without flow
        (problem_with(simulation.SinglePhaseFlow(), fluid=False), None),
        (problem_with(thermal=True), None),
        (problem_with(thermal=True, mechanics=True), None),
    ]
    for problem, expected in cases:
        check(
            simulation.simulation_of(problem) == expected,
            f"simulation_of should be {expected}, not {simulation.simulation_of(problem)}",
        )


def test_simulators():
    # Only OpenGeode-Geosciences is imported: no simulator is registered
    for name, _, _, _ in SIMULATIONS:
        check(simulation.simulators(simulation_name=name) == [], f"simulators({name})")
    check_raises(
        lambda: simulation.simulators("nope"),
        opengeode.OpenGeodeDataError,
        "simulators of an unknown simulation",
    )
    check_raises(
        lambda: simulation.simulation_parameters(
            simulator="nope", simulation_name="poromechanics"
        ),
        opengeode.OpenGeodeDataError,
        "simulation_parameters of an unknown simulator",
    )
    check_raises(
        lambda: simulation.simulation_parameters("nope", "nope"),
        opengeode.OpenGeodeDataError,
        "simulation_parameters of an unknown simulator and simulation",
    )


READ_ONLY_FIELDS = {
    simulation.SimulationDescription: ["name", "flow", "thermal", "mechanics"],
    simulation.ParameterBound: ["value", "inclusive"],
    simulation.ParameterOption: ["value", "parameters"],
    simulation.ParameterDescription: [
        "name",
        "item",
        "target",
        "group",
        "mandatory",
        "value_type",
        "is_list",
        "default_value",
        "options",
        "minimum",
        "maximum",
        "unit",
        "description",
    ],
}


def test_read_only_classes():
    for cls, fields in READ_ONLY_FIELDS.items():
        check(cls.__doc__ and cls.__doc__.strip(), f"{cls.__name__} has no docstring")
        for field in fields:
            member = vars(cls).get(field)
            check(isinstance(member, property), f"{cls.__name__}.{field} is a property")
            check(member.fset is None, f"{cls.__name__}.{field} is read-only")
            check(
                member.__doc__ and member.__doc__.strip(),
                f"{cls.__name__}.{field} has no docstring",
            )
        check_raises(cls, TypeError, f"{cls.__name__}() without constructor")
    # A value: a bool, an int, a float, a str, a list of 3 floats, or a list
    # of floats or of ints (list default); None when there is no default value
    value_types = (
        'bool | int | float | str | typing.Annotated[list[float], "FixedSize(3)"]'
        " | list[float] | list[int]"
    )
    default_doc = simulation.ParameterDescription.default_value.fget.__doc__
    check(value_types + " | None" in default_doc, default_doc)
    value_doc = simulation.ParameterOption.value.fget.__doc__
    check(value_types in value_doc and "None" not in value_doc, value_doc)
    bound_doc = simulation.ParameterDescription.minimum.fget.__doc__
    check(".ParameterBound | None" in bound_doc, bound_doc)
    options_doc = simulation.ParameterDescription.options.fget.__doc__
    check(".ParameterOption]" in options_doc, options_doc)
    nested_doc = simulation.ParameterOption.parameters.fget.__doc__
    check(".ParameterDescription]" in nested_doc, nested_doc)
    item_doc = simulation.ParameterDescription.item.fget.__doc__
    check(".ParameterItem" in item_doc, item_doc)


def test_registration_side_not_bound():
    for name in [
        "SimulatorDescription",
        "SimulatorDescriptionFactory",
        "find_parameter",
        "remove_parameter",
        "remove_option",
    ]:
        check(not hasattr(simulation, name), f"{name} is C++ registration only")


if __name__ == "__main__":
    simulation.OpenGeodeGeosciencesSimulationLibrary.initialize()
    test_enums()
    test_simulations()
    test_simulation_of()
    test_simulators()
    test_read_only_classes()
    test_registration_side_not_bound()
