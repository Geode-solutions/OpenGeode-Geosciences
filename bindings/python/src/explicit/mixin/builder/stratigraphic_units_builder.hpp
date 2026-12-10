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

#include <geode/geosciences/explicit/mixin/core/stratigraphic_unit.hpp>

#include <geode/geosciences/explicit/mixin/builder/stratigraphic_units_builder.hpp>

#define PYTHON_STRATIGRAPHIC_UNITS_BUILDER( dimension )                        \
    const auto name##dimension =                                               \
        "StratigraphicUnitsBuilder" + std::to_string( dimension ) + "D";       \
    pybind11::class_< StratigraphicUnitsBuilder##dimension##D >( module,       \
        name##dimension.c_str(),                                               \
        "Builder of the StratigraphicUnit components of a model, inherited "   \
        "by the model builders" )                                              \
        .def( "set_stratigraphic_unit_name",                                   \
            &StratigraphicUnitsBuilder##dimension##D::                         \
                set_stratigraphic_unit_name,                                   \
            pybind11::arg( "stratigraphic_unit" ), pybind11::arg( "name" ),    \
            "Set the name of the StratigraphicUnit" )                          \
        .def( "set_stratigraphic_unit_active",                                 \
            &StratigraphicUnitsBuilder##dimension##D::                         \
                set_stratigraphic_unit_active,                                 \
            pybind11::arg( "stratigraphic_unit" ), pybind11::arg( "active" ),  \
            "Activate or deactivate the StratigraphicUnit; inactive "          \
            "StratigraphicUnits are not returned by "                          \
            "active_stratigraphic_units" )

namespace geode
{
    void define_stratigraphic_units_builder( pybind11::module& module )
    {
        PYTHON_STRATIGRAPHIC_UNITS_BUILDER( 1 );
        PYTHON_STRATIGRAPHIC_UNITS_BUILDER( 2 );
        PYTHON_STRATIGRAPHIC_UNITS_BUILDER( 3 );
    }
} // namespace geode
