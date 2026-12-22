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

#include <pybind11/pybind11.h>

#include <geode/model/representation/core/brep.hpp>

#include <geode/geosciences/explicit/representation/core/structural_model.hpp>

#include <geode/geosciences/simulation/core/physical_problem.hpp>
#include <geode/geosciences/simulation/helpers/csmp_simulator.hpp>

namespace geode
{
    namespace detail
    {
        constexpr auto CSMP_SIMULATOR_DOC =
            "openCSMP simulator: checks PhysicalProblems on the model, it does "
            "not run openCSMP (a separate library derives the simulator "
            "running it from this class). It supports single_phase_flow "
            "(isothermal, without source term), solid_mechanics (linear "
            "elasticity) and poromechanics. Its solver options, read in the "
            "\"csmp\" solver options of the problem, are listed by parameters "
            "(group simulator_parameters). supported_simulations, parameters "
            "and check, bound on the base class, give the CSMP ones: check "
            "also refuses a problem whose simulation is not one of "
            "supported_simulations (e.g. multiphase_flow).";

        template < typename Model >
        void define_csmp_simulator(
            pybind11::module& module, const char* name, const std::string& doc )
        {
            using SimulatorType = CsmpSimulator< Model >;
            pybind11::class_< SimulatorType, Simulator< Model > >(
                module, name, doc.c_str() )
                .def( pybind11::init<>(),
                    "Build an openCSMP simulator, checking problems without "
                    "running them" );
        }
    } // namespace detail

    void define_csmp_simulator( pybind11::module& module )
    {
        detail::define_csmp_simulator< BRep >(
            module, "BRepCsmpSimulator", detail::CSMP_SIMULATOR_DOC );
        detail::define_csmp_simulator< StructuralModel >( module,
            "StructuralModelCsmpSimulator",
            std::string{ detail::CSMP_SIMULATOR_DOC }
                + " A StructuralModel is checked as its BRep." );
    }
} // namespace geode
