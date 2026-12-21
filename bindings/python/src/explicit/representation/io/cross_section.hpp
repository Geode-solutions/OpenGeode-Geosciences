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

#include <geode/bindings/python/basic/factory.hpp>

#include <geode/geosciences/explicit/representation/io/cross_section_input.hpp>
#include <geode/geosciences/explicit/representation/io/cross_section_output.hpp>

namespace geode
{
    void define_cross_section_io( pybind11::module& module )
    {
        module.def( "save_cross_section", &save_cross_section,
            pybind11::arg( "cross_section" ), pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( save_cross_section ) );
        module.def( "load_cross_section", &load_cross_section,
            pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( load_cross_section ) "\n\nopengeode.load(CrossSection, "
                                      "filename) loads the only object of the "
                                      "file directly" );
        module.def( "cross_section_object_priority",
            &cross_section_object_priority, pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( cross_section_object_priority ) );
        module.def( "is_cross_section_loadable", &is_cross_section_loadable,
            pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( is_cross_section_loadable ) );
        module.def( "is_cross_section_saveable", &is_cross_section_saveable,
            pybind11::arg( "cross_section" ), pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( is_cross_section_saveable ) );
        module.def( "cross_section_additional_files",
            &cross_section_additional_files, pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( cross_section_additional_files ) );
        PYTHON_FACTORY_CLASS( CrossSectionInputFactory );
        PYTHON_FACTORY_CLASS( CrossSectionOutputFactory );
    }
} // namespace geode
