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

#include <geode/geosciences/simulation/core/flow_model.hpp>
#include <geode/geosciences/simulation/core/fluid.hpp>

namespace geode
{
    void define_flow_model( pybind11::module& module )
    {
        pybind11::native_enum< COMPOSITION_BASIS >(
            module, "CompositionBasis", "enum.Enum", DOC( COMPOSITION_BASIS ) )
            .value( "mole", COMPOSITION_BASIS::mole )
            .value( "mass", COMPOSITION_BASIS::mass )
            .finalize();
        pybind11::class_< FlowModel, pybind11::smart_holder >(
            module, "FlowModel", DOC( FlowModel ) )
            .def( "type_name", &FlowModel::type_name,
                DOC( FlowModel, type_name ) )
            .def( "has_fluid", &FlowModel::has_fluid,
                DOC( FlowModel, has_fluid ) )
            .def( "fluid", &FlowModel::shared_fluid,
                DOC( FlowModel, shared_fluid ) )
            .def( "set_fluid", &FlowModel::set_fluid, pybind11::arg( "fluid" ),
                DOC( FlowModel, set_fluid ) );
        pybind11::class_< SinglePhaseFlow, FlowModel, pybind11::smart_holder >(
            module, "SinglePhaseFlow", DOC( SinglePhaseFlow ) )
            .def(
                pybind11::init<>(), "Build a single phase flow, without fluid" )
            .def_static( "type_name_static", &SinglePhaseFlow::type_name_static,
                DOC( SinglePhaseFlow, type_name_static ) );
        pybind11::class_< MultiphaseFlow, FlowModel, pybind11::smart_holder >(
            module, "MultiphaseFlow", DOC( MultiphaseFlow ) )
            .def( pybind11::init<>(), DOC( MultiphaseFlow, MultiphaseFlow__ ) )
            .def( pybind11::init< COMPOSITION_BASIS >(),
                pybind11::arg( "basis" ),
                DOC( MultiphaseFlow, MultiphaseFlow__basis ) )
            .def_static( "type_name_static", &MultiphaseFlow::type_name_static,
                DOC( MultiphaseFlow, type_name_static ) )
            .def(
                "basis", &MultiphaseFlow::basis, DOC( MultiphaseFlow, basis ) );
    }
} // namespace geode
