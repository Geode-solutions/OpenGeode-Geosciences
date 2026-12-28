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

#include <geode/geosciences/explicit/mixin/core/embedded_well.hpp>

#include <geode/geosciences/explicit/mixin/builder/embedded_wells_builder.hpp>

#define PYTHON_EMBEDDED_WELLS_BUILDER( dimension )                             \
    const auto name##dimension =                                               \
        "EmbeddedWellsBuilder" + std::to_string( dimension ) + "D";            \
    pybind11::class_< EmbeddedWellsBuilder##dimension##D >(                    \
        module, name##dimension.c_str(), DOC( EmbeddedWellsBuilder ) )         \
        .def( "set_embedded_well_name",                                        \
            &EmbeddedWellsBuilder##dimension##D::set_embedded_well_name,       \
            pybind11::arg( "embedded_well" ), pybind11::arg( "name" ),         \
            DOC( EmbeddedWellsBuilder, set_embedded_well_name ) )              \
        .def( "set_embedded_well_active",                                      \
            &EmbeddedWellsBuilder##dimension##D::set_embedded_well_active,     \
            pybind11::arg( "embedded_well" ), pybind11::arg( "active" ),       \
            DOC( EmbeddedWellsBuilder, set_embedded_well_active ) )

namespace geode
{
    void define_embedded_wells_builder( pybind11::module& module )
    {
        PYTHON_EMBEDDED_WELLS_BUILDER( 2 );
        PYTHON_EMBEDDED_WELLS_BUILDER( 3 );
    }
} // namespace geode
