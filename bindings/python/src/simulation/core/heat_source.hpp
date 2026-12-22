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

#include <geode/geosciences/simulation/core/heat_source.hpp>

namespace geode
{
    void define_heat_source( pybind11::module& module )
    {
        pybind11::class_< TimedPower > power_class(
            module, "TimedPower", DOC( TimedPower ) );
        power_class
            .def( pybind11::init<>(), "Build a null power at the time 0" )
            .def( pybind11::init( []( double time, double power ) {
                return TimedPower{ time, power };
            } ),
                pybind11::arg( "time" ), pybind11::arg( "power" ),
                "Build a timed power from its time in s and its power in W" )
            .def(
                "__repr__",
                []( const TimedPower& value ) {
                    return python_call_repr( "TimedPower",
                        { "time=" + python_repr( value.time ),
                            "power=" + python_repr( value.power ) } );
                },
                "Return an unambiguous description of the power, which can be "
                "evaluated" );
        def_readwrite_named(
            power_class, "time", &TimedPower::time, DOC( TimedPower, time ) );
        def_readwrite_named( power_class, "power", &TimedPower::power,
            DOC( TimedPower, power ) );

        pybind11::class_< HeatSource > source_class(
            module, "HeatSource", DOC( HeatSource ) );
        source_class
            .def( pybind11::init<>(),
                "Build a point heat source with no name and no power" )
            .def( pybind11::init(
                      []( std::string name, std::optional< uuid > block,
                          std::vector< TimedPower > powers ) {
                          return HeatSource{ std::move( name ),
                              std::move( block ), std::move( powers ) };
                      } ),
                pybind11::arg( "name" ), pybind11::arg( "block" ),
                pybind11::arg( "powers" ),
                "Build a heat source from its name, its Block (None for a "
                "point heat source) and its list of TimedPower (a single one "
                "for a constant power)" )
            .def(
                "__repr__",
                []( const HeatSource& source ) {
                    return python_call_repr( "HeatSource",
                        { "name=" + python_repr( source.name ),
                            "block=" + python_repr( source.block ),
                            "powers=" + python_repr( source.powers ) } );
                },
                "Return an unambiguous description of the heat source, which "
                "can be evaluated" );
        def_readwrite_named(
            source_class, "name", &HeatSource::name, DOC( HeatSource, name ) );
        def_readwrite_named( source_class, "block", &HeatSource::block,
            DOC( HeatSource, block ) );
        def_readwrite_named( source_class, "powers", &HeatSource::powers,
            DOC( HeatSource, powers ) );
    }
} // namespace geode
