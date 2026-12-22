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

#include <geode/geosciences/simulation/common.hpp>

namespace bitsery
{
    class Access;
} // namespace bitsery

namespace geode
{
    /*!
     * Rate of a SourceTerm from a given time, held until the time of the next
     * step
     */
    struct opengeode_geosciences_simulation_api RateStep
    {
        /*!
         * Time in s
         */
        double time{ 0 };
        /*!
         * Rate in kg/s, or mol/s for a mole based multiphase flow; positive
         * injects, negative produces
         */
        double rate{ 0 };

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );
    };

    /*!
     * Rates of one fluid component, changing in time, spread over the cells
     * perforated by a well. The wells are located by the simulator exporter,
     * which knows them by name
     */
    struct opengeode_geosciences_simulation_api SourceTerm
    {
        /// Name of the well perforations receiving the source
        std::string well;
        /*!
         * Name of a component of the fluid of the problem
         */
        std::string component;
        /*!
         * List of RateStep: at least one, with strictly increasing times, the
         * first one not after the simulation start. Each rate is held until the
         * next time, the last one until the end (unlike HeatSource::powers,
         * linear between times). A single step is a constant rate
         */
        std::vector< RateStep > rates;

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );
    };
} // namespace geode
