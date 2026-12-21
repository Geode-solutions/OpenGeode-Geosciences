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

#pragma once

#include "../../docstrings.hpp"
#include <geode/bindings/python/doc.hpp>

#include <geode/basic/uuid.hpp>

#include <geode/geometry/vector.hpp>

#include <geode/geosciences/simulation/builder/physical_problem_builder.hpp>
#include <geode/geosciences/simulation/core/flow_model.hpp>
#include <geode/geosciences/simulation/core/heat_source.hpp>
#include <geode/geosciences/simulation/core/initial_condition.hpp>
#include <geode/geosciences/simulation/core/material.hpp>
#include <geode/geosciences/simulation/core/physical_problem.hpp>
#include <geode/geosciences/simulation/core/schedule.hpp>
#include <geode/geosciences/simulation/core/solid_mechanics.hpp>
#include <geode/geosciences/simulation/core/source_term.hpp>
#include <geode/geosciences/simulation/core/thermal_parameters.hpp>

namespace geode
{
    void define_physical_problem_builder( pybind11::module& module )
    {
        pybind11::class_< PhysicalProblemBuilder, IdentifierBuilder >(
            module, "PhysicalProblemBuilder", DOC( PhysicalProblemBuilder ) )
            .def( pybind11::init< PhysicalProblem& >(),
                pybind11::arg( "problem" ), pybind11::keep_alive< 1, 2 >(),
                DOC( PhysicalProblemBuilder,
                    PhysicalProblemBuilder ) ", which is kept alive by the "
                                             "builder" )
            .def( "copy", &PhysicalProblemBuilder::copy,
                pybind11::arg( "other" ), DOC( PhysicalProblemBuilder, copy ) )
            .def( "set_model_id", &PhysicalProblemBuilder::set_model_id,
                pybind11::arg( "model_id" ),
                DOC( PhysicalProblemBuilder, set_model_id ) )
            .def( "set_flow", &PhysicalProblemBuilder::set_flow,
                pybind11::arg( "flow" ),
                DOC( PhysicalProblemBuilder, set_flow ) )
            .def( "set_thermal", &PhysicalProblemBuilder::set_thermal,
                pybind11::arg( "thermal" ),
                DOC( PhysicalProblemBuilder, set_thermal ) )
            .def( "set_solid_mechanics",
                &PhysicalProblemBuilder::set_solid_mechanics,
                pybind11::arg( "mechanics" ),
                DOC( PhysicalProblemBuilder, set_solid_mechanics ) )
            .def( "remove_solid_mechanics",
                &PhysicalProblemBuilder::remove_solid_mechanics,
                DOC( PhysicalProblemBuilder, remove_solid_mechanics ) )
            .def( "add_material", &PhysicalProblemBuilder::add_material,
                pybind11::arg( "material" ),
                DOC( PhysicalProblemBuilder, add_material ) )
            .def( "set_material", &PhysicalProblemBuilder::set_material,
                pybind11::arg( "material_id" ), pybind11::arg( "material" ),
                DOC( PhysicalProblemBuilder, set_material ) )
            .def( "remove_material", &PhysicalProblemBuilder::remove_material,
                pybind11::arg( "material_id" ),
                DOC( PhysicalProblemBuilder, remove_material ) )
            .def( "add_initial_condition",
                &PhysicalProblemBuilder::add_initial_condition,
                pybind11::arg( "initial_condition" ),
                DOC( PhysicalProblemBuilder, add_initial_condition ) )
            .def( "remove_initial_condition",
                &PhysicalProblemBuilder::remove_initial_condition,
                pybind11::arg( "initial_condition_id" ),
                DOC( PhysicalProblemBuilder, remove_initial_condition ) )
            .def( "add_source_term", &PhysicalProblemBuilder::add_source_term,
                pybind11::arg( "source_term" ),
                DOC( PhysicalProblemBuilder, add_source_term ) )
            .def( "remove_source_term",
                &PhysicalProblemBuilder::remove_source_term,
                pybind11::arg( "source_term_id" ),
                DOC( PhysicalProblemBuilder, remove_source_term ) )
            .def( "add_heat_source", &PhysicalProblemBuilder::add_heat_source,
                pybind11::arg( "heat_source" ),
                DOC( PhysicalProblemBuilder, add_heat_source ) )
            .def( "remove_heat_source",
                &PhysicalProblemBuilder::remove_heat_source,
                pybind11::arg( "heat_source_id" ),
                DOC( PhysicalProblemBuilder, remove_heat_source ) )
            .def( "set_schedule", &PhysicalProblemBuilder::set_schedule,
                pybind11::arg( "schedule" ),
                DOC( PhysicalProblemBuilder, set_schedule ) )
            .def( "set_output", &PhysicalProblemBuilder::set_output,
                pybind11::arg( "output" ),
                DOC( PhysicalProblemBuilder, set_output ) )
            .def( "set_gravity", &PhysicalProblemBuilder::set_gravity,
                pybind11::arg( "gravity" ),
                DOC( PhysicalProblemBuilder, set_gravity ) )
            .def( "set_solver_option",
                &PhysicalProblemBuilder::set_solver_option,
                pybind11::arg( "simulator" ), pybind11::arg( "key" ),
                pybind11::arg( "value" ),
                DOC( PhysicalProblemBuilder, set_solver_option ) );
    }
} // namespace geode
