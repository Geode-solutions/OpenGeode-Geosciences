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

#include <string>
#include <vector>

#include <absl/strings/str_cat.h>

#include <pybind11/pybind11.h>

#include <geode/model/representation/core/brep.hpp>

#include <geode/geosciences/explicit/representation/core/structural_model.hpp>

#include <geode/geosciences/simulation/core/physical_problem.hpp>
#include <geode/geosciences/simulation/helpers/simulator.hpp>

namespace geode
{
    namespace detail
    {
        // The generic message of document_missing_constructors sends to
        // functions returning an instance: none returns an abstract base
        template < typename Class >
        void document_abstract_constructor( Class& cls )
        {
            const auto name =
                cls.attr( "__name__" ).template cast< std::string >();
            const auto model = name.substr(
                0, name.size() - std::string{ "Simulator" }.size() );
            const auto message = absl::StrCat( name,
                " cannot be constructed directly: it is abstract, construct a "
                "simulator deriving from it (e.g. ",
                model, "CsmpSimulator, or the ", model,
                "GeosSimulator of opengeode_geosciencesio)" );
            const pybind11::cpp_function init(
                [message]( pybind11::detail::value_and_holder& ) {
                    throw pybind11::type_error( message );
                },
                pybind11::name( "__init__" ), pybind11::is_method( cls ),
                pybind11::detail::is_new_style_constructor(), message.c_str() );
            pybind11::setattr( cls, "__init__", init );
        }

        template < typename Model >
        void define_simulator(
            pybind11::module& module, const char* name, const char* model )
        {
            using SimulatorType = Simulator< Model >;
            pybind11::class_< SimulatorType > simulator( module, name,
                absl::StrCat( "Interface (abstract) of a simulator running "
                              "PhysicalProblems on a ",
                    model,
                    ": the simulations it supports, their parameters and the "
                    "check that it can run a problem on a model. It is the "
                    "base of the openCSMP simulator of this module (",
                    model,
                    "CsmpSimulator) and of the simulators of the simulator "
                    "libraries (opengeode_geosciencesio: the GEOS and OGS "
                    "simulators)" )
                    .c_str() );
            simulator
                .def(
                    "supported_simulations",
                    []( const SimulatorType& self ) {
                        const auto names = self.supported_simulations();
                        return std::vector< std::string >(
                            names.begin(), names.end() );
                    },
                    "Return the names of the simulations it can run (see "
                    "simulations())" )
                .def( "parameters", &SimulatorType::parameters,
                    pybind11::arg( "simulation" ),
                    "Return the ParameterDescriptions of the simulation (a "
                    "SimulationDescription, see simulation_description), in "
                    "the wizard order: the PhysicalProblem fields and the "
                    "model physical properties the simulation reads, as the "
                    "simulator restricts them, then its solver options (group "
                    "simulator_parameters), if any. Whether the simulator "
                    "supports the simulation is not checked: see "
                    "supported_simulations" )
                .def( "check", &SimulatorType::check, pybind11::arg( "model" ),
                    pybind11::arg( "problem" ),
                    pybind11::call_guard< pybind11::gil_scoped_release >(),
                    "Return the SimulationReport of every reason why the "
                    "simulator cannot run the problem on the model (errors) "
                    "and of what it would ignore or change (warnings). Data "
                    "issues are reported, not raised. Each call returns a new "
                    "report" );
            document_abstract_constructor( simulator );
        }
    } // namespace detail

    void define_simulator( pybind11::module& module )
    {
        detail::define_simulator< BRep >( module, "BRepSimulator", "BRep" );
        detail::define_simulator< StructuralModel >(
            module, "StructuralModelSimulator", "StructuralModel" );
    }
} // namespace geode
