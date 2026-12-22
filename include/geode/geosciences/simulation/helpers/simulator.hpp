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

#include <string_view>
#include <vector>

#include <absl/types/span.h>

#include <geode/geosciences/simulation/common.hpp>
#include <geode/geosciences/simulation/helpers/simulation_catalog.hpp>
#include <geode/geosciences/simulation/helpers/simulation_report.hpp>

namespace geode
{
    class BRep;
    class PhysicalProblem;
    class StructuralModel;
} // namespace geode

namespace geode
{
    /*!
     * Interface of a simulator running PhysicalProblems on models of type
     * Model (BRep or StructuralModel). It describes what the simulator
     * supports (supported_simulations, parameters) and checks whether it can
     * run a problem on a model (check). Each derived class adds what its
     * simulator does with them, such as writing its input files or running
     * the simulation.
     * The catalogue methods (supported_simulations and parameters) do not read
     * any model: they describe the simulator.
     */
    template < typename Model >
    class opengeode_geosciences_simulation_api Simulator
    {
    public:
        virtual ~Simulator();

        /// Names of the simulations it can run (see simulations())
        [[nodiscard]] virtual absl::Span< const std::string_view >
            supported_simulations() const = 0;

        /*!
         * Return the ParameterDescriptions of the simulation (a
         * SimulationDescription, see simulation_description), in the wizard
         * order: the PhysicalProblem fields and the model physical properties
         * the simulation reads, as the simulator restricts them, then its
         * solver options (group simulator_parameters), if any. Whether the
         * simulator supports the simulation is not checked: see
         * supported_simulations
         *
         * This implementation returns the PhysicalProblem and model physical
         * properties a simulation reads, whatever the simulator, in the wizard
         * order. Overrides start from Simulator< Model >::parameters(
         * simulation ), change it to the simulator limits (remove what it
         * ignores or refuses, restrict options, make a field mandatory, change
         * a default) and append their solver options (group
         * simulator_parameters).
         */
        [[nodiscard]] virtual std::vector< ParameterDescription > parameters(
            const SimulationDescription& simulation ) const;

        /*!
         * Return the SimulationReport of every reason why the simulator cannot
         * run the problem on the model (errors) and of what it would ignore or
         * change (warnings). Data issues are reported, not thrown. Each call
         * returns a new report
         */
        [[nodiscard]] virtual SimulationReport check(
            const Model& model, const PhysicalProblem& problem ) const = 0;
    };

    using BRepSimulator = Simulator< BRep >;
    using StructuralModelSimulator = Simulator< StructuralModel >;
} // namespace geode
