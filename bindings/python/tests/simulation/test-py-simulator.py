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

"""The simulator interface: BRepSimulator and StructuralModelSimulator are
abstract bases, bound for the openCSMP simulators of this module (see
test-py-csmp-simulator.py) and for the simulator classes of the simulator
libraries."""

import inspect

import geode_test_env

import opengeode
import opengeode_geosciences_py_explicit as explicit
import opengeode_geosciences_py_simulation as simulation

SIMULATORS = {
    "BRepSimulator": "BRep",
    "StructuralModelSimulator": "StructuralModel",
}
METHODS = {
    "supported_simulations": "(self: {cls}) -> list[{module}.Simulation]",
    "parameters": "(self: {cls}, simulation: {module}.SimulationDescription) -> list[{module}.ParameterDescription]",
    "check": "(self: {cls}, model: {model}, problem: {module}.PhysicalProblem) -> {module}.SimulationReport",
}


def check(condition, message):
    if not condition:
        raise ValueError(f"[Test] {message}")


def check_raises(function, error, message):
    try:
        function()
    except error as raised:
        return raised
    except Exception as other:
        raise ValueError(
            f"[Test] {message} should raise {error.__name__}, not "
            f"{type(other).__name__}: {other}"
        )
    raise ValueError(f"[Test] {message} should raise {error.__name__}")


def model_type_name(model):
    cls = getattr(opengeode, model, None) or getattr(explicit, model)
    return f"{cls.__module__}.{cls.__qualname__}"


def test_classes():
    for name in SIMULATORS:
        cls = getattr(simulation, name, None)
        check(inspect.isclass(cls), f"{name} is bound")
        check(cls.__module__ == simulation.__name__, f"{name} module")
        check("abstract" in cls.__doc__, f"{name} docstring says it is abstract")
    check(
        not issubclass(simulation.StructuralModelSimulator, simulation.BRepSimulator)
        and not issubclass(simulation.BRepSimulator, simulation.StructuralModelSimulator),
        "the two interfaces are unrelated",
    )


def test_no_constructor():
    for name in SIMULATORS:
        cls = getattr(simulation, name)
        error = check_raises(cls, TypeError, f"{name}()")
        message = str(error)
        check(
            message.startswith(f"{name} cannot be constructed directly"),
            f"{name}() message: {message}",
        )
        check("abstract" in message, f"{name}() message says it is abstract: {message}")
        check(
            "opengeode_geosciencesio" in message
            and name.replace("Simulator", "CsmpSimulator") in message,
            f"{name}() message points to the simulator classes: {message}",
        )
        check(
            message in cls.__init__.__doc__,
            f"{name}.__init__ docstring tells how to get an instance",
        )
        check(
            "Initialize self" not in cls.__init__.__doc__,
            f"{name}.__init__ has the generic docstring",
        )


def test_methods():
    for name, model in SIMULATORS.items():
        cls = getattr(simulation, name)
        for method, signature in METHODS.items():
            member = vars(cls).get(method)
            check(member is not None, f"{name}.{method} is bound")
            doc = member.__doc__
            expected = method + signature.format(
                cls=f"{simulation.__name__}.{name}",
                module=simulation.__name__,
                model=model_type_name(model),
            )
            check(
                doc.splitlines()[0] == expected,
                f"{name}.{method} signature: {doc.splitlines()[0]} != {expected}",
            )
            check(len(doc.splitlines()) > 2, f"{name}.{method} has a docstring")


def test_removed_names():
    # The catalogue test checks the removed registration names; the checker
    # base class is only reachable through the simulators now
    check(
        not hasattr(simulation, "SimulationChecker"),
        "SimulationChecker is not bound: use the check of a simulator",
    )


if __name__ == "__main__":
    test_classes()
    test_no_constructor()
    test_methods()
    test_removed_names()
