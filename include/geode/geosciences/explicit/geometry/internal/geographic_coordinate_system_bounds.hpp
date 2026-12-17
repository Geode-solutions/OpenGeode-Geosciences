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

#include <vector>

#include <geode/geometry/bounding_box.hpp>

#include <geode/geosciences/explicit/geometry/geographic_coordinate_system.hpp>

namespace geode
{
    namespace internal
    {
        /*!
         * Area of use of a coordinate system, expressed in its own
         * horizontal coordinates (traditional GIS order). An area crossing
         * the antimeridian has one box on each side, a system with several
         * areas of use has the boxes of each, and its largest area size.
         */
        struct GeographicCoordinateSystemBounds
        {
            GeographicCoordinateSystemInfo info;
            double area_size;
            std::vector< BoundingBox2D > boxes;
        };

        /*!
         * Return the bounds of the projected, geographic and compound
         * Earth coordinate systems of the PROJ database, once each,
         * smallest area of use first. Computed once per process, at the
         * first call.
         */
        [[nodiscard]] const std::vector< GeographicCoordinateSystemBounds >&
            geographic_coordinate_system_bounds();
    } // namespace internal
} // namespace geode
