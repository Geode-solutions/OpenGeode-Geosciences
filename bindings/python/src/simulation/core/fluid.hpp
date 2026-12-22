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

#include <geode/geosciences/simulation/core/fluid.hpp>

namespace geode
{
    void define_fluid( pybind11::module& module )
    {
        pybind11::native_enum< PHASE >(
            module, "Phase", "enum.Enum", DOC( PHASE ) )
            .value( "oil", PHASE::oil )
            .value( "gas", PHASE::gas )
            .value( "water", PHASE::water )
            .finalize();
        module.def( "phase_name", &phase_name, pybind11::arg( "phase" ),
            DOC( phase_name ) );

        pybind11::class_< FluidComponent > component_class(
            module, "FluidComponent", DOC( FluidComponent ) );
        component_class
            .def( pybind11::init<>(),
                "Build a component with an empty name and a null molar "
                "weight" )
            .def( pybind11::init( []( std::string name, double molar_weight ) {
                return FluidComponent{ std::move( name ), molar_weight };
            } ),
                pybind11::arg( "name" ), pybind11::arg( "molar_weight" ),
                "Build a component from its name and its molar weight in "
                "kg/mol" )
            .def(
                "__repr__",
                []( const FluidComponent& component ) {
                    return python_call_repr( "FluidComponent",
                        { "name=" + python_repr( component.name ),
                            "molar_weight="
                                + python_repr( component.molar_weight ) } );
                },
                "Return an unambiguous description of the component, which "
                "can be evaluated" );
        def_readwrite_named( component_class, "name", &FluidComponent::name,
            DOC( FluidComponent, name ) );
        def_readwrite_named( component_class, "molar_weight",
            &FluidComponent::molar_weight,
            DOC( FluidComponent, molar_weight ) );

        pybind11::class_< FluidThermalProperties > thermal_class(
            module, "FluidThermalProperties", DOC( FluidThermalProperties ) );
        thermal_class
            .def( pybind11::init<>(), "Build properties with null values" )
            .def(
                "__repr__",
                []( const FluidThermalProperties& thermal ) {
                    return "FluidThermalProperties(specific_heat_capacity="
                           + python_repr( thermal.specific_heat_capacity )
                           + ", thermal_expansion="
                           + python_repr( thermal.thermal_expansion )
                           + ", viscosity_temperature_coefficient="
                           + python_repr(
                               thermal.viscosity_temperature_coefficient )
                           + ")";
                },
                "Return an unambiguous description of the properties" );
        def_readwrite_named( thermal_class, "specific_heat_capacity",
            &FluidThermalProperties::specific_heat_capacity,
            DOC( FluidThermalProperties, specific_heat_capacity ) );
        def_readwrite_named( thermal_class, "thermal_expansion",
            &FluidThermalProperties::thermal_expansion,
            DOC( FluidThermalProperties, thermal_expansion ) );
        def_readwrite_named( thermal_class, "viscosity_temperature_coefficient",
            &FluidThermalProperties::viscosity_temperature_coefficient,
            DOC( FluidThermalProperties, viscosity_temperature_coefficient ) );

        pybind11::class_< FluidModel, pybind11::smart_holder >(
            module, "FluidModel", DOC( FluidModel ) )
            .def( "type_name", &FluidModel::type_name,
                DOC( FluidModel, type_name ) )
            .def( "phases", &FluidModel::phases, DOC( FluidModel, phases ) )
            .def(
                "components",
                []( const FluidModel& fluid ) {
                    const auto components = fluid.components();
                    return std::vector< FluidComponent >{ components.begin(),
                        components.end() };
                },
                "Return the list of the FluidComponents, whose order gives "
                "the component index of every composition vector" );
        module.def( "phase_component", &phase_component,
            pybind11::arg( "fluid" ), pybind11::arg( "phase" ),
            DOC( phase_component ) );

        pybind11::class_< SinglePhaseFluid, FluidModel,
            pybind11::smart_holder >(
            module, "SinglePhaseFluid", DOC( SinglePhaseFluid ) )
            .def( pybind11::init<>(),
                DOC( SinglePhaseFluid, SinglePhaseFluid__ ) )
            .def(
                pybind11::init< std::vector< PHASE >,
                    std::vector< FluidComponent >, double, double, double,
                    double, double, std::optional< FluidThermalProperties > >(),
                pybind11::arg( "phases" ), pybind11::arg( "components" ),
                pybind11::arg( "reference_density" ),
                pybind11::arg( "reference_viscosity" ),
                pybind11::arg( "compressibility" ),
                pybind11::arg( "viscosibility" ),
                pybind11::arg( "reference_pressure" ),
                pybind11::arg( "thermal" ) = pybind11::none(),
                DOC( SinglePhaseFluid,
                    SinglePhaseFluid__phases_components_reference_density_reference_viscosity_compressibility_viscosibility_reference_pressure_thermal ) )
            .def_static( "type_name_static",
                &SinglePhaseFluid::type_name_static,
                DOC( SinglePhaseFluid, type_name_static ) )
            .def( "reference_density", &SinglePhaseFluid::reference_density,
                DOC( SinglePhaseFluid, reference_density ) )
            .def( "reference_viscosity", &SinglePhaseFluid::reference_viscosity,
                DOC( SinglePhaseFluid, reference_viscosity ) )
            .def( "compressibility", &SinglePhaseFluid::compressibility,
                DOC( SinglePhaseFluid, compressibility ) )
            .def( "viscosibility", &SinglePhaseFluid::viscosibility,
                DOC( SinglePhaseFluid, viscosibility ) )
            .def( "reference_pressure", &SinglePhaseFluid::reference_pressure,
                DOC( SinglePhaseFluid, reference_pressure ) )
            .def( "thermal", &SinglePhaseFluid::thermal,
                DOC( SinglePhaseFluid, thermal ) );

        pybind11::class_< HydrocarbonPvtTable > hydrocarbon_class(
            module, "HydrocarbonPvtTable", DOC( HydrocarbonPvtTable ) );
        hydrocarbon_class
            .def( pybind11::init<>(), "Build an empty table of the oil" )
            .def(
                "__repr__",
                []( const HydrocarbonPvtTable& table ) {
                    return "HydrocarbonPvtTable(phase="
                           + python_repr( table.phase ) + ", nb_pressures="
                           + python_repr( table.pressures.size() ) + ")";
                },
                "Return an unambiguous description of the table: its phase "
                "and its number of pressures" );
        def_readwrite_named( hydrocarbon_class, "phase",
            &HydrocarbonPvtTable::phase, DOC( HydrocarbonPvtTable, phase ) );
        def_readwrite_named( hydrocarbon_class, "pressures",
            &HydrocarbonPvtTable::pressures,
            DOC( HydrocarbonPvtTable, pressures ) );
        def_readwrite_named( hydrocarbon_class, "formation_volume_factors",
            &HydrocarbonPvtTable::formation_volume_factors,
            DOC( HydrocarbonPvtTable, formation_volume_factors ) );
        def_readwrite_named( hydrocarbon_class, "viscosities",
            &HydrocarbonPvtTable::viscosities,
            DOC( HydrocarbonPvtTable, viscosities ) );

        pybind11::class_< WaterPvt > water_class(
            module, "WaterPvt", DOC( WaterPvt ) );
        water_class
            .def( pybind11::init<>(),
                "Build properties with a formation volume factor of 1 and "
                "the other values null" )
            .def(
                "__repr__",
                []( const WaterPvt& water ) {
                    return "WaterPvt(reference_pressure="
                           + python_repr( water.reference_pressure )
                           + ", formation_volume_factor="
                           + python_repr( water.formation_volume_factor )
                           + ", compressibility="
                           + python_repr( water.compressibility )
                           + ", viscosity=" + python_repr( water.viscosity )
                           + ")";
                },
                "Return an unambiguous description of the properties" );
        def_readwrite_named( water_class, "reference_pressure",
            &WaterPvt::reference_pressure,
            DOC( WaterPvt, reference_pressure ) );
        def_readwrite_named( water_class, "formation_volume_factor",
            &WaterPvt::formation_volume_factor,
            DOC( WaterPvt, formation_volume_factor ) );
        def_readwrite_named( water_class, "compressibility",
            &WaterPvt::compressibility, DOC( WaterPvt, compressibility ) );
        def_readwrite_named( water_class, "viscosity", &WaterPvt::viscosity,
            DOC( WaterPvt, viscosity ) );

        pybind11::class_< DeadOilFluid, FluidModel, pybind11::smart_holder >(
            module, "DeadOilFluid", DOC( DeadOilFluid ) )
            .def( pybind11::init<>(), DOC( DeadOilFluid, DeadOilFluid__ ) )
            .def( pybind11::init< std::vector< PHASE >,
                      std::vector< FluidComponent >, std::vector< double >,
                      std::vector< HydrocarbonPvtTable >,
                      std::optional< WaterPvt > >(),
                pybind11::arg( "phases" ), pybind11::arg( "components" ),
                pybind11::arg( "surface_densities" ),
                pybind11::arg( "hydrocarbon_pvt" ),
                pybind11::arg( "water_pvt" ) = pybind11::none(),
                DOC( DeadOilFluid,
                    DeadOilFluid__phases_components_surface_densities_hydrocarbon_pvt_water_pvt ) )
            .def_static( "type_name_static", &DeadOilFluid::type_name_static,
                DOC( DeadOilFluid, type_name_static ) )
            .def( "surface_densities", &DeadOilFluid::surface_densities,
                DOC( DeadOilFluid, surface_densities ) )
            .def(
                "hydrocarbon_pvt",
                []( const DeadOilFluid& fluid ) {
                    const auto tables = fluid.hydrocarbon_pvt();
                    return std::vector< HydrocarbonPvtTable >{ tables.begin(),
                        tables.end() };
                },
                "Return the HydrocarbonPvtTables, one per oil or gas phase" )
            .def( "water_pvt", &DeadOilFluid::water_pvt,
                DOC( DeadOilFluid, water_pvt ) );

        pybind11::native_enum< CO2_BRINE_CORRELATION >( module,
            "Co2BrineCorrelation", "enum.Enum", DOC( CO2_BRINE_CORRELATION ) )
            .value( "phillips", CO2_BRINE_CORRELATION::phillips )
            .value( "ezrokhi", CO2_BRINE_CORRELATION::ezrokhi )
            .finalize();
        pybind11::class_< ValidityRange > range_class(
            module, "ValidityRange", DOC( ValidityRange ) );
        range_class.def( pybind11::init<>(), "Build a range with null values" )
            .def( pybind11::init( []( double min, double max, double step ) {
                return ValidityRange{ min, max, step };
            } ),
                pybind11::arg( "min" ), pybind11::arg( "max" ),
                pybind11::arg( "step" ),
                "Build a range from its bounds and its step" )
            .def(
                "__repr__",
                []( const ValidityRange& range ) {
                    return python_call_repr( "ValidityRange",
                        { "min=" + python_repr( range.min ),
                            "max=" + python_repr( range.max ),
                            "step=" + python_repr( range.step ) } );
                },
                "Return an unambiguous description of the range, which can be "
                "evaluated" );
        def_readwrite_named( range_class, "min", &ValidityRange::min,
            DOC( ValidityRange, min ) );
        def_readwrite_named( range_class, "max", &ValidityRange::max,
            DOC( ValidityRange, max ) );
        def_readwrite_named( range_class, "step", &ValidityRange::step,
            DOC( ValidityRange, step ) );

        pybind11::class_< Co2BrineFluid, FluidModel, pybind11::smart_holder >(
            module, "Co2BrineFluid", DOC( Co2BrineFluid ) )
            .def( pybind11::init<>(), DOC( Co2BrineFluid, Co2BrineFluid__ ) )
            .def( pybind11::init< std::vector< PHASE >,
                      std::vector< FluidComponent >, CO2_BRINE_CORRELATION,
                      double, ValidityRange, ValidityRange,
                      std::vector< double >, std::vector< double > >(),
                pybind11::arg( "phases" ), pybind11::arg( "components" ),
                pybind11::arg( "correlation" ), pybind11::arg( "salinity" ),
                pybind11::arg( "pressure_range" ),
                pybind11::arg( "temperature_range" ),
                pybind11::arg( "ezrokhi_density_coefficients" ) =
                    std::vector< double >{},
                pybind11::arg( "ezrokhi_viscosity_coefficients" ) =
                    std::vector< double >{},
                DOC( Co2BrineFluid,
                    Co2BrineFluid__phases_components_correlation_salinity_pressure_range_temperature_range_ezrokhi_density_coefficients_ezrokhi_viscosity_coefficients ) )
            .def_static( "type_name_static", &Co2BrineFluid::type_name_static,
                DOC( Co2BrineFluid, type_name_static ) )
            .def( "correlation", &Co2BrineFluid::correlation,
                DOC( Co2BrineFluid, correlation ) )
            .def( "salinity", &Co2BrineFluid::salinity,
                DOC( Co2BrineFluid, salinity ) )
            .def( "pressure_range", &Co2BrineFluid::pressure_range,
                DOC( Co2BrineFluid, pressure_range ) )
            .def( "temperature_range", &Co2BrineFluid::temperature_range,
                DOC( Co2BrineFluid, temperature_range ) )
            .def( "ezrokhi_density_coefficients",
                &Co2BrineFluid::ezrokhi_density_coefficients,
                DOC( Co2BrineFluid, ezrokhi_density_coefficients ) )
            .def( "ezrokhi_viscosity_coefficients",
                &Co2BrineFluid::ezrokhi_viscosity_coefficients,
                DOC( Co2BrineFluid, ezrokhi_viscosity_coefficients ) );
    }
} // namespace geode
