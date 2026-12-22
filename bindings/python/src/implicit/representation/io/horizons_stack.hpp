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

#include <geode/geosciences/implicit/representation/io/horizons_stack_input.hpp>
#include <geode/geosciences/implicit/representation/io/horizons_stack_output.hpp>

namespace geode
{
    void define_horizons_stack_io( pybind11::module& module )
    {
        module.def( "save_horizons_stack2D", &save_horizons_stack< 2 >,
            pybind11::arg( "horizons_stack" ), pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( save_horizons_stack ) );
        module.def( "load_horizons_stack2D", &load_horizons_stack< 2 >,
            pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( load_horizons_stack ) "\n\nopengeode.load(HorizonsStack2D, "
                                       "filename) loads the only object of the "
                                       "file directly" );
        module.def( "horizons_stack_object_priority2D",
            &horizons_stack_object_priority< 2 >, pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( horizons_stack_object_priority ) );
        module.def( "is_horizons_stack_loadable2D",
            &is_horizons_stack_loadable< 2 >, pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( is_horizons_stack_loadable ) );
        module.def( "is_horizons_stack_saveable2D",
            &is_horizons_stack_saveable< 2 >, pybind11::arg( "horizons_stack" ),
            pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( is_horizons_stack_saveable ) );
        module.def( "horizons_stack_additional_files2D",
            &horizons_stack_additional_files< 2 >, pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( horizons_stack_additional_files ) );
        PYTHON_FACTORY_CLASS( HorizonsStackInputFactory2D );
        PYTHON_FACTORY_CLASS( HorizonsStackOutputFactory2D );
        module.def( "save_horizons_stack3D", &save_horizons_stack< 3 >,
            pybind11::arg( "horizons_stack" ), pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( save_horizons_stack ) );
        module.def( "load_horizons_stack3D", &load_horizons_stack< 3 >,
            pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( load_horizons_stack ) "\n\nopengeode.load(HorizonsStack3D, "
                                       "filename) loads the only object of the "
                                       "file directly" );
        module.def( "horizons_stack_object_priority3D",
            &horizons_stack_object_priority< 3 >, pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( horizons_stack_object_priority ) );
        module.def( "is_horizons_stack_loadable3D",
            &is_horizons_stack_loadable< 3 >, pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( is_horizons_stack_loadable ) );
        module.def( "is_horizons_stack_saveable3D",
            &is_horizons_stack_saveable< 3 >, pybind11::arg( "horizons_stack" ),
            pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( is_horizons_stack_saveable ) );
        module.def( "horizons_stack_additional_files3D",
            &horizons_stack_additional_files< 3 >, pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( horizons_stack_additional_files ) );
        PYTHON_FACTORY_CLASS( HorizonsStackInputFactory3D );
        PYTHON_FACTORY_CLASS( HorizonsStackOutputFactory3D );
    }
} // namespace geode
