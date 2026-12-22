#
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

add_geode_library(
    NAME simulation
    FOLDER "geode/geosciences/simulation"
    SOURCES
        "builder/physical_problem_builder.cpp"
        "common.cpp"
        "core/bitsery_archive.cpp"
        "core/flow_model.cpp"
        "core/fluid.cpp"
        "core/heat_source.cpp"
        "core/initial_condition.cpp"
        "core/material.cpp"
        "core/physical_problem.cpp"
        "core/saturation_functions.cpp"
        "core/schedule.cpp"
        "core/solid_mechanics.cpp"
        "core/solver_options.cpp"
        "core/source_term.cpp"
        "core/thermal_parameters.cpp"
        "helpers/csmp_simulator.cpp"
        "helpers/detail/csmp_dead_oil.cpp"
        "helpers/detail/csmp_mechanics_boundaries.cpp"
        "helpers/detail/csmp_mesh.cpp"
        "helpers/detail/csmp_options.cpp"
        "helpers/internal/csmp_simulation_checker.cpp"
        "helpers/internal/physical_problem_blocks.cpp"
        "helpers/internal/problem_definition_checker.cpp"
        "helpers/internal/problem_properties_checker.cpp"
        "helpers/internal/problem_regions_checker.cpp"
        "helpers/internal/property_attribute_checker.cpp"
        "helpers/internal/simulation_checker_helpers.cpp"
        "helpers/simulation_catalog.cpp"
        "helpers/simulation_checker.cpp"
        "helpers/simulation_parameters.cpp"
        "helpers/simulation_report.cpp"
        "helpers/simulator.cpp"
        "io/geode/geode_physical_problem_input.cpp"
        "io/geode/geode_physical_problem_output.cpp"
        "io/physical_problem_input.cpp"
        "io/physical_problem_output.cpp"
    PUBLIC_HEADERS
        "builder/physical_problem_builder.hpp"
        "common.hpp"
        "core/bitsery_archive.hpp"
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
        "helpers/simulation_checker.hpp"
        "helpers/simulation_report.hpp"
        "helpers/simulator.hpp"
        "io/physical_problem_input.hpp"
        "io/physical_problem_output.hpp"
    ADVANCED_HEADERS
        "helpers/detail/csmp_dead_oil.hpp"
        "helpers/detail/csmp_mechanics_boundaries.hpp"
        "helpers/detail/csmp_mesh.hpp"
        "helpers/detail/csmp_options.hpp"
        "helpers/detail/linear_table.hpp"
        "io/geode/geode_physical_problem_input.hpp"
        "io/geode/geode_physical_problem_output.hpp"
    INTERNAL_HEADERS
        "helpers/internal/csmp_simulation_checker.hpp"
        "helpers/internal/physical_problem_blocks.hpp"
        "helpers/internal/simulation_checker_helpers.hpp"
    PUBLIC_DEPENDENCIES
        OpenGeode::basic
        OpenGeode::geometry
        OpenGeode::model
    PRIVATE_DEPENDENCIES
        ${PROJECT_NAME}::explicit
)
