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

#include <geode/geosciences/explicit/mixin/core/horizon.hpp>

#include <geode/geosciences/explicit/mixin/builder/horizons_builder.hpp>

#define PYTHON_HORIZONS_BUILDER( dimension )                                   \
    const auto name##dimension =                                               \
        "HorizonsBuilder" + std::to_string( dimension ) + "D";                 \
    pybind11::class_< HorizonsBuilder##dimension##D >( module,                 \
        name##dimension.c_str(),                                               \
        "Builder of the Horizon components of a model, inherited by the "      \
        "model builders" )                                                     \
        .def( "set_horizon_contact_type",                                      \
            &HorizonsBuilder##dimension##D::set_horizon_contact_type,          \
            pybind11::arg( "horizon" ), pybind11::arg( "contact_type" ),       \
            "Set the ContactType of the Horizon" )                             \
        .def( "set_horizon_name",                                              \
            &HorizonsBuilder##dimension##D::set_horizon_name,                  \
            pybind11::arg( "horizon" ), pybind11::arg( "name" ),               \
            "Set the name of the Horizon" )                                    \
        .def( "set_horizon_active",                                            \
            &HorizonsBuilder##dimension##D::set_horizon_active,                \
            pybind11::arg( "horizon" ), pybind11::arg( "active" ),             \
            "Activate or deactivate the Horizon; inactive Horizons are not "   \
            "returned by active_horizons" )

namespace geode
{
    void define_horizons_builder( pybind11::module& module )
    {
        PYTHON_HORIZONS_BUILDER( 1 );
        PYTHON_HORIZONS_BUILDER( 2 );
        PYTHON_HORIZONS_BUILDER( 3 );
    }
} // namespace geode
