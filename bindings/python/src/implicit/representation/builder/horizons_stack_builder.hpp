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

#include <geode/geosciences/implicit/representation/builder/horizons_stack_builder.hpp>

#include <geode/geosciences/implicit/representation/core/horizons_stack.hpp>

#define PYTHON_HORIZONS_STACK_BUILDER( dimension )                             \
    using Builder##dimension = HorizonsStackBuilder##dimension##D;             \
    using Stack##dimension = HorizonsStack##dimension##D;                      \
    using Info##dimension = Builder##dimension::InsertedHorizonInfo;           \
    const auto info_name##dimension =                                          \
        "InsertedHorizonInfo" + std::to_string( dimension ) + "D";             \
    pybind11::class_< Info##dimension > info_class##dimension( module,         \
        info_name##dimension.c_str(),                                          \
        DOC( HorizonsStackBuilder, InsertedHorizonInfo ) );                    \
    def_readwrite_named( info_class##dimension, "new_horizon_id",              \
        &Info##dimension::new_horizon_id,                                      \
        DOC( HorizonsStackBuilder, InsertedHorizonInfo, new_horizon_id ) );    \
    def_readwrite_named( info_class##dimension, "strati_unit_above_id",        \
        &Info##dimension::strati_unit_above_id,                                \
        DOC( HorizonsStackBuilder, InsertedHorizonInfo,                        \
            strati_unit_above_id ) );                                          \
    def_readwrite_named( info_class##dimension, "strati_unit_under_id",        \
        &Info##dimension::strati_unit_under_id,                                \
        DOC( HorizonsStackBuilder, InsertedHorizonInfo,                        \
            strati_unit_under_id ) );                                          \
    info_class##dimension.def(                                                 \
        "__repr__",                                                            \
        []( const Info##dimension& info ) {                                    \
            return python_call_repr(                                           \
                "InsertedHorizonInfo" + std::to_string( dimension ) + "D",     \
                { "new_horizon_id=" + python_repr( info.new_horizon_id ),      \
                    "strati_unit_above_id="                                    \
                        + python_repr( info.strati_unit_above_id ),            \
                    "strati_unit_under_id="                                    \
                        + python_repr( info.strati_unit_under_id ) } );        \
        },                                                                     \
        "Return a description of the three uuids" );                           \
    const auto name##dimension =                                               \
        "HorizonsStackBuilder" + std::to_string( dimension ) + "D";            \
    pybind11::class_< Builder##dimension, StratigraphicRelationshipsBuilder,   \
        HorizonsBuilder##dimension##D,                                         \
        StratigraphicUnitsBuilder##dimension##D, IdentifierBuilder >(          \
        module, name##dimension.c_str(), DOC( HorizonsStackBuilder ) )         \
        .def( pybind11::init< Stack##dimension& >(),                           \
            pybind11::arg( "horizons_stack" ), pybind11::keep_alive< 1, 2 >(), \
            DOC( HorizonsStackBuilder,                                         \
                HorizonsStackBuilder ) ", which is kept alive by the "         \
                                       "builder" )                             \
        .def( "copy",                                                          \
            static_cast< ModelCopyMapping ( Builder##dimension::* )(           \
                const Stack##dimension& ) >( &Builder##dimension::copy ),      \
            pybind11::arg( "horizons_stack" ),                                 \
            pybind11::call_guard< pybind11::gil_scoped_release >(),            \
            DOC( HorizonsStackBuilder, copy__horizons_stack ) )                \
        .def( "copy",                                                          \
            static_cast< void ( Builder##dimension::* )( ModelCopyMapping&,    \
                const Stack##dimension& ) >( &Builder##dimension::copy ),      \
            pybind11::arg( "mapping" ), pybind11::arg( "horizons_stack" ),     \
            pybind11::call_guard< pybind11::gil_scoped_release >(),            \
            DOC( HorizonsStackBuilder, copy__mapping_horizons_stack ) )        \
        .def( "copy_components",                                               \
            static_cast< ModelCopyMapping ( Builder##dimension::* )(           \
                const Stack##dimension& ) >(                                   \
                &Builder##dimension::copy_components ),                        \
            pybind11::arg( "horizons_stack" ),                                 \
            pybind11::call_guard< pybind11::gil_scoped_release >(),            \
            DOC( HorizonsStackBuilder, copy_components__horizons_stack ) )     \
        .def( "copy_components",                                               \
            static_cast< void ( Builder##dimension::* )(                       \
                ModelCopyMapping&, const Stack##dimension& ) >(                \
                &Builder##dimension::copy_components ),                        \
            pybind11::arg( "mapping" ), pybind11::arg( "horizons_stack" ),     \
            pybind11::call_guard< pybind11::gil_scoped_release >(),            \
            DOC( HorizonsStackBuilder,                                         \
                copy_components__mapping_horizons_stack ) )                    \
        .def( "add_horizon",                                                   \
            static_cast< const uuid& (Builder##dimension::*) () >(             \
                &Builder##dimension::add_horizon ),                            \
            DOC( HorizonsStackBuilder, add_horizon__ ) )                       \
        .def( "add_horizon",                                                   \
            static_cast< void ( Builder##dimension::* )( uuid ) >(             \
                &Builder##dimension::add_horizon ),                            \
            pybind11::arg( "horizon_id" ),                                     \
            DOC( HorizonsStackBuilder, add_horizon__horizon_id ) )             \
        .def( "add_stratigraphic_unit",                                        \
            static_cast< const uuid& (Builder##dimension::*) () >(             \
                &Builder##dimension::add_stratigraphic_unit ),                 \
            DOC( HorizonsStackBuilder, add_stratigraphic_unit__ ) )            \
        .def( "add_stratigraphic_unit",                                        \
            static_cast< void ( Builder##dimension::* )( uuid ) >(             \
                &Builder##dimension::add_stratigraphic_unit ),                 \
            pybind11::arg( "stratigraphic_unit_id" ),                          \
            DOC( HorizonsStackBuilder,                                         \
                add_stratigraphic_unit__stratigraphic_unit_id ) )              \
        .def( "set_horizon_above", &Builder##dimension::set_horizon_above,     \
            pybind11::arg( "horizon_above" ),                                  \
            pybind11::arg( "strati_unit_under" ),                              \
            DOC( HorizonsStackBuilder, set_horizon_above ) )                   \
        .def( "set_horizon_under", &Builder##dimension::set_horizon_under,     \
            pybind11::arg( "horizon_under" ),                                  \
            pybind11::arg( "strati_unit_above" ),                              \
            DOC( HorizonsStackBuilder, set_horizon_under ) )                   \
        .def( "remove_horizon", &Builder##dimension::remove_horizon,           \
            pybind11::arg( "horizon" ),                                        \
            DOC( HorizonsStackBuilder,                                         \
                remove_horizon ) ". The object passed, and every other "       \
                                 "Python object of this Horizon (from "        \
                                 "horizon(), horizons()...), refer to freed "  \
                                 "memory afterwards and must not be used: "    \
                                 "keep its uuid instead (has_horizon)" )       \
        .def( "remove_stratigraphic_unit",                                     \
            &Builder##dimension::remove_stratigraphic_unit,                    \
            pybind11::arg( "stratigraphic_unit" ),                             \
            DOC( HorizonsStackBuilder,                                         \
                remove_stratigraphic_unit ) ". The object passed, and every "  \
                                            "other Python object of this "     \
                                            "StratigraphicUnit (from "         \
                                            "stratigraphic_unit(), "           \
                                            "stratigraphic_units()...), "      \
                                            "refer to freed memory "           \
                                            "afterwards and must not be "      \
                                            "used: keep its uuid instead "     \
                                            "(has_stratigraphic_unit)" )       \
        .def( "add_horizon_in_stratigraphic_unit",                             \
            &Builder##dimension::add_horizon_in_stratigraphic_unit,            \
            pybind11::arg( "strati_unit" ),                                    \
            DOC( HorizonsStackBuilder,                                         \
                add_horizon_in_stratigraphic_unit ) "\n\nThe unit passed, "    \
                                                    "and every other Python "  \
                                                    "object of this "          \
                                                    "StratigraphicUnit, "      \
                                                    "refer to freed memory "   \
                                                    "afterwards and must not " \
                                                    "be used" )                \
        .def( "compute_top_and_bottom_horizons",                               \
            &Builder##dimension::compute_top_and_bottom_horizons,              \
            DOC( HorizonsStackBuilder, compute_top_and_bottom_horizons ) )

namespace geode
{
    void define_horizons_stack_builder( pybind11::module& module )
    {
        PYTHON_HORIZONS_STACK_BUILDER( 2 );
        PYTHON_HORIZONS_STACK_BUILDER( 3 );
    }
} // namespace geode
