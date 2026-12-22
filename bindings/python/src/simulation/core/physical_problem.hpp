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

#include <geode/geosciences/simulation/core/flow_model.hpp>
#include <geode/geosciences/simulation/core/fluid.hpp>
#include <geode/geosciences/simulation/core/heat_source.hpp>
#include <geode/geosciences/simulation/core/initial_condition.hpp>
#include <geode/geosciences/simulation/core/material.hpp>
#include <geode/geosciences/simulation/core/physical_problem.hpp>
#include <geode/geosciences/simulation/core/schedule.hpp>
#include <geode/geosciences/simulation/core/solver_options.hpp>
#include <geode/geosciences/simulation/core/source_term.hpp>

namespace geode
{
    namespace detail
    {
        /// Copies of the items of a problem collection, in insertion order
        template < typename Value, typename Items >
        pybind11::typing::Dict< uuid, Value > problem_items_dict(
            const Items& items )
        {
            pybind11::typing::Dict< uuid, Value > result;
            for( const auto& [item_id, item] : items )
            {
                result[pybind11::cast(
                    item_id, pybind11::return_value_policy::copy )] =
                    pybind11::cast( item, pybind11::return_value_policy::copy );
            }
            return result;
        }

        inline std::shared_ptr< const InitialCondition >
            shared_initial_condition( const PhysicalProblem& problem,
                const uuid& initial_condition_id )
        {
            const auto& conditions = problem.initial_conditions();
            const auto condition = conditions.find( initial_condition_id );
            if( condition != conditions.end() )
            {
                return condition->second;
            }
            // Raises the data error of an unknown id
            geode_unused( problem.initial_condition( initial_condition_id ) );
            return nullptr;
        }
    } // namespace detail

    void define_physical_problem( pybind11::module& module )
    {
        pybind11::class_< PhysicalProblem, Identifier, pybind11::smart_holder >(
            module, "PhysicalProblem", DOC( PhysicalProblem ) )
            .def( pybind11::init<>(), DOC( PhysicalProblem, PhysicalProblem ) )
            .def(
                "__repr__",
                []( const PhysicalProblem& problem ) {
                    return identifier_repr( problem, "PhysicalProblem",
                        { { "has_flow", python_repr( problem.has_flow() ) },
                            { "nb_materials",
                                python_repr( problem.materials().size() ) },
                            { "nb_initial_conditions",
                                python_repr(
                                    problem.initial_conditions().size() ) },
                            { "nb_source_terms",
                                python_repr( problem.source_terms().size() ) },
                            { "nb_heat_sources",
                                python_repr(
                                    problem.heat_sources().size() ) } } );
                },
                "Return an unambiguous description of the problem: its id, "
                "its name if it has one, whether it has a flow and its "
                "numbers of materials, initial conditions, source terms and "
                "heat sources" )
            .def( "clone", &PhysicalProblem::clone,
                DOC( PhysicalProblem, clone ) )
            .def_static( "native_extension_static",
                &PhysicalProblem::native_extension_static,
                DOC( PhysicalProblem, native_extension_static ) )
            .def( "native_extension", &PhysicalProblem::native_extension,
                DOC( PhysicalProblem, native_extension ) )
            .def( "model_id", &PhysicalProblem::model_id,
                DOC( PhysicalProblem, model_id ) )
            .def( "has_flow", &PhysicalProblem::has_flow,
                DOC( PhysicalProblem, has_flow ) )
            .def( "flow", &PhysicalProblem::shared_flow,
                DOC( PhysicalProblem,
                    shared_flow ) "\n\nDo not modify it (set_fluid would "
                                  "change the fluid of the problem and of "
                                  "every problem sharing it): replace it with "
                                  "PhysicalProblemBuilder.set_flow" )
            .def( "fluid", &PhysicalProblem::shared_fluid,
                DOC( PhysicalProblem, shared_fluid ) )
            .def( "thermal", &PhysicalProblem::thermal,
                DOC( PhysicalProblem, thermal ) )
            .def( "solid_mechanics", &PhysicalProblem::solid_mechanics,
                DOC( PhysicalProblem, solid_mechanics ) )
            .def(
                "materials",
                []( const PhysicalProblem& problem ) {
                    return detail::problem_items_dict< Material >(
                        problem.materials() );
                },
                "Return a dict of copies of the Materials by id, in insertion "
                "order; the laws they refer to are shared with the problem" )
            .def(
                "material",
                []( const PhysicalProblem& problem, const uuid& material_id ) {
                    return problem.material( material_id );
                },
                pybind11::arg( "material_id" ),
                "Return a copy of the Material of the given id; the laws it "
                "refers to are shared with the problem. Raise "
                "OpenGeodeDataError if no material has this id" )
            .def(
                "initial_conditions",
                []( const PhysicalProblem& problem ) {
                    return detail::problem_items_dict< InitialCondition >(
                        problem.initial_conditions() );
                },
                "Return a dict of the initial conditions by id, in insertion "
                "order, shared with the problem: they stay valid after their "
                "removal or the destruction of the problem" )
            .def( "initial_condition", &detail::shared_initial_condition,
                pybind11::arg( "initial_condition_id" ),
                "Return the initial condition of the given id, shared with "
                "the problem: it stays valid after its removal or the "
                "destruction of the problem. Raise OpenGeodeDataError if no "
                "initial condition has this id" )
            .def(
                "source_terms",
                []( const PhysicalProblem& problem ) {
                    return detail::problem_items_dict< SourceTerm >(
                        problem.source_terms() );
                },
                "Return a dict of copies of the SourceTerms by id, in "
                "insertion order" )
            .def(
                "source_term",
                []( const PhysicalProblem& problem,
                    const uuid& source_term_id ) {
                    return problem.source_term( source_term_id );
                },
                pybind11::arg( "source_term_id" ),
                "Return a copy of the SourceTerm of the given id. Raise "
                "OpenGeodeDataError if no source term has this id" )
            .def(
                "heat_sources",
                []( const PhysicalProblem& problem ) {
                    return detail::problem_items_dict< HeatSource >(
                        problem.heat_sources() );
                },
                "Return a dict of copies of the HeatSources by id, in "
                "insertion order" )
            .def(
                "heat_source",
                []( const PhysicalProblem& problem,
                    const uuid& heat_source_id ) {
                    return problem.heat_source( heat_source_id );
                },
                pybind11::arg( "heat_source_id" ),
                "Return a copy of the HeatSource of the given id. Raise "
                "OpenGeodeDataError if no heat source has this id" )
            .def( "schedule", &PhysicalProblem::schedule,
                DOC( PhysicalProblem, schedule ) "\n\nReturned as a copy." )
            .def( "output", &PhysicalProblem::output,
                DOC( PhysicalProblem, output ) "\n\nReturned as a copy." )
            .def( "gravity", &PhysicalProblem::gravity,
                DOC( PhysicalProblem, gravity ) )
            .def( "solver_options", &PhysicalProblem::solver_options,
                pybind11::return_value_policy::reference_internal,
                DOC( PhysicalProblem, solver_options ) );
    }
} // namespace geode
