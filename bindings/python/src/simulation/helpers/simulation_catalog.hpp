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

#include "../../docstrings.hpp"
#include <geode/bindings/python/doc.hpp>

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
            pybind11::native_enum< SIMULATION >(
                module, "Simulation", "enum.Enum", DOC( SIMULATION ) )
                .value( "single_phase_flow", SIMULATION::single_phase_flow )
                .value( "thermal_single_phase_flow",
                    SIMULATION::thermal_single_phase_flow )
                .value( "multiphase_flow", SIMULATION::multiphase_flow )
                .value( "thermal_multiphase_flow",
                    SIMULATION::thermal_multiphase_flow )
                .value( "solid_mechanics", SIMULATION::solid_mechanics )
                .value( "poromechanics", SIMULATION::poromechanics )
                .value(
                    "thermal_poromechanics", SIMULATION::thermal_poromechanics )
                .value( "multiphase_poromechanics",
                    SIMULATION::multiphase_poromechanics )
                .value( "thermal_multiphase_poromechanics",
                    SIMULATION::thermal_multiphase_poromechanics )
                .finalize();
            pybind11::native_enum< SIMULATION_FLOW >(
                module, "SimulationFlow", "enum.Enum", DOC( SIMULATION_FLOW ) )
                .value( "none", SIMULATION_FLOW::none )
                .value( "single_phase", SIMULATION_FLOW::single_phase )
                .value( "multiphase", SIMULATION_FLOW::multiphase )
                .finalize();
            pybind11::native_enum< PARAMETER_GROUP >(
                module, "ParameterGroup", "enum.Enum", DOC( PARAMETER_GROUP ) )
                .value( "physical_properties",
                    PARAMETER_GROUP::physical_properties )
                .value( "boundary_conditions",
                    PARAMETER_GROUP::boundary_conditions )
                .value( "time_and_outputs", PARAMETER_GROUP::time_and_outputs )
                .value( "simulator_parameters",
                    PARAMETER_GROUP::simulator_parameters )
                .finalize();
            pybind11::native_enum< PARAMETER_ITEM >(
                module, "ParameterItem", "enum.Enum", DOC( PARAMETER_ITEM ) )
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
                "ParameterTarget", "enum.Enum", DOC( PARAMETER_TARGET ) )
                .value( "problem", PARAMETER_TARGET::problem )
                .value( "block_property", PARAMETER_TARGET::block_property )
                .value( "surface_property", PARAMETER_TARGET::surface_property )
                .finalize();
            pybind11::native_enum< PARAMETER_VALUE_TYPE >( module,
                "ParameterValueType", "enum.Enum", DOC( PARAMETER_VALUE_TYPE ) )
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
                DOC( SimulationDescription ) "\n\nRead-only in Python." )
                .def(
                    "__repr__",
                    []( const SimulationDescription& description ) {
                        return python_call_repr( "SimulationDescription",
                            { "type=" + enum_repr( description.type ),
                                "name="
                                    + python_repr(
                                        std::string{ description.name } ),
                                "flow=" + enum_repr( description.flow ),
                                "thermal=" + python_repr( description.thermal ),
                                "mechanics="
                                    + python_repr( description.mechanics ) } );
                    },
                    "Return an unambiguous description of the simulation" )
                .def_readonly( "type", &SimulationDescription::type,
                    DOC( SimulationDescription, type ) )
                .def_readonly( "name", &SimulationDescription::name,
                    DOC( SimulationDescription, name ) )
                .def_readonly( "flow", &SimulationDescription::flow,
                    DOC( SimulationDescription, flow ) )
                .def_readonly( "thermal", &SimulationDescription::thermal,
                    DOC( SimulationDescription, thermal ) )
                .def_readonly( "mechanics", &SimulationDescription::mechanics,
                    DOC( SimulationDescription, mechanics ) );
        }

        void define_parameter_description( pybind11::module& module )
        {
            pybind11::class_< ParameterBound >( module, "ParameterBound",
                DOC( ParameterBound ) "\n\nRead-only in Python." )
                .def(
                    "__repr__",
                    []( const ParameterBound& bound ) {
                        return python_call_repr( "ParameterBound",
                            { "value=" + python_repr( bound.value ),
                                "inclusive="
                                    + python_repr( bound.inclusive ) } );
                    },
                    "Return an unambiguous description of the bound" )
                .def_readonly( "value", &ParameterBound::value,
                    DOC( ParameterBound, value ) )
                .def_readonly( "inclusive", &ParameterBound::inclusive,
                    DOC( ParameterBound, inclusive ) );
            // Both classes are registered before their fields, which refer to
            // each other
            pybind11::class_< ParameterOption > option_class( module,
                "ParameterOption",
                DOC( ParameterOption ) "\n\nRead-only in Python." );
            pybind11::class_< ParameterDescription > parameter_class( module,
                "ParameterDescription",
                DOC( ParameterDescription ) "\n\nRead-only in Python." );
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
                    DOC( ParameterOption,
                        value ) "\n\nIn Python: a bool, an int, a float, a str "
                                "or a list of 3 floats" )
                .def_readonly( "parameters", &ParameterOption::parameters,
                    DOC( ParameterOption, parameters ) );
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
                    DOC( ParameterDescription, name ) )
                .def_readonly( "item", &ParameterDescription::item,
                    DOC( ParameterDescription, item ) )
                .def_readonly( "target", &ParameterDescription::target,
                    DOC( ParameterDescription, target ) )
                .def_readonly( "group", &ParameterDescription::group,
                    DOC( ParameterDescription, group ) )
                .def_readonly( "mandatory", &ParameterDescription::mandatory,
                    DOC( ParameterDescription, mandatory ) )
                .def_readonly( "value_type", &ParameterDescription::value_type,
                    DOC( ParameterDescription, value_type ) )
                .def_readonly( "is_list", &ParameterDescription::is_list,
                    DOC( ParameterDescription, is_list ) )
                .def_readonly( "default_value",
                    &ParameterDescription::default_value,
                    DOC( ParameterDescription,
                        default_value ) "\n\nIn Python: a bool, an int, a "
                                        "float, a str or a list of 3 floats; a "
                                        "list of floats or of ints for a list "
                                        "parameter" )
                .def_readonly( "options", &ParameterDescription::options,
                    DOC( ParameterDescription, options ) )
                .def_readonly( "minimum", &ParameterDescription::minimum,
                    DOC( ParameterDescription, minimum ) )
                .def_readonly( "maximum", &ParameterDescription::maximum,
                    DOC( ParameterDescription, maximum ) )
                .def_readonly( "unit", &ParameterDescription::unit,
                    DOC( ParameterDescription, unit ) )
                .def_readonly( "description",
                    &ParameterDescription::description,
                    DOC( ParameterDescription, description ) );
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
        module.def( "simulation_description", &simulation_description,
            pybind11::arg( "simulation" ), DOC( simulation_description ) );
        module.def( "simulation_of", &simulation_of, pybind11::arg( "problem" ),
            DOC( simulation_of ) );
    }
} // namespace geode
