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

#include <memory>
#include <string_view>

#include <geode/basic/identifier_builder.hpp>
#include <geode/basic/uuid.hpp>

#include <geode/geometry/vector.hpp>

#include <geode/geosciences/simulation/common.hpp>

namespace geode
{
    class FlowModel;
    struct HeatSource;
    class InitialCondition;
    class PhysicalProblem;
    struct Material;
    struct OutputSettings;
    struct Schedule;
    struct SolidMechanics;
    struct SourceTerm;
    struct ThermalParameters;
} // namespace geode

namespace geode
{
    /*!
     * Builder of a PhysicalProblem: the only way to modify it. The flow, fluid,
     * laws and initial conditions given to it are shared, not copied: do not
     * modify them afterwards. Materials, initial conditions, source terms and
     * heat sources are identified by the uuid the add_* functions return:
     * removing one leaves the ids and the order of the others unchanged
     *
     * Unknown ids throw a data error.
     */
    class opengeode_geosciences_simulation_api PhysicalProblemBuilder
        : public IdentifierBuilder
    {
        OPENGEODE_DISABLE_COPY( PhysicalProblemBuilder );

    public:
        /*!
         * Build a builder of the problem
         */
        explicit PhysicalProblemBuilder( PhysicalProblem& problem );
        PhysicalProblemBuilder( PhysicalProblemBuilder&& ) noexcept = default;

        /*!
         * Copy the content of the other problem into the problem; the flow,
         * fluid, laws and initial conditions are shared
         */
        void copy( const PhysicalProblem& other );

        /*!
         * Record the uuid of the model the problem is built for
         */
        void set_model_id( const uuid& model_id );

        /*!
         * Set the FlowModel of the problem, which is shared
         */
        void set_flow( std::shared_ptr< FlowModel > flow );

        /*!
         * Set the ThermalParameters: the problem solves the energy equation
         * (problems are isothermal by default)
         */
        void set_thermal( const ThermalParameters& thermal );

        /*!
         * Set the SolidMechanics: the problem solves quasi-static solid
         * mechanics
         */
        void set_solid_mechanics( const SolidMechanics& mechanics );

        /*!
         * Remove the SolidMechanics
         */
        void remove_solid_mechanics();

        /*!
         * Add the Material last and return its id (a new uuid)
         */
        uuid add_material( Material material );

        /*!
         * Replace the Material of the given id, keeping its id and its position
         * @exception OpenGeodeException if there is no Material with this id
         * (data error)
         */
        void set_material( const uuid& material_id, Material material );

        /*!
         * Remove the Material of the given id; the other ids are unchanged
         * @exception OpenGeodeException if there is no Material with this id
         * (data error)
         */
        void remove_material( const uuid& material_id );

        /*!
         * Add the initial condition last, shared, and return its id (a new
         * uuid)
         */
        uuid add_initial_condition(
            std::shared_ptr< InitialCondition > initial_condition );

        /*!
         * Remove the initial condition of the given id; the other ids are
         * unchanged
         * @exception OpenGeodeException if there is no initial condition with
         * this id (data error)
         */
        void remove_initial_condition( const uuid& initial_condition_id );

        /*!
         * Add the SourceTerm last and return its id (a new uuid)
         */
        uuid add_source_term( SourceTerm source_term );

        /*!
         * Remove the SourceTerm of the given id; the other ids are unchanged
         * @exception OpenGeodeException if there is no SourceTerm with this id
         * (data error)
         */
        void remove_source_term( const uuid& source_term_id );

        /*!
         * Add the HeatSource last and return its id (a new uuid)
         */
        uuid add_heat_source( HeatSource heat_source );

        /*!
         * Remove the HeatSource of the given id; the other ids are unchanged
         * @exception OpenGeodeException if there is no HeatSource with this id
         * (data error)
         */
        void remove_heat_source( const uuid& heat_source_id );

        /*!
         * Set the Schedule
         */
        void set_schedule( const Schedule& schedule );

        /*!
         * Set the OutputSettings
         */
        void set_output( OutputSettings output );

        /*!
         * Set the gravity vector in m/s2
         */
        void set_gravity( const Vector3D& gravity );

        /*!
         * Set the value of the key of the SolverOptions of the simulator
         */
        void set_solver_option( std::string_view simulator,
            std::string_view key,
            std::string_view value );

    private:
        PhysicalProblem& problem_;
    };
} // namespace geode
