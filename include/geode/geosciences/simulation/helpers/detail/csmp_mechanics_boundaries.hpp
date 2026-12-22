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

#include <array>
#include <string>
#include <vector>

#include <absl/container/flat_hash_map.h>

#include <geode/basic/uuid.hpp>

#include <geode/geosciences/simulation/common.hpp>

namespace geode
{
    class BRep;
} // namespace geode

namespace geode::detail
{
    /*!
     * Loads of one boundary Surface, per polygon, in the model frame (N/m2)
     */
    struct SurfaceLoad
    {
        uuid surface;
        /// boundary_traction values, empty if the Surface has none
        std::vector< std::array< double, 3 > > tractions;
        /// boundary_normal_traction values (sign convention of the problem),
        /// empty if the Surface has none
        std::vector< double > normal_tractions;
    };

    /*!
     * Mechanical boundary conditions of a model: boundary_displacement,
     * boundary_traction and boundary_normal_traction Surface physical
     * properties.
     * Invalid data, reported by the simulation checks, is skipped. Issues
     * report what CSMP does not support: Surfaces imposing different
     * displacements on shared vertices, and tractions inside the model.
     */
    class opengeode_geosciences_simulation_api MechanicsBoundaries
    {
    public:
        explicit MechanicsBoundaries( const BRep& model );

        [[nodiscard]] const std::vector< std::string >& issues() const
        {
            return issues_;
        }

        /*!
         * Imposed displacement of each unique vertex of a displaced Surface,
         * NaN for a free component
         */
        [[nodiscard]] const absl::flat_hash_map< index_t,
            std::array< double, 3 > >&
            displacements() const
        {
            return displacements_;
        }

        [[nodiscard]] const std::vector< SurfaceLoad >& loads() const
        {
            return loads_;
        }

    private:
        void read_displacements( const BRep& model );

        void read_loads( const BRep& model );

    private:
        std::vector< std::string > issues_;
        absl::flat_hash_map< index_t, std::array< double, 3 > > displacements_;
        std::vector< SurfaceLoad > loads_;
    };
} // namespace geode::detail
