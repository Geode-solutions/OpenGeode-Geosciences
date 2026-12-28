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

#include "../../../docstrings.hpp"
#include <geode/bindings/python/doc.hpp>

#include <geode/bindings/python/model/model_vertex_check.hpp>

#include <geode/model/mixin/core/block.hpp>
#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/surface.hpp>

#include <geode/geosciences/explicit/representation/builder/structural_model_builder.hpp>

namespace geode
{
    void define_structural_model_builder( pybind11::module& module )
    {
        pybind11::class_< StructuralModelBuilder, BRepBuilder, FaultsBuilder3D,
            HorizonsBuilder3D, FaultBlocksBuilder3D,
            StratigraphicUnitsBuilder3D, EmbeddedWellsBuilder3D >(
            module, "StructuralModelBuilder", DOC( StructuralModelBuilder ) )
            .def( pybind11::init< StructuralModel& >(),
                pybind11::arg( "model" ), pybind11::keep_alive< 1, 2 >(),
                remember_model(),
                DOC( StructuralModelBuilder,
                    StructuralModelBuilder ) ", which is kept alive by the "
                                             "builder" )
            .def( "copy", &StructuralModelBuilder::copy,
                pybind11::arg( "model" ),
                pybind11::call_guard< pybind11::gil_scoped_release >(),
                DOC( StructuralModelBuilder, copy ) )
            .def( "add_fault",
                static_cast< const uuid& (StructuralModelBuilder::*) () >(
                    &StructuralModelBuilder::add_fault ),
                DOC( StructuralModelBuilder, add_fault__ ) )
            .def( "add_fault",
                static_cast< const uuid& (
                    StructuralModelBuilder::*) ( Fault3D::FAULT_TYPE ) >(
                    &StructuralModelBuilder::add_fault ),
                pybind11::arg( "type" ),
                DOC( StructuralModelBuilder, add_fault__type ) )
            .def( "add_fault",
                static_cast< void ( StructuralModelBuilder::* )(
                    const uuid& ) >( &StructuralModelBuilder::add_fault ),
                pybind11::arg( "fault_id" ),
                DOC( StructuralModelBuilder, add_fault__fault_id ) )
            .def( "add_fault",
                static_cast< void ( StructuralModelBuilder::* )(
                    const uuid&, Fault3D::FAULT_TYPE ) >(
                    &StructuralModelBuilder::add_fault ),
                pybind11::arg( "fault_id" ), pybind11::arg( "type" ),
                DOC( StructuralModelBuilder, add_fault__fault_id_type ) )
            .def( "add_horizon",
                static_cast< const uuid& (StructuralModelBuilder::*) () >(
                    &StructuralModelBuilder::add_horizon ),
                DOC( StructuralModelBuilder, add_horizon__ ) )
            .def( "add_horizon",
                static_cast< const uuid& (
                    StructuralModelBuilder::*) ( Horizon3D::CONTACT_TYPE ) >(
                    &StructuralModelBuilder::add_horizon ),
                pybind11::arg( "contact_type" ),
                DOC( StructuralModelBuilder, add_horizon__contact_type ) )
            .def( "add_horizon",
                static_cast< void ( StructuralModelBuilder::* )(
                    const uuid& ) >( &StructuralModelBuilder::add_horizon ),
                pybind11::arg( "horizon_id" ),
                DOC( StructuralModelBuilder, add_horizon__horizon_id ) )
            .def( "add_horizon",
                static_cast< void ( StructuralModelBuilder::* )(
                    const uuid&, Horizon3D::CONTACT_TYPE ) >(
                    &StructuralModelBuilder::add_horizon ),
                pybind11::arg( "horizon_id" ), pybind11::arg( "contact_type" ),
                DOC( StructuralModelBuilder,
                    add_horizon__horizon_id_contact_type ) )
            .def( "add_fault_block",
                static_cast< const uuid& (StructuralModelBuilder::*) () >(
                    &StructuralModelBuilder::add_fault_block ),
                DOC( StructuralModelBuilder, add_fault_block__ ) )
            .def( "add_fault_block",
                static_cast< void ( StructuralModelBuilder::* )(
                    const uuid& ) >( &StructuralModelBuilder::add_fault_block ),
                pybind11::arg( "fault_block_id" ),
                DOC( StructuralModelBuilder, add_fault_block__fault_block_id ) )
            .def( "add_stratigraphic_unit",
                static_cast< const uuid& (StructuralModelBuilder::*) () >(
                    &StructuralModelBuilder::add_stratigraphic_unit ),
                DOC( StructuralModelBuilder, add_stratigraphic_unit__ ) )
            .def( "add_stratigraphic_unit",
                static_cast< void ( StructuralModelBuilder::* )(
                    const uuid& ) >(
                    &StructuralModelBuilder::add_stratigraphic_unit ),
                pybind11::arg( "stratigraphic_unit_id" ),
                DOC( StructuralModelBuilder,
                    add_stratigraphic_unit__stratigraphic_unit_id ) )
            .def( "add_embedded_well",
                static_cast< const uuid& (StructuralModelBuilder::*) () >(
                    &StructuralModelBuilder::add_embedded_well ),
                DOC( StructuralModelBuilder, add_embedded_well__ ) )
            .def( "add_embedded_well",
                static_cast< void ( StructuralModelBuilder::* )(
                    const uuid& ) >(
                    &StructuralModelBuilder::add_embedded_well ),
                pybind11::arg( "embedded_well_id" ),
                DOC( StructuralModelBuilder,
                    add_embedded_well__embedded_well_id ) )
            .def( "remove_fault", &StructuralModelBuilder::remove_fault,
                pybind11::arg( "fault" ),
                DOC( StructuralModelBuilder,
                    remove_fault ) ". The object passed, and every other "
                                   "Python object of this Fault (from fault(), "
                                   "faults()...), refer to freed memory "
                                   "afterwards and must not be used: keep its "
                                   "uuid instead (has_fault)" )
            .def( "remove_horizon", &StructuralModelBuilder::remove_horizon,
                pybind11::arg( "horizon" ),
                DOC( StructuralModelBuilder,
                    remove_horizon ) ". The object passed, and every other "
                                     "Python object of this Horizon (from "
                                     "horizon(), horizons()...), refer to "
                                     "freed memory afterwards and must not be "
                                     "used: keep its uuid instead "
                                     "(has_horizon)" )
            .def( "remove_fault_block",
                &StructuralModelBuilder::remove_fault_block,
                pybind11::arg( "fault_block" ),
                DOC( StructuralModelBuilder,
                    remove_fault_block ) ". The object passed, and every other "
                                         "Python object of this FaultBlock "
                                         "(from fault_block(), "
                                         "fault_blocks()...), refer to freed "
                                         "memory afterwards and must not be "
                                         "used: keep its uuid instead "
                                         "(has_fault_block)" )
            .def( "remove_stratigraphic_unit",
                &StructuralModelBuilder::remove_stratigraphic_unit,
                pybind11::arg( "stratigraphic_unit" ),
                DOC( StructuralModelBuilder,
                    remove_stratigraphic_unit ) ". The object passed, and "
                                                "every other Python object of "
                                                "this StratigraphicUnit (from "
                                                "stratigraphic_unit(), "
                                                "stratigraphic_units()...), "
                                                "refer to freed memory "
                                                "afterwards and must not be "
                                                "used: keep its uuid instead "
                                                "(has_stratigraphic_unit)" )
            .def( "remove_embedded_well",
                &StructuralModelBuilder::remove_embedded_well,
                pybind11::arg( "embedded_well" ),
                DOC( StructuralModelBuilder,
                    remove_embedded_well ) ". The object passed, and every "
                                           "other Python object of this "
                                           "EmbeddedWell (from "
                                           "embedded_well(), "
                                           "embedded_wells()...), refer to "
                                           "freed memory afterwards and must "
                                           "not be used: keep its uuid "
                                           "instead "
                                           "(has_embedded_well)" )
            .def( "add_surface_in_fault",
                &StructuralModelBuilder::add_surface_in_fault,
                pybind11::arg( "surface" ), pybind11::arg( "fault" ),
                DOC( StructuralModelBuilder, add_surface_in_fault ) )
            .def( "add_surface_in_horizon",
                &StructuralModelBuilder::add_surface_in_horizon,
                pybind11::arg( "surface" ), pybind11::arg( "horizon" ),
                DOC( StructuralModelBuilder, add_surface_in_horizon ) )
            .def( "add_block_in_fault_block",
                &StructuralModelBuilder::add_block_in_fault_block,
                pybind11::arg( "block" ), pybind11::arg( "fault_block" ),
                DOC( StructuralModelBuilder, add_block_in_fault_block ) )
            .def( "add_block_in_stratigraphic_unit",
                &StructuralModelBuilder::add_block_in_stratigraphic_unit,
                pybind11::arg( "block" ), pybind11::arg( "stratigraphic_unit" ),
                DOC( StructuralModelBuilder, add_block_in_stratigraphic_unit ) )
            .def( "add_line_in_embedded_well",
                &StructuralModelBuilder::add_line_in_embedded_well,
                pybind11::arg( "line" ), pybind11::arg( "embedded_well" ),
                DOC( StructuralModelBuilder, add_line_in_embedded_well ) );
    }
} // namespace geode
