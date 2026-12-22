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

#include <geode/basic/types.hpp>

#include <geode/geosciences/simulation/common.hpp>

namespace geode
{
    class PhysicalProblem;
} // namespace geode

namespace geode::detail
{
    enum struct CSMP_COUPLING
    {
        monolithic,
        fixed_stress
    };

    /*!
     * Numerical settings read from the "csmp" solver options of the problem
     */
    struct CsmpOptions
    {
        // Time step factor between two steps, up to the maximum time step
        double time_step_growth_factor{ 2 };
        CSMP_COUPLING coupling{ CSMP_COUPLING::monolithic };
        // Fixed-stress convergence: relative change of the pressure between
        // two iterations
        double coupling_tolerance{ 1e-8 };
        index_t coupling_max_iterations{ 100 };
        // Multiphase transport sub-step, as a fraction of the explicit
        // stability limit
        double transport_cfl{ 0.5 };
    };

    struct CsmpOptionsReport
    {
        CsmpOptions options;
        std::vector< std::string > errors;
        /// Options the simulation of the problem does not read
        std::vector< std::string > warnings;
    };

    /*!
     * Options of the problem, with an error per unknown key or bad value and a
     * warning per option its simulation ignores
     */
    [[nodiscard]] CsmpOptionsReport opengeode_geosciences_simulation_api
        read_csmp_options( const PhysicalProblem& problem );
} // namespace geode::detail
