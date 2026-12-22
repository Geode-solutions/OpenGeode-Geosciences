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

#include <geode/bindings/python/model/model_vertex_check.hpp>

#include <geode/geometry/point.hpp>

#include <geode/geosciences/implicit/representation/builder/stratigraphic_model_builder.hpp>

namespace geode
{
    void define_stratigraphic_model_builder( pybind11::module& module )
    {
        pybind11::class_< StratigraphicModelBuilder,
            ImplicitStructuralModelBuilder >( module,
            "StratigraphicModelBuilder", DOC( StratigraphicModelBuilder ) )
            .def( pybind11::init< StratigraphicModel& >(),
                pybind11::arg( "stratigraphic_model" ),
                pybind11::keep_alive< 1, 2 >(), remember_model(),
                DOC( StratigraphicModelBuilder,
                    StratigraphicModelBuilder ) ", which is kept alive by the "
                                                "builder" )
            .def( "copy", &StratigraphicModelBuilder::copy,
                pybind11::arg( "stratigraphic_model" ),
                pybind11::call_guard< pybind11::gil_scoped_release >(),
                DOC( StratigraphicModelBuilder, copy ) )
            .def( "instantiate_stratigraphic_attribute_on_blocks",
                &StratigraphicModelBuilder::
                    instantiate_stratigraphic_attribute_on_blocks,
                DOC( StratigraphicModelBuilder,
                    instantiate_stratigraphic_attribute_on_blocks ) )
            .def( "reinitialize_stratigraphic_query_trees",
                &StratigraphicModelBuilder::
                    reinitialize_stratigraphic_query_trees,
                DOC( StratigraphicModelBuilder,
                    reinitialize_stratigraphic_query_trees ) )
            .def(
                "set_stratigraphic_location",
                []( StratigraphicModelBuilder& builder, const Block3D& block,
                    index_t vertex_id, Point2D location ) {
                    check_component_vertex(
                        "set_stratigraphic_location", block, vertex_id );
                    builder.set_stratigraphic_location(
                        block, vertex_id, std::move( location ) );
                },
                pybind11::arg( "block" ), pybind11::arg( "vertex_id" ),
                pybind11::arg( "value" ),
                DOC( StratigraphicModelBuilder,
                    set_stratigraphic_location ) "\n\nRaise IndexError if the "
                                                 "vertex is not in its mesh" )
            .def(
                "set_stratigraphic_coordinates",
                []( StratigraphicModelBuilder& builder, const Block3D& block,
                    index_t vertex_id, const StratigraphicPoint3D& value ) {
                    check_component_vertex(
                        "set_stratigraphic_coordinates", block, vertex_id );
                    builder.set_stratigraphic_coordinates(
                        block, vertex_id, value );
                },
                pybind11::arg( "block" ), pybind11::arg( "vertex_id" ),
                pybind11::arg( "value" ),
                DOC( StratigraphicModelBuilder,
                    set_stratigraphic_coordinates ) "\n\nRaise IndexError if "
                                                    "the vertex is not in its "
                                                    "mesh" )
            .def(
                "import_old_stratigraphic_attribute_values_from_attribute_name",
                &StratigraphicModelBuilder::
                    import_old_stratigraphic_attribute_values_from_attribute_name,
                pybind11::arg( "attribute_name" ),
                DOC( StratigraphicModelBuilder,
                    import_old_stratigraphic_attribute_values_from_attribute_name ) )
            .def( "copy_stratigraphic_attribute_values",
                &StratigraphicModelBuilder::copy_stratigraphic_attribute_values,
                pybind11::arg( "mapping" ), pybind11::arg( "other_model" ),
                DOC( StratigraphicModelBuilder,
                    copy_stratigraphic_attribute_values ) );
    }
} // namespace geode
