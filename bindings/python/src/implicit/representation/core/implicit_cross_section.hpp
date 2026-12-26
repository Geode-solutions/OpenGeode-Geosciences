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

#include <geode/geosciences/implicit/representation/core/implicit_cross_section.hpp>

namespace geode
{
    void define_implicit_cross_section( pybind11::module& module )
    {
        pybind11::class_< ImplicitCrossSection, CrossSection,
            pybind11::smart_holder >(
            module, "ImplicitCrossSection", DOC( ImplicitCrossSection ) )
            .def( pybind11::init<>(),
                DOC( ImplicitCrossSection, ImplicitCrossSection ) )
            .def( pybind11::init( []( const ImplicitCrossSection& section ) {
                return section.clone();
            } ),
                pybind11::arg( "section" ),
                "Build an ImplicitCrossSection by cloning the section: a "
                "deep copy of its components, geometry, geological "
                "components, implicit values and horizons stack" )
            .def( pybind11::init( []( CrossSection& cross_section ) {
                return ImplicitCrossSection{ cross_section.clone() };
            } ),
                pybind11::arg( "cross_section" ),
                "Build an ImplicitCrossSection from a clone of the "
                "CrossSection, whose Surfaces get an implicit attribute" )
            .def(
                "__repr__",
                []( const ImplicitCrossSection& model ) {
                    return identifier_repr( model, "ImplicitCrossSection",
                        { { "nb_corners", python_repr( model.nb_corners() ) },
                            { "nb_lines", python_repr( model.nb_lines() ) },
                            { "nb_surfaces",
                                python_repr( model.nb_surfaces() ) },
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
                "Return an unambiguous description of the cross section: its "
                "type, its id, its name if it has one and its numbers of "
                "components and of geological components" )
            .def( "clone", &ImplicitCrossSection::clone,
                DOC( ImplicitCrossSection, clone ) )
            .def( "native_extension", &ImplicitCrossSection::native_extension,
                DOC( ImplicitCrossSection, native_extension ) )
            .def( "implicit_attribute_id",
                &ImplicitCrossSection::implicit_attribute_id,
                pybind11::return_value_policy::reference_internal,
                DOC( ImplicitCrossSection, implicit_attribute_id ) )
            .def(
                "implicit_value_from_vertex_id",
                []( const ImplicitCrossSection& section,
                    const Surface2D& surface, index_t vertex_id ) {
                    check_component_vertex(
                        "implicit_value_from_vertex_id", surface, vertex_id );
                    return section.implicit_value( surface, vertex_id );
                },
                pybind11::arg( "surface" ), pybind11::arg( "vertex_id" ),
                DOC( ImplicitCrossSection,
                    implicit_value__surface_vertex_id ) "\n\nRaise IndexError "
                                                        "if the vertex is not "
                                                        "in its mesh" )
            .def( "implicit_value_from_geometric_point",
                static_cast< std::optional< double > (
                    ImplicitCrossSection::* )(
                    const Surface2D&, const Point2D& ) const >(
                    &ImplicitCrossSection::implicit_value ),
                pybind11::arg( "surface" ), pybind11::arg( "point" ),
                DOC( ImplicitCrossSection, implicit_value__surface_point ) )
            .def(
                "implicit_value_from_geometric_point_and_triangle_id",
                []( const ImplicitCrossSection& section,
                    const Surface2D& surface, const Point2D& point,
                    index_t polygon_id ) {
                    check_surface_polygon(
                        "implicit_value_from_geometric_point_and_triangle_id",
                        surface, polygon_id );
                    return section.implicit_value( surface, point, polygon_id );
                },
                pybind11::arg( "surface" ), pybind11::arg( "point" ),
                pybind11::arg( "polygon_id" ),
                DOC( ImplicitCrossSection,
                    implicit_value__surface_point_polygon_id ) "\n\nRaise "
                                                               "IndexError if "
                                                               "the polygon is "
                                                               "not in its "
                                                               "mesh" )
            .def( "containing_polygon",
                &ImplicitCrossSection::containing_polygon,
                pybind11::arg( "surface" ), pybind11::arg( "point" ),
                DOC( ImplicitCrossSection, containing_polygon ) )
            .def( "horizons_stack", &ImplicitCrossSection::horizons_stack,
                pybind11::return_value_policy::reference_internal,
                DOC( ImplicitCrossSection, horizons_stack ) )
            .def( "horizon_implicit_value",
                &ImplicitCrossSection::horizon_implicit_value,
                pybind11::arg( "horizon" ),
                DOC( ImplicitCrossSection, horizon_implicit_value ) )
            .def( "implicit_value_is_above_horizon",
                &ImplicitCrossSection::implicit_value_is_above_horizon,
                pybind11::arg( "implicit_function_value" ),
                pybind11::arg( "horizon" ),
                DOC( ImplicitCrossSection, implicit_value_is_above_horizon ) )
            .def_static( "has_implicit_value",
                &ImplicitCrossSection::has_implicit_value,
                pybind11::arg( "implicit_function_value" ),
                DOC( ImplicitCrossSection, has_implicit_value ) )
            .def( "containing_stratigraphic_unit",
                &ImplicitCrossSection::containing_stratigraphic_unit,
                pybind11::arg( "implicit_function_value" ),
                DOC( ImplicitCrossSection, containing_stratigraphic_unit ) )
            .def( "implicit_cross_section_component",
                &ImplicitCrossSection::component, pybind11::arg( "id" ),
                pybind11::return_value_policy::reference_internal,
                DOC( ImplicitCrossSection, component ) );
        // Plain class attribute: a static property getter has an unnamed
        // argument, which test-py-signatures rejects
        module.attr( "ImplicitCrossSection" ).attr( "NO_IMPLICIT_VALUE" ) =
            ImplicitCrossSection::NO_IMPLICIT_VALUE;
    }
} // namespace geode
