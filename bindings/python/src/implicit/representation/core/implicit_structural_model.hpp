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
#include "../../index_check.hpp"
#include <geode/bindings/python/doc.hpp>

#include <geode/geometry/point.hpp>

#include <geode/model/mixin/core/block.hpp>

#include <geode/geosciences/implicit/representation/core/implicit_structural_model.hpp>

namespace geode
{
    void define_implicit_structural_model( pybind11::module& module )
    {
        pybind11::class_< ImplicitStructuralModel, StructuralModel,
            pybind11::smart_holder >(
            module, "ImplicitStructuralModel", DOC( ImplicitStructuralModel ) )
            .def( pybind11::init<>(),
                DOC( ImplicitStructuralModel, ImplicitStructuralModel ) )
            .def( pybind11::init( []( const ImplicitStructuralModel& model ) {
                return model.clone();
            } ),
                pybind11::arg( "model" ),
                "Build an ImplicitStructuralModel by cloning the model: a "
                "deep copy of its components, geometry, geological "
                "components, implicit values and horizons stack" )
            .def( pybind11::init( []( StructuralModel& model ) {
                return ImplicitStructuralModel{ model.clone() };
            } ),
                pybind11::arg( "structural_model" ),
                "Build an ImplicitStructuralModel from a clone of the "
                "StructuralModel, whose Blocks get an implicit attribute" )
            .def(
                "__repr__",
                []( const ImplicitStructuralModel& model ) {
                    return identifier_repr( model, "ImplicitStructuralModel",
                        { { "nb_corners", python_repr( model.nb_corners() ) },
                            { "nb_lines", python_repr( model.nb_lines() ) },
                            { "nb_surfaces",
                                python_repr( model.nb_surfaces() ) },
                            { "nb_blocks", python_repr( model.nb_blocks() ) },
                            { "nb_faults", python_repr( model.nb_faults() ) },
                            { "nb_horizons",
                                python_repr( model.nb_horizons() ) },
                            { "nb_fault_blocks",
                                python_repr( model.nb_fault_blocks() ) },
                            { "nb_stratigraphic_units",
                                python_repr( model.nb_stratigraphic_units() ) },
                            { "nb_embedded_wells",
                                python_repr( model.nb_embedded_wells() ) } } );
                },
                "Return an unambiguous description of the model: its type, "
                "its id, its name if it has one and its numbers of components "
                "and of geological components" )
            .def( "clone", &ImplicitStructuralModel::clone,
                DOC( ImplicitStructuralModel, clone ) )
            .def( "native_extension",
                &ImplicitStructuralModel::native_extension,
                DOC( ImplicitStructuralModel, native_extension ) )
            .def( "implicit_attribute_id",
                &ImplicitStructuralModel::implicit_attribute_id,
                pybind11::return_value_policy::reference_internal,
                DOC( ImplicitStructuralModel, implicit_attribute_id ) )
            .def(
                "implicit_value_from_vertex_id",
                []( const ImplicitStructuralModel& model, const Block3D& block,
                    index_t vertex_id ) {
                    check_component_vertex(
                        "implicit_value_from_vertex_id", block, vertex_id );
                    return model.implicit_value( block, vertex_id );
                },
                pybind11::arg( "block" ), pybind11::arg( "vertex_id" ),
                DOC( ImplicitStructuralModel,
                    implicit_value__block_vertex_id ) "\n\nRaise IndexError if "
                                                      "the vertex is not in "
                                                      "its mesh" )
            .def( "implicit_value_from_geometric_point",
                static_cast< std::optional< double > (
                    ImplicitStructuralModel::* )(
                    const Block3D&, const Point3D& ) const >(
                    &ImplicitStructuralModel::implicit_value ),
                pybind11::arg( "block" ), pybind11::arg( "point" ),
                DOC( ImplicitStructuralModel, implicit_value__block_point ) )
            .def(
                "implicit_value_from_geometric_point_and_tetra_id",
                []( const ImplicitStructuralModel& model, const Block3D& block,
                    const Point3D& point, index_t polyhedron_id ) {
                    check_block_polyhedron(
                        "implicit_value_from_geometric_point_and_tetra_id",
                        block, polyhedron_id );
                    return model.implicit_value( block, point, polyhedron_id );
                },
                pybind11::arg( "block" ), pybind11::arg( "point" ),
                pybind11::arg( "polyhedron_id" ),
                DOC( ImplicitStructuralModel,
                    implicit_value__block_point_polyhedron_id ) "\n\nRaise "
                                                                "IndexError if "
                                                                "the "
                                                                "polyhedron is "
                                                                "not in its "
                                                                "mesh" )
            .def( "containing_polyhedron",
                &ImplicitStructuralModel::containing_polyhedron,
                pybind11::arg( "block" ), pybind11::arg( "point" ),
                DOC( ImplicitStructuralModel, containing_polyhedron ) )
            .def( "horizons_stack", &ImplicitStructuralModel::horizons_stack,
                pybind11::return_value_policy::reference_internal,
                DOC( ImplicitStructuralModel, horizons_stack ) )
            .def( "horizon_implicit_value",
                &ImplicitStructuralModel::horizon_implicit_value,
                pybind11::arg( "horizon" ),
                DOC( ImplicitStructuralModel, horizon_implicit_value ) )
            .def( "implicit_value_is_above_horizon",
                &ImplicitStructuralModel::implicit_value_is_above_horizon,
                pybind11::arg( "implicit_function_value" ),
                pybind11::arg( "horizon" ),
                DOC(
                    ImplicitStructuralModel, implicit_value_is_above_horizon ) )
            .def_static( "has_implicit_value",
                &ImplicitStructuralModel::has_implicit_value,
                pybind11::arg( "implicit_function_value" ),
                DOC( ImplicitStructuralModel, has_implicit_value ) )
            .def( "containing_stratigraphic_unit",
                &ImplicitStructuralModel::containing_stratigraphic_unit,
                pybind11::arg( "implicit_function_value" ),
                DOC( ImplicitStructuralModel, containing_stratigraphic_unit ) )
            .def( "implicit_structural_model_component",
                &ImplicitStructuralModel::component, pybind11::arg( "id" ),
                pybind11::return_value_policy::reference_internal,
                DOC( ImplicitStructuralModel, component ) );
        // Plain class attribute: a static property getter has an unnamed
        // argument, which test-py-signatures rejects
        module.attr( "ImplicitStructuralModel" ).attr( "NO_IMPLICIT_VALUE" ) =
            ImplicitStructuralModel::NO_IMPLICIT_VALUE;
    }
} // namespace geode
