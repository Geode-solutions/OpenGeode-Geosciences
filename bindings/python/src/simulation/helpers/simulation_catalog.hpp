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

#include <pybind11/native_enum.h>

#include <geode/geosciences/simulation/core/physical_problem.hpp>
#include <geode/geosciences/simulation/helpers/simulation_catalog.hpp>

namespace geode
{
    namespace detail
    {
        // SimulationFlow.single_phase, not <SimulationFlow.single_phase: 1>
        template < typename Enum >
        std::string enum_repr( Enum value )
        {
            return pybind11::str( pybind11::cast( value ) )
                .template cast< std::string >();
        }

        void define_simulation_catalog_enums( pybind11::module& module )
        {
            pybind11::native_enum< SIMULATION_FLOW >( module, "SimulationFlow",
                "enum.Enum",
                "Flow of a simulation: none, single_phase (any flow model but "
                "MultiphaseFlow) or multiphase (MultiphaseFlow)" )
                .value( "none", SIMULATION_FLOW::none )
                .value( "single_phase", SIMULATION_FLOW::single_phase )
                .value( "multiphase", SIMULATION_FLOW::multiphase )
                .finalize();
            pybind11::native_enum< PARAMETER_GROUP >( module, "ParameterGroup",
                "enum.Enum",
                "Wizard section a ParameterDescription is filled in" )
                .value( "physical_properties",
                    PARAMETER_GROUP::physical_properties )
                .value( "boundary_conditions",
                    PARAMETER_GROUP::boundary_conditions )
                .value( "time_and_outputs", PARAMETER_GROUP::time_and_outputs )
                .value( "simulator_parameters",
                    PARAMETER_GROUP::simulator_parameters )
                .finalize();
            pybind11::native_enum< PARAMETER_ITEM >( module, "ParameterItem",
                "enum.Enum",
                "Kind of the repeated object the value of a "
                "ParameterDescription belongs to, filled once per object "
                "(e.g. material: one porosity per material); none for a "
                "value filled once" )
                .value( "none", PARAMETER_ITEM::none )
                .value( "material", PARAMETER_ITEM::material )
                .value( "initial_condition", PARAMETER_ITEM::initial_condition )
                .value( "component", PARAMETER_ITEM::component )
                .value( "pvt_table", PARAMETER_ITEM::pvt_table )
                .value( "relative_permeability_table",
                    PARAMETER_ITEM::relative_permeability_table )
                .value( "capillary_pressure_table",
                    PARAMETER_ITEM::capillary_pressure_table )
                .value( "source_term", PARAMETER_ITEM::source_term )
                .value( "heat_source", PARAMETER_ITEM::heat_source )
                .finalize();
            pybind11::native_enum< PARAMETER_TARGET >( module,
                "ParameterTarget", "enum.Enum",
                "Where the filled value of a ParameterDescription goes: the "
                "PhysicalProblem (problem: its fields and its "
                "solver_options), or a physical property on chosen Blocks "
                "(block_property) or Surfaces (surface_property) of the "
                "model" )
                .value( "problem", PARAMETER_TARGET::problem )
                .value( "block_property", PARAMETER_TARGET::block_property )
                .value( "surface_property", PARAMETER_TARGET::surface_property )
                .finalize();
            pybind11::native_enum< PARAMETER_VALUE_TYPE >( module,
                "ParameterValueType", "enum.Enum",
                "Type of the value of a ParameterDescription: boolean, "
                "integer, number, string, vector3 (3 numbers) or "
                "scalar_or_vector3 (a number or 3 numbers). There is no "
                "table type: a table is one list parameter per column. Any "
                "value type may have options restricting it" )
                .value( "boolean", PARAMETER_VALUE_TYPE::boolean )
                .value( "integer", PARAMETER_VALUE_TYPE::integer )
                .value( "number", PARAMETER_VALUE_TYPE::number )
                .value( "string", PARAMETER_VALUE_TYPE::string )
                .value( "vector3", PARAMETER_VALUE_TYPE::vector3 )
                .value( "scalar_or_vector3",
                    PARAMETER_VALUE_TYPE::scalar_or_vector3 )
                .finalize();
        }

        void define_simulation_description( pybind11::module& module )
        {
            pybind11::class_< SimulationDescription >( module,
                "SimulationDescription",
                "A combination of physics a PhysicalProblem can describe "
                "(read-only), given by simulations() and "
                "simulation_description()" )
                .def(
                    "__repr__",
                    []( const SimulationDescription& description ) {
                        return python_call_repr( "SimulationDescription",
                            { "name="
                                    + python_repr(
                                        std::string{ description.name } ),
                                "flow=" + enum_repr( description.flow ),
                                "thermal=" + python_repr( description.thermal ),
                                "mechanics="
                                    + python_repr( description.mechanics ) } );
                    },
                    "Return an unambiguous description of the simulation" )
                .def_readonly( "name", &SimulationDescription::name,
                    "Key used by code and shown to users, e.g. poromechanics" )
                .def_readonly( "flow", &SimulationDescription::flow,
                    "SimulationFlow of the simulation" )
                .def_readonly( "thermal", &SimulationDescription::thermal,
                    "True with thermal parameters, only with flow" )
                .def_readonly( "mechanics", &SimulationDescription::mechanics,
                    "True with solid mechanics, alone or coupled with flow "
                    "(poromechanics)" );
        }

        void define_parameter_description( pybind11::module& module )
        {
            pybind11::class_< ParameterBound >( module, "ParameterBound",
                "One end of the valid range of a ParameterDescription "
                "(read-only); inclusive: the end value itself is valid. "
                "Porosity (0, 1]: minimum value 0 not inclusive, maximum "
                "value 1 inclusive" )
                .def(
                    "__repr__",
                    []( const ParameterBound& bound ) {
                        return python_call_repr( "ParameterBound",
                            { "value=" + python_repr( bound.value ),
                                "inclusive="
                                    + python_repr( bound.inclusive ) } );
                    },
                    "Return an unambiguous description of the bound" )
                .def_readonly(
                    "value", &ParameterBound::value, "Value of the bound" )
                .def_readonly( "inclusive", &ParameterBound::inclusive,
                    "True if the value itself is valid" );
            // Both classes are registered before their fields, which refer to
            // each other
            pybind11::class_< ParameterOption > option_class( module,
                "ParameterOption",
                "One allowed value of a ParameterDescription (read-only), "
                "with the parameters that only matter when it is selected" );
            pybind11::class_< ParameterDescription > parameter_class( module,
                "ParameterDescription",
                "A value to fill for a simulation (read-only), given by "
                "simulation_parameters()" );
            option_class
                .def(
                    "__repr__",
                    []( const ParameterOption& option ) {
                        return python_call_repr( "ParameterOption",
                            { "value=" + python_repr( option.value ),
                                "nb_parameters="
                                    + python_repr(
                                        option.parameters.size() ) } );
                    },
                    "Return an unambiguous description of the option" )
                .def_readonly( "value", &ParameterOption::value,
                    "The allowed value, e.g. SinglePhaseFluid, or the allowed "
                    "value of each element of a list parameter: a bool, an "
                    "int, a float, a str or a list of 3 floats" )
                .def_readonly( "parameters", &ParameterOption::parameters,
                    "ParameterDescriptions that only matter when this value "
                    "is selected, e.g. fluid_reference_density" );
            parameter_class
                .def(
                    "__repr__",
                    []( const ParameterDescription& parameter ) {
                        return python_call_repr( "ParameterDescription",
                            { "name=" + python_repr( parameter.name ),
                                "value_type="
                                    + enum_repr( parameter.value_type ),
                                "is_list=" + python_repr( parameter.is_list ),
                                "mandatory="
                                    + python_repr( parameter.mandatory ) } );
                    },
                    "Return an unambiguous description of the parameter" )
                .def_readonly( "name", &ParameterDescription::name,
                    "Unique among the parameters of a simulation, nested "
                    "ones included, e.g. fluid_reference_density or "
                    "material_porosity. Model physical properties use their "
                    "physical_property_string (porosity), solver options "
                    "their PhysicalProblem solver_options key "
                    "(nonlinear/type)" )
                .def_readonly( "item", &ParameterDescription::item,
                    "ParameterItem: kind of the repeated object the value "
                    "belongs to, e.g. material for material_porosity (one "
                    "porosity per material); none for a value filled once" )
                .def_readonly( "target", &ParameterDescription::target,
                    "ParameterTarget: where the filled value goes" )
                .def_readonly( "group", &ParameterDescription::group,
                    "ParameterGroup: wizard section the parameter is filled "
                    "in" )
                .def_readonly( "mandatory", &ParameterDescription::mandatory,
                    "True if the simulation is invalid without it (in each "
                    "object of its item)" )
                .def_readonly( "value_type", &ParameterDescription::value_type,
                    "ParameterValueType of the value, or of each value of a "
                    "list" )
                .def_readonly( "is_list", &ParameterDescription::is_list,
                    "True for a list of values of value_type, each one "
                    "restricted by the options if any (e.g. output.times)" )
                .def_readonly( "default_value",
                    &ParameterDescription::default_value,
                    "Default value: a bool, an int, a float, a str or a list "
                    "of 3 floats (vector3); a list of floats or of ints for a "
                    "list parameter; None when there is no default" )
                .def_readonly( "options", &ParameterDescription::options,
                    "ParameterOptions restricting the value; empty: any value "
                    "of value_type" )
                .def_readonly( "minimum", &ParameterDescription::minimum,
                    "ParameterBound of the number, or of each vector3 "
                    "component; None without minimum" )
                .def_readonly( "maximum", &ParameterDescription::maximum,
                    "ParameterBound of the number, or of each vector3 "
                    "component; None without maximum" )
                .def_readonly( "unit", &ParameterDescription::unit,
                    "SI unit, empty when the value has no unit or no stated "
                    "unit" )
                .def_readonly( "description",
                    &ParameterDescription::description,
                    "Meaning, and the rules linking it to other values" );
        }
    } // namespace detail

    void define_simulation_catalog( pybind11::module& module )
    {
        detail::define_simulation_catalog_enums( module );
        detail::define_simulation_description( module );
        detail::define_parameter_description( module );
        module.def(
            "simulations",
            [] {
                const auto descriptions = simulations();
                return std::vector< SimulationDescription >(
                    descriptions.begin(), descriptions.end() );
            },
            "Return the 9 SimulationDescriptions: flows, then solid "
            "mechanics, then poromechanics" );
        module.def(
            "simulation_description",
            []( std::string_view name ) {
                return simulation_description( name );
            },
            pybind11::arg( "name" ),
            "Return the SimulationDescription of this name; raise an "
            "OpenGeodeDataError if no simulation has this name" );
        module.def( "simulation_of", &simulation_of, pybind11::arg( "problem" ),
            "Return the name of the simulation the PhysicalProblem describes, "
            "from its flow model (MultiphaseFlow or not), thermal parameters "
            "and solid mechanics. None without flow nor solid mechanics, with "
            "a flow model without fluid, or with thermal parameters without "
            "flow" );
        module.def( "simulators", &simulators,
            pybind11::arg( "simulation_name" ),
            "Return the sorted keys of the simulators supporting the "
            "simulation, registered by the simulator libraries (none with "
            "OpenGeode-Geosciences alone); raise an OpenGeodeDataError if no "
            "simulation has this name" );
        module.def( "simulation_parameters", &simulation_parameters,
            pybind11::arg( "simulator" ), pybind11::arg( "simulation_name" ),
            "Return the ParameterDescriptions of the simulation for the "
            "simulator registered with this key (see simulators); raise an "
            "OpenGeodeDataError on an unknown simulator or simulation, or if "
            "the simulator does not support the simulation" );
    }
} // namespace geode
