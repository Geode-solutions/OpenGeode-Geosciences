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
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include <absl/types/span.h>

#include <geode/basic/factory.hpp>

#include <geode/geosciences/simulation/common.hpp>

namespace geode
{
    class PhysicalProblem;
} // namespace geode

namespace geode
{
    enum struct SIMULATION_FLOW : std::uint8_t
    {
        none,
        /// Any flow model but MultiphaseFlow
        single_phase,
        /// MultiphaseFlow
        multiphase
    };

    /// A combination of physics a PhysicalProblem can describe
    struct SimulationDescription
    {
        /// Key used by code and shown to users, e.g. "poromechanics"
        std::string_view name;
        SIMULATION_FLOW flow;
        /// Thermal parameters, only with flow
        bool thermal;
        /// Solid mechanics, alone or coupled with flow (poromechanics)
        bool mechanics;
    };

    /// The 9 simulations: flows, then solid mechanics, then poromechanics
    [[nodiscard]] absl::Span< const SimulationDescription >
        opengeode_geosciences_simulation_api simulations();

    /// Throws a data error if no simulation has this name
    [[nodiscard]] opengeode_geosciences_simulation_api const SimulationDescription&
        simulation_description( std::string_view name );

    /*!
     * Name of the simulation the problem describes, from its flow model
     * (MultiphaseFlow or not), thermal parameters and solid mechanics. None
     * without flow nor solid mechanics, with a flow model without fluid, or
     * with thermal parameters without flow.
     */
    [[nodiscard]] std::optional< std::string_view >
        opengeode_geosciences_simulation_api simulation_of(
            const PhysicalProblem& problem );

    /// Wizard section the parameter is filled in
    enum struct PARAMETER_GROUP : std::uint8_t
    {
        physical_properties,
        boundary_conditions,
        time_and_outputs,
        simulator_parameters
    };

    /*!
     * Kind of the repeated object a value belongs to, filled once per object
     * (e.g. one porosity per material); none for a value filled once
     */
    enum struct PARAMETER_ITEM : std::uint8_t
    {
        none,
        material,
        initial_condition,
        component,
        pvt_table,
        relative_permeability_table,
        capillary_pressure_table,
        source_term,
        heat_source
    };

    /*!
     * Where the filled value goes: the PhysicalProblem (its fields and its
     * solver_options), or a physical property on chosen Blocks / Surfaces of
     * the model
     */
    enum struct PARAMETER_TARGET : std::uint8_t
    {
        problem,
        block_property,
        surface_property
    };

    /*!
     * There is no table type: a table is one list parameter per column. Any
     * value type may have options restricting it.
     */
    enum struct PARAMETER_VALUE_TYPE : std::uint8_t
    {
        boolean,
        integer,
        number,
        string,
        vector3,
        scalar_or_vector3
    };

    /*!
     * A value of a parameter: one of the first five alternatives, or a list
     * of numbers or of integers for the default of a list parameter
     */
    using ParameterValue = std::variant< bool,
        std::int64_t,
        double,
        std::string,
        std::array< double, 3 >,
        std::vector< double >,
        std::vector< std::int64_t > >;

    /*!
     * One end of the valid range; inclusive: the end value itself is valid.
     * Porosity (0, 1]: minimum { 0, false }, maximum { 1, true }.
     */
    struct ParameterBound
    {
        double value;
        bool inclusive;
    };

    struct ParameterDescription;

    /// One allowed value, with the parameters that only matter when it is
    /// selected
    struct ParameterOption
    {
        /// e.g. "SinglePhaseFluid"; of each value for a list parameter
        ParameterValue value;
        /// e.g. fluid_reference_density
        std::vector< ParameterDescription > parameters;
    };

    /// A value to fill for a simulation
    struct ParameterDescription
    {
        /*!
         * Unique among the parameters of a simulation, nested ones included,
         * e.g. "fluid_reference_density" or "material_porosity". Model
         * physical properties use their physical_property_string
         * ("porosity"), solver options their PhysicalProblem solver_options
         * key ("nonlinear/type").
         */
        std::string name;
        /// e.g. material for material_porosity (one porosity per material)
        PARAMETER_ITEM item{ PARAMETER_ITEM::none };
        PARAMETER_TARGET target{ PARAMETER_TARGET::problem };
        PARAMETER_GROUP group{ PARAMETER_GROUP::physical_properties };
        /// The simulation is invalid without it (in each object of its item)
        bool mandatory{ false };
        PARAMETER_VALUE_TYPE value_type{ PARAMETER_VALUE_TYPE::number };
        /// A list of values of value_type, each one restricted by the
        /// options if any (e.g. output.times)
        bool is_list{ false };
        /// For a list of numbers or integers, a list of values
        std::optional< ParameterValue > default_value;
        /// Empty: any value of value_type
        std::vector< ParameterOption > options;
        /// Bounds of the number, or of each vector3 component
        std::optional< ParameterBound > minimum;
        std::optional< ParameterBound > maximum;
        /// SI, empty when the value has no unit or no stated unit
        std::string unit;
        /// Meaning, and the rules linking it to other values
        std::string description;
    };

    /*!
     * Find a parameter by its name, at any depth (nested parameters of every
     * option included). Throws an internal error if there is none.
     */
    [[nodiscard]] opengeode_geosciences_simulation_api ParameterDescription&
        find_parameter( std::vector< ParameterDescription >& parameters,
            std::string_view name );

    /*!
     * Remove a parameter, found by its name at any depth, with its nested
     * parameters. Throws an internal error if there is none.
     */
    void opengeode_geosciences_simulation_api remove_parameter(
        std::vector< ParameterDescription >& parameters,
        std::string_view name );

    /*!
     * Remove the option of this string value, with its nested parameters.
     * Throws an internal error if the parameter is not a string, if there is
     * no such option, if it is the last option or the default value.
     */
    void opengeode_geosciences_simulation_api remove_option(
        ParameterDescription& parameter, std::string_view value );

    /*!
     * What a simulator can run, and the parameters it reads. Implementations
     * are registered in SimulatorDescriptionFactory.
     */
    class opengeode_geosciences_simulation_api SimulatorDescription
    {
        OPENGEODE_DISABLE_COPY_AND_MOVE( SimulatorDescription );

    public:
        virtual ~SimulatorDescription();

        /// Name shown to users, e.g. "GEOS"
        [[nodiscard]] virtual std::string_view name() const = 0;

        /// Names of the simulations it can run
        [[nodiscard]] virtual absl::Span< const std::string_view >
            supported_simulations() const = 0;

        /*!
         * Every parameter of a supported simulation. This implementation
         * returns the PhysicalProblem and model physical properties a
         * simulation reads, whatever the simulator, in the wizard order.
         * Overrides start from SimulatorDescription::parameters( simulation ),
         * change it to the simulator limits (remove what it ignores or
         * refuses, restrict options, make a field mandatory, change a
         * default) and append their solver options (group
         * simulator_parameters).
         */
        [[nodiscard]] virtual std::vector< ParameterDescription > parameters(
            const SimulationDescription& simulation ) const;

    protected:
        SimulatorDescription();
    };

    using SimulatorDescriptionFactory =
        Factory< std::string, SimulatorDescription >;

    /*!
     * Sorted keys of the registered simulators supporting the simulation.
     * Throws a data error if no simulation has this name.
     */
    [[nodiscard]] std::vector< std::string >
        opengeode_geosciences_simulation_api simulators(
            std::string_view simulation_name );

    /*!
     * Parameters of the simulation for the simulator registered with this
     * key. Throws a data error on an unknown simulator or simulation, or if
     * the simulator does not support the simulation.
     */
    [[nodiscard]] std::vector< ParameterDescription >
        opengeode_geosciences_simulation_api simulation_parameters(
            std::string_view simulator, std::string_view simulation_name );
} // namespace geode
