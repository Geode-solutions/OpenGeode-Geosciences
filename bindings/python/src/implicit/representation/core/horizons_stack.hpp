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

#include <geode/geometry/point.hpp>

#include <geode/geosciences/implicit/representation/core/horizons_stack.hpp>

#define PYTHON_HORIZONS_STACK_RANGE( dimension, function, type, what, order )  \
    .def(                                                                      \
        #function,                                                             \
        []( const HorizonsStack< dimension >& stack ) {                        \
            std::vector< const type< dimension >* > components;                \
            for( const auto& component : stack.function() )                    \
            {                                                                  \
                components.push_back( &component );                            \
            }                                                                  \
            return components;                                                 \
        },                                                                     \
        pybind11::return_value_policy::reference_internal,                     \
        "Return the " what " of the stack, ordered from " order ". The "       \
        "list is empty (with a warning) while the top and bottom horizons "    \
        "are not computed (compute_top_and_bottom_horizons of the builder)" )

#define PYTHON_HORIZONS_STACK( dimension )                                     \
    const auto name##dimension =                                               \
        "HorizonsStack" + std::to_string( dimension ) + "D";                   \
    pybind11::class_< HorizonsStack##dimension##D, StratigraphicRelationships, \
        Horizons##dimension##D, StratigraphicUnits##dimension##D, Identifier,  \
        pybind11::smart_holder >(                                              \
        module, name##dimension.c_str(), DOC( HorizonsStack ) )                \
        .def( pybind11::init<>(), DOC( HorizonsStack, HorizonsStack ) )        \
        .def( pybind11::init( []( const HorizonsStack##dimension##D& stack ) { \
            return stack.clone();                                              \
        } ),                                                                   \
            pybind11::arg( "stack" ),                                          \
            "Build a HorizonsStack by cloning the stack: a deep copy of its "  \
            "components, relations and identifier" )                           \
        .def( "clone", &HorizonsStack##dimension##D::clone,                    \
            DOC( HorizonsStack, clone ) )                                      \
        .def(                                                                  \
            "__repr__",                                                        \
            []( const HorizonsStack##dimension##D& stack ) {                   \
                return identifier_repr( stack,                                 \
                    "HorizonsStack" + std::to_string( dimension ) + "D",       \
                    { { "nb_horizons", python_repr( stack.nb_horizons() ) },   \
                        { "nb_stratigraphic_units",                            \
                            python_repr(                                       \
                                stack.nb_stratigraphic_units() ) } } );        \
            },                                                                 \
            "Return an unambiguous description of the stack: its type, its "   \
            "id, its name if it has one and its numbers of horizons and "      \
            "stratigraphic units" )                                            \
        .def( "string", &HorizonsStack##dimension##D::string,                  \
            DOC( HorizonsStack, string ) )                                     \
        .def( "native_extension",                                              \
            &HorizonsStack##dimension##D::native_extension,                    \
            DOC( HorizonsStack, native_extension ) )                           \
        .def( "top_horizon", &HorizonsStack##dimension##D::top_horizon,        \
            DOC( HorizonsStack, top_horizon ) )                                \
        .def( "bottom_horizon", &HorizonsStack##dimension##D::bottom_horizon,  \
            DOC( HorizonsStack, bottom_horizon ) )                             \
        .def( "is_conformal_above",                                            \
            &HorizonsStack##dimension##D::is_conformal_above,                  \
            pybind11::arg( "component" ),                                      \
            DOC( HorizonsStack, is_conformal_above ) )                         \
        .def( "is_conformal_under",                                            \
            &HorizonsStack##dimension##D::is_conformal_under,                  \
            pybind11::arg( "component" ),                                      \
            DOC( HorizonsStack, is_conformal_under ) )                         \
            PYTHON_HORIZONS_STACK_RANGE( dimension, bottom_to_top_horizons,    \
                Horizon, "Horizons", "the bottom to the top" )                 \
                PYTHON_HORIZONS_STACK_RANGE( dimension, bottom_to_top_units,   \
                    StratigraphicUnit, "StratigraphicUnits",                   \
                    "the bottom to the top" )                                  \
                    PYTHON_HORIZONS_STACK_RANGE( dimension,                    \
                        top_to_bottom_horizons, Horizon, "Horizons",           \
                        "the top to the bottom" )                              \
                        PYTHON_HORIZONS_STACK_RANGE( dimension,                \
                            top_to_bottom_units, StratigraphicUnit,            \
                            "StratigraphicUnits", "the top to the bottom" )    \
        .def( "horizon_stack_component",                                       \
            &HorizonsStack< dimension >::component, pybind11::arg( "id" ),     \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( HorizonsStack, component ) )

namespace geode
{
    void define_horizons_stack( pybind11::module& module )
    {
        PYTHON_HORIZONS_STACK( 2 );
        PYTHON_HORIZONS_STACK( 3 );
    }
} // namespace geode
