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
#include <geode/geosciences/explicit/mixin/core/embedded_wells.hpp>

#define PYTHON_EMBEDDED_WELLS( dimension )                                     \
    const auto name##dimension =                                               \
        "EmbeddedWells" + std::to_string( dimension ) + "D";                   \
    pybind11::class_< EmbeddedWells##dimension##D, pybind11::smart_holder >(   \
        module, name##dimension.c_str(), DOC( EmbeddedWells ) )                \
        .def( "nb_embedded_wells",                                             \
            &EmbeddedWells##dimension##D::nb_embedded_wells,                   \
            DOC( EmbeddedWells, nb_embedded_wells ) )                          \
        .def( "nb_active_embedded_wells",                                      \
            &EmbeddedWells##dimension##D::nb_active_embedded_wells,            \
            DOC( EmbeddedWells, nb_active_embedded_wells ) )                   \
        .def( "has_embedded_well",                                             \
            &EmbeddedWells##dimension##D::has_embedded_well,                   \
            pybind11::arg( "id" ), DOC( EmbeddedWells, has_embedded_well ) )   \
        .def( "embedded_well", &EmbeddedWells##dimension##D::embedded_well,    \
            pybind11::arg( "id" ),                                             \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( EmbeddedWells, embedded_well ) )                              \
        .def(                                                                  \
            "embedded_wells",                                                  \
            []( const EmbeddedWells##dimension##D& self ) {                    \
                std::vector< const EmbeddedWell##dimension##D* > components;   \
                for( const auto& component : self.embedded_wells() )           \
                {                                                              \
                    components.push_back( &component );                        \
                }                                                              \
                return components;                                             \
            },                                                                 \
            pybind11::return_value_policy::reference_internal,                 \
            "Return the list of the EmbeddedWell components of the model" )    \
        .def(                                                                  \
            "active_embedded_wells",                                           \
            []( const EmbeddedWells##dimension##D& self ) {                    \
                std::vector< const EmbeddedWell##dimension##D* > components;   \
                for( const auto& component : self.active_embedded_wells() )    \
                {                                                              \
                    components.push_back( &component );                        \
                }                                                              \
                return components;                                             \
            },                                                                 \
            pybind11::return_value_policy::reference_internal,                 \
            "Return the list of the active EmbeddedWell components of the "    \
            "model" )

namespace geode
{
    void define_embedded_wells( pybind11::module& module )
    {
        PYTHON_EMBEDDED_WELLS( 2 );
        PYTHON_EMBEDDED_WELLS( 3 );
    }
} // namespace geode
