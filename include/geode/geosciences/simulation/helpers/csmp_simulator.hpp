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
#include <geode/geosciences/simulation/helpers/simulator.hpp>

namespace geode
{
    class BRep;
    class PhysicalProblem;
    class StructuralModel;
} // namespace geode

namespace geode
{
    /*!
     * openCSMP simulator: describes the simulations openCSMP supports
     * (single_phase_flow, solid_mechanics and poromechanics) and their
     * parameters, with the "csmp" solver options, and checks PhysicalProblems
     * on models, reporting every reason why openCSMP cannot simulate them.
     * It does not run openCSMP: running is done by a separate library
     * deriving from it. A StructuralModel is checked as its BRep.
     */
    template < typename Model >
    class opengeode_geosciences_simulation_api CsmpSimulator
        : public Simulator< Model >
    {
    public:
        CsmpSimulator();
        ~CsmpSimulator() override;

        CsmpSimulator( const CsmpSimulator& ) = default;
        CsmpSimulator( CsmpSimulator&& ) = default;
        CsmpSimulator& operator=( const CsmpSimulator& ) = default;
        CsmpSimulator& operator=( CsmpSimulator&& ) = default;

        /// single_phase_flow, solid_mechanics and poromechanics
        [[nodiscard]] absl::Span< const std::string_view >
            supported_simulations() const final;

        /*!
         * Parameters of the simulation without the source terms (refused by
         * CSMP), followed by the "csmp" solver options:
         * time_step/growth_factor, and with flow and mechanics coupling,
         * whose fixed_stress option has coupling/tolerance and
         * coupling/max_iterations. Whether the simulation is supported is
         * not checked.
         */
        [[nodiscard]] std::vector< ParameterDescription > parameters(
            const SimulationDescription& simulation ) const final;

        /*!
         * Reports every reason why openCSMP cannot simulate the problem on the
         * model, covering what a run needs: the issues found by the CSMP
         * checks, and an error when the simulation of the problem
         * (simulation_of) is not one of supported_simulations (e.g.
         * multiphase_flow).
         */
        [[nodiscard]] SimulationReport check(
            const Model& model, const PhysicalProblem& problem ) const final;
    };

    using BRepCsmpSimulator = CsmpSimulator< BRep >;
    using StructuralModelCsmpSimulator = CsmpSimulator< StructuralModel >;
} // namespace geode
