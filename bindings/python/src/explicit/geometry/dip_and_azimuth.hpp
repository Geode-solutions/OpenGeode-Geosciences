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

#include "../../docstrings.hpp"
#include <geode/bindings/python/doc.hpp>

#include <geode/geometry/angle.hpp>
#include <geode/geometry/vector.hpp>

#include <geode/geosciences/explicit/geometry/dip_and_azimuth.hpp>

namespace geode
{
    void define_dip_and_azimuth( pybind11::module& module )
    {
        module.def( "dip_vector", &dip_vector, pybind11::arg( "dip" ),
            pybind11::arg( "dip_azimuth" ), DOC( dip_vector ) );
        module.def( "strike_vector", &strike_vector,
            pybind11::arg( "dip_azimuth" ), DOC( strike_vector ) );
        module.def( "upward_plane_normal", &upward_plane_normal,
            pybind11::arg( "dip" ), pybind11::arg( "dip_azimuth" ),
            DOC( upward_plane_normal ) );
    }
} // namespace geode
