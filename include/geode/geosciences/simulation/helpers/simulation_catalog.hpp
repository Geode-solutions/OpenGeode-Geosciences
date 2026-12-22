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

#include <geode/geosciences/simulation/common.hpp>

namespace geode
{
    class PhysicalProblem;
} // namespace geode

namespace geode
{
    /*!
     * Simulation a PhysicalProblem can describe, see simulation_description()
     * for its physics
     */
    enum struct SIMULATION : std::uint8_t
    {
        single_phase_flow,
        thermal_single_phase_flow,
        multiphase_flow,
        thermal_multiphase_flow,
        solid_mechanics,
        poromechanics,
        thermal_poromechanics,
        multiphase_poromechanics,
        thermal_multiphase_poromechanics
    };

    /*!
     * Flow of a simulation: none, single_phase (any flow model but
     * MultiphaseFlow) or multiphase (MultiphaseFlow)
     */
    enum struct SIMULATION_FLOW : std::uint8_t
    {
        none,
        /// Any flow model but MultiphaseFlow
        single_phase,
        /// MultiphaseFlow
        multiphase
    };

    /*!
     * A combination of physics a PhysicalProblem can describe,
     * given by simulations() and simulation_description()
     */
    struct SimulationDescription
    {
        /*!
         * SIMULATION described
         */
        SIMULATION type;
        /*!
         * SIMULATION_FLOW of the simulation
         */
        SIMULATION_FLOW flow;
        /*!
         * true with thermal parameters, only with flow
         */
        bool thermal;
        /*!
         * true with solid mechanics, alone or coupled with flow (poromechanics)
         */
        bool mechanics;
    };

    /// The 9 simulations: flows, then solid mechanics, then poromechanics
    [[nodiscard]] absl::Span< const SimulationDescription >
        opengeode_geosciences_simulation_api simulations();

    /// Return the name of the simulation, e.g. poromechanics
    [[nodiscard]] std::string_view opengeode_geosciences_simulation_api
        simulation_name( SIMULATION simulation );

    /// Return the SimulationDescription of the simulation
    [[nodiscard]] opengeode_geosciences_simulation_api const SimulationDescription&
        simulation_description( SIMULATION simulation );

    /*!
     * Return the simulation the PhysicalProblem describes, from its
     * flow model (MultiphaseFlow or not), thermal parameters and solid
     * mechanics. std::nullopt without flow nor solid mechanics, with a flow
     * model without fluid, or with thermal parameters without flow
     */
    [[nodiscard]] std::optional< SIMULATION >
        opengeode_geosciences_simulation_api simulation_of(
            const PhysicalProblem& problem );

    /*!
     * Wizard section a ParameterDescription is filled in
     */
    enum struct PARAMETER_GROUP : std::uint8_t
    {
        physical_properties,
        boundary_conditions,
        time_and_outputs,
        simulator_parameters
    };

    /*!
     * Kind of the repeated object the value of a ParameterDescription belongs
     * to, filled once per object (e.g. material: one porosity per material);
     * none for a value filled once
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
     * Where the filled value of a ParameterDescription goes: the
     * PhysicalProblem (problem: its fields and its solver_options), or a
     * physical property on chosen Blocks (block_property) or Surfaces
     * (surface_property) of the model
     */
    enum struct PARAMETER_TARGET : std::uint8_t
    {
        problem,
        block_property,
        surface_property
    };

    /*!
     * Type of the value of a ParameterDescription: boolean, integer, number,
     * string, vector3 (3 numbers) or scalar_or_vector3 (a number or 3 numbers).
     * There is no table type: a table is one list parameter per column. Any
     * value type may have options restricting it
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
     * One end of the valid range of a ParameterDescription;
     * inclusive: the end value itself is valid. Porosity (0, 1]: minimum value
     * 0 not inclusive, maximum value 1 inclusive
     */
    struct ParameterBound
    {
        /*!
         * Value of the bound
         */
        double value;
        /*!
         * true if the value itself is valid
         */
        bool inclusive;
    };

    struct ParameterDescription;

    /*!
     * One allowed value of a ParameterDescription, with the
     * parameters that only matter when it is selected
     */
    struct ParameterOption
    {
        /*!
         * The allowed value, e.g. SinglePhaseFluid, or the allowed value of
         * each element of a list parameter: a bool, an integer, a double, a
         * string or an array of 3 doubles
         */
        ParameterValue value;
        /*!
         * ParameterDescriptions that only matter when this value is selected,
         * e.g. fluid_reference_density
         */
        std::vector< ParameterDescription > parameters;
    };

    /*!
     * A value to fill for a simulation, given by the parameters of
     * a simulator
     */
    struct ParameterDescription
    {
        /*!
         * Unique among the parameters of a simulation, nested ones included,
         * e.g. fluid_reference_density or material_porosity. Model physical
         * properties use their physical_property_string (porosity), solver
         * options their PhysicalProblem solver_options key (nonlinear/type)
         */
        std::string name;
        /*!
         * PARAMETER_ITEM: kind of the repeated object the value belongs to,
         * e.g. material for material_porosity (one porosity per material); none
         * for a value filled once
         */
        PARAMETER_ITEM item{ PARAMETER_ITEM::none };
        /*!
         * PARAMETER_TARGET: where the filled value goes
         */
        PARAMETER_TARGET target{ PARAMETER_TARGET::problem };
        /*!
         * PARAMETER_GROUP: wizard section the parameter is filled in
         */
        PARAMETER_GROUP group{ PARAMETER_GROUP::physical_properties };
        /*!
         * true if the simulation is invalid without it (in each object of its
         * item)
         */
        bool mandatory{ false };
        /*!
         * PARAMETER_VALUE_TYPE of the value, or of each value of a list
         */
        PARAMETER_VALUE_TYPE value_type{ PARAMETER_VALUE_TYPE::number };
        /*!
         * true for a list of values of value_type, each one restricted by the
         * options if any (e.g. output.times)
         */
        bool is_list{ false };
        /*!
         * Default value: a bool, an integer, a double, a string or an array of
         * 3 doubles (vector3); a vector of doubles or of integers for a list
         * parameter; std::nullopt when there is no default
         */
        std::optional< ParameterValue > default_value;
        /*!
         * ParameterOptions restricting the value; empty: any value of
         * value_type
         */
        std::vector< ParameterOption > options;
        /*!
         * ParameterBound of the number, or of each vector3 component;
         * std::nullopt without minimum
         */
        std::optional< ParameterBound > minimum;
        /*!
         * ParameterBound of the number, or of each vector3 component;
         * std::nullopt without maximum
         */
        std::optional< ParameterBound > maximum;
        /*!
         * SI unit, empty when the value has no unit or no stated unit
         */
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
} // namespace geode
