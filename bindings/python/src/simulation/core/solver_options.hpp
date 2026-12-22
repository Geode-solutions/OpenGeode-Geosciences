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

#include <geode/geosciences/simulation/core/solver_options.hpp>

namespace geode
{
    void define_solver_options( pybind11::module& module )
    {
        pybind11::class_< SolverOptions >(
            module, "SolverOptions", DOC( SolverOptions ) )
            .def( pybind11::init<>(), "Build empty options" )
            .def( "set", &SolverOptions::set, pybind11::arg( "simulator" ),
                pybind11::arg( "key" ), pybind11::arg( "value" ),
                DOC( SolverOptions, set ) )
            .def( "get", &SolverOptions::get, pybind11::arg( "simulator" ),
                pybind11::arg( "key" ), DOC( SolverOptions, get ) )
            .def( "options", &SolverOptions::options,
                pybind11::arg( "simulator" ),
                DOC( SolverOptions, options ) "\n\nReturned as a dict." );
    }
} // namespace geode
