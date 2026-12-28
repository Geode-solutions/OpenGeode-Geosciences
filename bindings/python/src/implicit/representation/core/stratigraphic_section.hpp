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

#include <geode/geometry/bounding_box.hpp>
#include <geode/geometry/point.hpp>

#include <geode/mesh/core/edged_curve.hpp>

#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/surface.hpp>

#include <geode/geosciences/implicit/representation/core/stratigraphic_section.hpp>

namespace geode
{
    void define_stratigraphic_section( pybind11::module& module )
    {
        pybind11::class_< StratigraphicSection, ImplicitCrossSection,
            pybind11::smart_holder >(
            module, "StratigraphicSection", DOC( StratigraphicSection ) )
            .def( pybind11::init<>(),
                DOC( StratigraphicSection, StratigraphicSection ) )
            .def( pybind11::init( []( const StratigraphicSection& section ) {
                return section.clone();
            } ),
                pybind11::arg( "section" ),
                "Build a StratigraphicSection by cloning the section: a deep "
                "copy of its components, geometry, geological components, "
                "implicit values and stratigraphic locations" )
            .def( pybind11::init( []( ImplicitCrossSection& cross_section ) {
                return StratigraphicSection{ cross_section.clone() };
            } ),
                pybind11::arg( "implicit_section" ),
                "Build a StratigraphicSection from a clone of the "
                "ImplicitCrossSection, whose Surfaces get a stratigraphic "
                "location attribute" )
            .def( pybind11::init( []( CrossSection& cross_section ) {
                return StratigraphicSection{ cross_section.clone() };
            } ),
                pybind11::arg( "cross_section" ),
                "Build a StratigraphicSection from a clone of the "
                "CrossSection, whose Surfaces get an implicit and a "
                "stratigraphic location attribute" )
            .def(
                "__repr__",
                []( const StratigraphicSection& model ) {
                    return identifier_repr( model, "StratigraphicSection",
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
            .def( "clone", &StratigraphicSection::clone,
                DOC( StratigraphicSection, clone ) )
            .def(
                "stratigraphic_coordinates_from_vertex_id",
                []( const StratigraphicSection& section,
                    const Surface2D& surface, index_t vertex_id ) {
                    check_component_vertex(
                        "stratigraphic_coordinates_from_vertex_id", surface,
                        vertex_id );
                    return section.stratigraphic_coordinates(
                        surface, vertex_id );
                },
                pybind11::arg( "surface" ), pybind11::arg( "vertex_id" ),
                DOC( StratigraphicSection,
                    stratigraphic_coordinates__surface_vertex_id ) "\n\nRaise "
                                                                   "IndexError "
                                                                   "if the "
                                                                   "vertex is "
                                                                   "not in its "
                                                                   "mesh" )
            .def( "stratigraphic_coordinates_from_geometric_point",
                static_cast< std::optional< StratigraphicPoint2D > (
                    StratigraphicSection::* )(
                    const Surface2D&, const Point2D& ) const >(
                    &StratigraphicSection::stratigraphic_coordinates ),
                pybind11::arg( "surface" ), pybind11::arg( "geometric_point" ),
                DOC( StratigraphicSection,
                    stratigraphic_coordinates__surface_geometric_point ) )
            .def(
                "stratigraphic_coordinates_from_geometric_point_and_triangle_"
                "id",
                []( const StratigraphicSection& section,
                    const Surface2D& surface, const Point2D& geometric_point,
                    index_t polygon_id ) {
                    check_surface_polygon(
                        "stratigraphic_coordinates_from_geometric_point_and_"
                        "triangle_id",
                        surface, polygon_id );
                    return section.stratigraphic_coordinates(
                        surface, geometric_point, polygon_id );
                },
                pybind11::arg( "surface" ), pybind11::arg( "geometric_point" ),
                pybind11::arg( "polygon_id" ),
                DOC( StratigraphicSection,
                    stratigraphic_coordinates__surface_geometric_point_polygon_id ) "\n\nRaise IndexError if the polygon is not in its mesh" )
            .def( "geometric_coordinates_from_stratigraphic_point",
                static_cast< std::optional< Point2D > (
                    StratigraphicSection::* )(
                    const Surface2D&, const StratigraphicPoint2D& ) const >(
                    &StratigraphicSection::geometric_coordinates ),
                pybind11::arg( "surface" ),
                pybind11::arg( "stratigraphic_point" ),
                DOC( StratigraphicSection,
                    geometric_coordinates__surface_stratigraphic_point ) )
            .def(
                "geometric_coordinates_from_stratigraphic_point_and_triangle_"
                "id",
                []( const StratigraphicSection& section,
                    const Surface2D& surface,
                    const StratigraphicPoint2D& stratigraphic_point,
                    index_t polygon_id ) {
                    check_surface_polygon(
                        "geometric_coordinates_from_stratigraphic_point_and_"
                        "triangle_id",
                        surface, polygon_id );
                    return section.geometric_coordinates(
                        surface, stratigraphic_point, polygon_id );
                },
                pybind11::arg( "surface" ),
                pybind11::arg( "stratigraphic_point" ),
                pybind11::arg( "polygon_id" ),
                DOC( StratigraphicSection,
                    geometric_coordinates__surface_stratigraphic_point_polygon_id ) "\n\nRaise IndexError if the polygon is not in its mesh" )
            .def( "stratigraphic_containing_polygon",
                &StratigraphicSection::stratigraphic_containing_polygon,
                pybind11::arg( "surface" ),
                pybind11::arg( "stratigraphic_point" ),
                DOC( StratigraphicSection, stratigraphic_containing_polygon ) )
            .def( "stratigraphic_line",
                &StratigraphicSection::stratigraphic_line,
                pybind11::arg( "surface" ), pybind11::arg( "line" ),
                DOC( StratigraphicSection, stratigraphic_line ) )
            .def( "stratigraphic_bounding_box",
                &StratigraphicSection::stratigraphic_bounding_box,
                DOC( StratigraphicSection, stratigraphic_bounding_box ) )
            .def( "native_extension", &StratigraphicSection::native_extension,
                DOC( StratigraphicSection, native_extension ) )
            .def( "stratigraphic_section_component",
                &StratigraphicSection::component, pybind11::arg( "id" ),
                pybind11::return_value_policy::reference_internal,
                DOC( StratigraphicSection, component ) )
            .def( "stratigraphic_location_attribute_id",
                &StratigraphicSection::stratigraphic_location_attribute_id,
                pybind11::return_value_policy::reference_internal,
                DOC( StratigraphicSection,
                    stratigraphic_location_attribute_id ) );
    }
} // namespace geode
