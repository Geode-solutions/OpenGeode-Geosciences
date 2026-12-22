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

#include <geode/geosciences/implicit/representation/builder/implicit_cross_section_builder.hpp>

namespace geode
{
    void define_implicit_cross_section_builder( pybind11::module& module )
    {
        pybind11::class_< ImplicitCrossSectionBuilder, CrossSectionBuilder >(
            module, "ImplicitCrossSectionBuilder",
            DOC( ImplicitCrossSectionBuilder ) )
            .def( pybind11::init< ImplicitCrossSection& >(),
                pybind11::arg( "implicit_section" ),
                pybind11::keep_alive< 1, 2 >(), remember_model(),
                DOC( ImplicitCrossSectionBuilder,
                    ImplicitCrossSectionBuilder ) ", which is kept alive by "
                                                  "the builder" )
            .def( "copy", &ImplicitCrossSectionBuilder::copy,
                pybind11::arg( "implicit_section" ),
                pybind11::call_guard< pybind11::gil_scoped_release >(),
                DOC( ImplicitCrossSectionBuilder, copy ) )
            .def( "instantiate_implicit_attribute_on_surfaces",
                &ImplicitCrossSectionBuilder::
                    instantiate_implicit_attribute_on_surfaces,
                DOC( ImplicitCrossSectionBuilder,
                    instantiate_implicit_attribute_on_surfaces ) )
            .def(
                "set_implicit_value",
                []( ImplicitCrossSectionBuilder& builder,
                    const Surface2D& surface, index_t vertex_id,
                    double value ) {
                    check_component_vertex(
                        "set_implicit_value", surface, vertex_id );
                    builder.set_implicit_value( surface, vertex_id, value );
                },
                pybind11::arg( "surface" ), pybind11::arg( "vertex_id" ),
                pybind11::arg( "value" ),
                DOC( ImplicitCrossSectionBuilder,
                    set_implicit_value ) "\n\nRaise IndexError if the vertex "
                                         "is not in its mesh" )
            .def(
                "set_horizons_stack",
                []( ImplicitCrossSectionBuilder& builder,
                    HorizonsStack2D& horizons_stack ) {
                    builder.set_horizons_stack( horizons_stack.clone() );
                },
                pybind11::arg( "horizons_stack" ),
                "Set a clone of the HorizonsStack associated with the cross "
                "section"
                ". The previous HorizonsStack is destroyed: the objects "
                "returned before by horizons_stack() and "
                "horizons_stack_builder(), and every Python object of its "
                "Horizons and StratigraphicUnits, refer to freed memory "
                "afterwards and must not be used: get them again" )
            .def( "set_horizon_implicit_value",
                &ImplicitCrossSectionBuilder::set_horizon_implicit_value,
                pybind11::arg( "horizon" ), pybind11::arg( "isovalue" ),
                DOC( ImplicitCrossSectionBuilder, set_horizon_implicit_value ) )
            .def( "horizons_stack_builder",
                &ImplicitCrossSectionBuilder::horizons_stack_builder,
                pybind11::keep_alive< 0, 1 >(),
                DOC( ImplicitCrossSectionBuilder,
                    horizons_stack_builder ) ", which keeps this builder "
                                             "alive" )
            .def( "reinitialize_implicit_query_trees",
                &ImplicitCrossSectionBuilder::reinitialize_implicit_query_trees,
                DOC( ImplicitCrossSectionBuilder,
                    reinitialize_implicit_query_trees ) )
            .def( "import_old_implicit_attribute_values_from_attribute_name",
                &ImplicitCrossSectionBuilder::
                    import_old_implicit_attribute_values_from_attribute_name,
                pybind11::arg( "old_implicit_attribute_name" ),
                DOC( ImplicitCrossSectionBuilder,
                    import_old_implicit_attribute_values_from_attribute_name ) )
            .def( "import_old_implicit_attribute_values_from_attribute_id",
                &ImplicitCrossSectionBuilder::
                    import_old_implicit_attribute_values_from_attribute_id,
                pybind11::arg( "old_implicit_attribute_id" ),
                DOC( ImplicitCrossSectionBuilder,
                    import_old_implicit_attribute_values_from_attribute_id ) );
    }
} // namespace geode
