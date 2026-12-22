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

#include <geode/geosciences/simulation/core/thermal_parameters.hpp>

namespace geode
{
    void define_thermal_parameters( pybind11::module& module )
    {
        pybind11::class_< ThermalParameters > thermal_class(
            module, "ThermalParameters", DOC( ThermalParameters ) );
        thermal_class
            .def( pybind11::init<>(), "Build parameters with a null "
                                      "reference temperature" )
            .def( pybind11::init( []( double reference_temperature ) {
                return ThermalParameters{ reference_temperature };
            } ),
                pybind11::arg( "reference_temperature" ),
                "Build parameters from the reference temperature in K" )
            .def(
                "__repr__",
                []( const ThermalParameters& thermal ) {
                    return python_call_repr( "ThermalParameters",
                        { "reference_temperature="
                            + python_repr( thermal.reference_temperature ) } );
                },
                "Return an unambiguous description of the parameters, which "
                "can be evaluated" );
        def_readwrite_named( thermal_class, "reference_temperature",
            &ThermalParameters::reference_temperature,
            DOC( ThermalParameters, reference_temperature ) );
    }
} // namespace geode
