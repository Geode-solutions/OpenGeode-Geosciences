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

#include <geode/geometry/bounding_box.hpp>

#include <geode/geosciences/explicit/representation/core/well.hpp>

namespace geode
{
    void define_well( pybind11::module& module )
    {
        pybind11::class_< Well, Wire, Horizons1D, StratigraphicUnits1D,
            pybind11::smart_holder >( module, "Well",
            "Wire composed of Horizons (as Corners) and StratigraphicUnits "
            "(as Lines). It is modified through WellBuilder; besides its own "
            "methods it inherits those of Wire, Horizons1D and "
            "StratigraphicUnits1D" )
            .def( pybind11::init<>(), "Build an empty Well" )
            .def( pybind11::init( []( const Well& well ) {
                return well.clone();
            } ),
                pybind11::arg( "well" ),
                "Build a Well by cloning the well: a deep copy of its "
                "components, geometry, relationships, geological components "
                "and identifier" )
            .def( pybind11::init( []( Wire& wire ) {
                return Well{ wire.clone() };
            } ),
                pybind11::arg( "wire" ),
                "Build a Well from a clone of the Wire, without geological "
                "component" )
            .def(
                "__repr__",
                []( const Well& model ) {
                    return identifier_repr( model, "Well",
                        { { "nb_corners", python_repr( model.nb_corners() ) },
                            { "nb_lines", python_repr( model.nb_lines() ) },
                            { "nb_horizons",
                                python_repr( model.nb_horizons() ) },
                            { "nb_stratigraphic_units",
                                python_repr(
                                    model.nb_stratigraphic_units() ) } } );
                },
                "Return an unambiguous description of the well: its type, its "
                "id, its name if it has one and its numbers of components and "
                "of geological components" )
            .def( "clone", &Well::clone,
                "Return a deep copy of the well, with its geological "
                "components" )
            .def(
                "horizon_items",
                []( const Well& well, const Horizon1D& horizon ) {
                    std::vector< const Corner1D* > components;
                    for( const auto& component : well.horizon_items( horizon ) )
                    {
                        components.push_back( &component );
                    }
                    return components;
                },
                pybind11::arg( "horizon" ),
                pybind11::return_value_policy::reference_internal,
                "Return the Corners of the Horizon" )
            .def(
                "stratigraphic_unit_items",
                []( const Well& well,
                    const StratigraphicUnit1D& stratigraphic_unit ) {
                    std::vector< const Line1D* > components;
                    for( const auto& component :
                        well.stratigraphic_unit_items( stratigraphic_unit ) )
                    {
                        components.push_back( &component );
                    }
                    return components;
                },
                pybind11::arg( "stratigraphic_unit" ),
                pybind11::return_value_policy::reference_internal,
                "Return the Lines of the StratigraphicUnit" )
            .def( "is_horizon_item", &Well::is_horizon_item,
                pybind11::arg( "corner" ), pybind11::arg( "horizon" ),
                "Return True if the Corner belongs to the Horizon" )
            .def( "is_stratigraphic_unit_item",
                &Well::is_stratigraphic_unit_item, pybind11::arg( "line" ),
                pybind11::arg( "stratigraphic_unit" ),
                "Return True if the Line belongs to the StratigraphicUnit" )
            .def( "native_extension", &Well::native_extension,
                "Return the extension of the native file format of the well "
                "(og_well)" )
            .def( "well_component", &Well::component, pybind11::arg( "id" ),
                pybind11::return_value_policy::reference_internal,
                "Return the component (mesh component, collection, horizon or "
                "stratigraphic unit) with the given uuid; raise an error if "
                "the well has none" );
    }
} // namespace geode
