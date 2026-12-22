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


add_geode_python_binding(
    NAME "py_simulation"
    SOURCES
        "simulation.cpp"
        "builder/physical_problem_builder.hpp"
        "core/flow_model.hpp"
        "core/fluid.hpp"
        "core/heat_source.hpp"
        "core/initial_condition.hpp"
        "core/material.hpp"
        "core/physical_problem.hpp"
        "core/saturation_functions.hpp"
        "core/schedule.hpp"
        "core/solid_mechanics.hpp"
        "core/solver_options.hpp"
        "core/source_term.hpp"
        "core/thermal_parameters.hpp"
        "helpers/csmp_simulator.hpp"
        "helpers/simulation_catalog.hpp"
        "helpers/simulation_report.hpp"
        "helpers/simulator.hpp"
        "io/physical_problem.hpp"
    DEPENDENCIES
        ${PROJECT_NAME}::explicit
        ${PROJECT_NAME}::simulation
)
