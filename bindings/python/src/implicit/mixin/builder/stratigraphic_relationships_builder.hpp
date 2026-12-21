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

#include <geode/geosciences/implicit/mixin/builder/stratigraphic_relationships_builder.hpp>

namespace geode
{
    void define_stratigraphic_relationships_builder( pybind11::module& module )
    {
        pybind11::class_< StratigraphicRelationshipsBuilder >( module,
            "StratigraphicRelationshipsBuilder",
            DOC( StratigraphicRelationshipsBuilder ) )
            .def( pybind11::init< StratigraphicRelationships& >(),
                pybind11::arg( "relationships" ),
                pybind11::keep_alive< 1, 2 >(),
                DOC( StratigraphicRelationshipsBuilder,
                    StratigraphicRelationshipsBuilder ) ", which are kept "
                                                        "alive by the builder" )
            .def( "unregister_component",
                &StratigraphicRelationshipsBuilder::unregister_component,
                pybind11::arg( "id" ),
                DOC( StratigraphicRelationshipsBuilder, unregister_component ) )
            .def( "remove_relation",
                &StratigraphicRelationshipsBuilder::remove_relation,
                pybind11::arg( "id1" ), pybind11::arg( "id2" ),
                DOC( StratigraphicRelationshipsBuilder, remove_relation ) )
            .def( "remove_above_relation",
                &StratigraphicRelationshipsBuilder::remove_above_relation,
                pybind11::arg( "id1" ), pybind11::arg( "id2" ),
                DOC( StratigraphicRelationshipsBuilder,
                    remove_above_relation ) );
    }
} // namespace geode
