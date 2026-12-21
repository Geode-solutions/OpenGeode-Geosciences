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

#include <geode/geosciences/implicit/representation/io/implicit_structural_model_input.hpp>
#include <geode/geosciences/implicit/representation/io/implicit_structural_model_output.hpp>

namespace geode
{
    void define_implicit_structural_model_io( pybind11::module& module )
    {
        module.def( "save_implicit_structural_model",
            &save_implicit_structural_model,
            pybind11::arg( "implicit_structural_model" ),
            pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( save_implicit_structural_model ) );
        module.def( "load_implicit_structural_model",
            &load_implicit_structural_model, pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( load_implicit_structural_model ) "\n\nopengeode.load("
                                                  "ImplicitStructuralModel, "
                                                  "filename) loads the only "
                                                  "object of the file "
                                                  "directly" );
        module.def( "implicit_structural_model_object_priority",
            &implicit_structural_model_object_priority,
            pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( implicit_structural_model_object_priority ) );
        module.def( "is_implicit_structural_model_loadable",
            &is_implicit_structural_model_loadable, pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( is_implicit_structural_model_loadable ) );
        module.def( "is_implicit_structural_model_saveable",
            &is_implicit_structural_model_saveable,
            pybind11::arg( "implicit_structural_model" ),
            pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( is_implicit_structural_model_saveable ) );
        module.def( "implicit_structural_model_additional_files",
            &implicit_structural_model_additional_files,
            pybind11::arg( "filename" ),
            pybind11::call_guard< pybind11::gil_scoped_release >(),
            DOC( implicit_structural_model_additional_files ) );
        PYTHON_FACTORY_CLASS( ImplicitStructuralModelInputFactory );
        PYTHON_FACTORY_CLASS( ImplicitStructuralModelOutputFactory );
    }
} // namespace geode
