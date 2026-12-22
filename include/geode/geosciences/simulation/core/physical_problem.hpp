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
#include <optional>
#include <string_view>

#include <absl/container/linked_hash_map.h>

#include <geode/basic/identifier.hpp>
#include <geode/basic/passkey.hpp>
#include <geode/basic/pimpl.hpp>
#include <geode/basic/uuid.hpp>

#include <geode/geometry/vector.hpp>

#include <geode/geosciences/simulation/common.hpp>
#include <geode/geosciences/simulation/core/solid_mechanics.hpp>
#include <geode/geosciences/simulation/core/thermal_parameters.hpp>

namespace geode
{
    class PhysicalProblemBuilder;
    class FlowModel;
    class FluidModel;
    class InitialCondition;
    class SolverOptions;
    struct HeatSource;
    struct Material;
    struct OutputSettings;
    struct Schedule;
    struct SourceTerm;
} // namespace geode

namespace geode
{
    /*!
     * Simulator independent description of a flow, solid mechanics or coupled
     * (poromechanics: both are set) simulation on a model: fluid, flow process,
     * rock materials, initial state, well source terms, heat sources, time
     * schedule, outputs and simulator options. The model regions are referenced
     * by component uuid. The data varying in space stay in the
     * PhysicalProperties of the model. It is modified through
     * PhysicalProblemBuilder. Materials, initial conditions, source terms and
     * heat sources are identified by the uuid returned by the builder add_*
     * functions: it stays valid when other items are removed and is kept by
     * saving and cloning
     *
     * The data varying in space are the porosity, permeability, elastic moduli,
     * density, Biot coefficient, initial stress and boundary conditions. The
     * uuids are also kept by copy(). Each collection is iterated in insertion
     * order.
     */
    class opengeode_geosciences_simulation_api PhysicalProblem
        : public Identifier
    {
        OPENGEODE_DISABLE_COPY( PhysicalProblem );
        PASSKEY( PhysicalProblemBuilder, PhysicalProblemBuilderKey );
        friend class bitsery::Access;

    public:
        using Builder = PhysicalProblemBuilder;

        /*!
         * Build an empty problem
         */
        PhysicalProblem();
        PhysicalProblem( PhysicalProblem&& other ) noexcept;
        PhysicalProblem& operator=( PhysicalProblem&& other ) noexcept;
        ~PhysicalProblem();

        /*!
         * Return a copy of the problem; the flow, fluid, laws and initial
         * conditions are shared with the copy
         */
        [[nodiscard]] PhysicalProblem clone() const;

        /*!
         * Return the extension of the native file format of the problem
         * (og_phpb)
         */
        [[nodiscard]] static std::string_view native_extension_static()
        {
            static const auto extension = "og_phpb";
            return extension;
        }

        /*!
         * Return the extension of the native file format of the problem
         * (og_phpb)
         */
        [[nodiscard]] std::string_view native_extension() const
        {
            return native_extension_static();
        }

        /*!
         * Return the uuid of the model the problem was built for, or
         * std::nullopt if it was not recorded
         */
        [[nodiscard]] const std::optional< uuid >& model_id() const;

        /*!
         * Return true if the problem has a flow model
         */
        [[nodiscard]] bool has_flow() const;

        [[nodiscard]] const FlowModel& flow() const;

        /*!
         * Return the FlowModel, shared with the problem: it stays valid after
         * the problem changes or is destroyed
         * @exception OpenGeodeException if the problem has none (data error)
         */
        [[nodiscard]] std::shared_ptr< const FlowModel > shared_flow() const;

        [[nodiscard]] const FluidModel& fluid() const;

        /*!
         * Return the FluidModel of the flow model, shared with the problem: it
         * stays valid after the problem changes or is destroyed
         * @exception OpenGeodeException if there is no flow model or it has no
         * fluid (data error)
         */
        [[nodiscard]] std::shared_ptr< const FluidModel > shared_fluid() const;

        /*!
         * Return the ThermalParameters if the problem solves the energy
         * equation, else std::nullopt (isothermal)
         */
        [[nodiscard]] const std::optional< ThermalParameters >& thermal() const;

        /*!
         * Return the SolidMechanics if the problem solves solid mechanics, else
         * std::nullopt
         */
        [[nodiscard]] const std::optional< SolidMechanics >&
            solid_mechanics() const;

        [[nodiscard]] const absl::linked_hash_map< uuid, Material >&
            materials() const;

        /// Throws a data error if no material has this id
        [[nodiscard]] const Material& material( const uuid& material_id ) const;

        /// Initial conditions are shared: they stay valid after the problem
        /// changes or is destroyed
        [[nodiscard]] const absl::linked_hash_map< uuid,
            std::shared_ptr< const InitialCondition > >&
            initial_conditions() const;

        /// Throws a data error if no initial condition has this id
        [[nodiscard]] const InitialCondition& initial_condition(
            const uuid& initial_condition_id ) const;

        [[nodiscard]] const absl::linked_hash_map< uuid, SourceTerm >&
            source_terms() const;

        /// Throws a data error if no source term has this id
        [[nodiscard]] const SourceTerm& source_term(
            const uuid& source_term_id ) const;

        [[nodiscard]] const absl::linked_hash_map< uuid, HeatSource >&
            heat_sources() const;

        /// Throws a data error if no heat source has this id
        [[nodiscard]] const HeatSource& heat_source(
            const uuid& heat_source_id ) const;

        /*!
         * Return the Schedule
         */
        [[nodiscard]] const Schedule& schedule() const;

        /*!
         * Return the OutputSettings
         */
        [[nodiscard]] const OutputSettings& output() const;

        /*!
         * Return the gravity vector in m/s2, (0, 0, -9.81) by default
         */
        [[nodiscard]] const Vector3D& gravity() const;

        /*!
         * Return the SolverOptions of the problem
         */
        [[nodiscard]] const SolverOptions& solver_options() const;

    public:
        void set_model_id( const uuid& model_id, PhysicalProblemBuilderKey );

        void set_flow(
            std::shared_ptr< FlowModel > flow, PhysicalProblemBuilderKey );

        void set_thermal(
            const ThermalParameters& thermal, PhysicalProblemBuilderKey );

        void set_solid_mechanics(
            const SolidMechanics& mechanics, PhysicalProblemBuilderKey );

        void remove_solid_mechanics( PhysicalProblemBuilderKey );

        [[nodiscard]] uuid add_material(
            Material material, PhysicalProblemBuilderKey );

        void set_material( const uuid& material_id,
            Material material,
            PhysicalProblemBuilderKey );

        void remove_material(
            const uuid& material_id, PhysicalProblemBuilderKey );

        [[nodiscard]] uuid add_initial_condition(
            std::shared_ptr< const InitialCondition > initial_condition,
            PhysicalProblemBuilderKey );

        void remove_initial_condition(
            const uuid& initial_condition_id, PhysicalProblemBuilderKey );

        [[nodiscard]] uuid add_source_term(
            SourceTerm source_term, PhysicalProblemBuilderKey );

        void remove_source_term(
            const uuid& source_term_id, PhysicalProblemBuilderKey );

        [[nodiscard]] uuid add_heat_source(
            HeatSource heat_source, PhysicalProblemBuilderKey );

        void remove_heat_source(
            const uuid& heat_source_id, PhysicalProblemBuilderKey );

        void set_schedule(
            const Schedule& schedule, PhysicalProblemBuilderKey );

        void set_output( OutputSettings output, PhysicalProblemBuilderKey );

        void set_gravity( const Vector3D& gravity, PhysicalProblemBuilderKey );

        void set_solver_option( std::string_view simulator,
            std::string_view key,
            std::string_view value,
            PhysicalProblemBuilderKey );

        void copy( const PhysicalProblem& other, PhysicalProblemBuilderKey );

    private:
        template < typename Archive >
        void serialize( Archive& archive );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
} // namespace geode
