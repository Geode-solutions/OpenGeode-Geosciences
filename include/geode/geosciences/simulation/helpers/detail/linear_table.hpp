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

#include <algorithm>

#include <absl/types/span.h>

#include <geode/geosciences/simulation/common.hpp>

namespace geode::detail
{
    struct LinearTableValue
    {
        double value;
        double derivative;
    };

    /*!
     * Linear interpolation in a table of strictly increasing coordinates,
     * constant beyond the first and last coordinates (as GEOS TableFunction)
     */
    [[nodiscard]] inline LinearTableValue linear_table_value(
        absl::Span< const double > coordinates,
        absl::Span< const double > values,
        double coordinate )
    {
        if( coordinate <= coordinates.front() )
        {
            return { values.front(), 0. };
        }
        if( coordinate >= coordinates.back() )
        {
            return { values.back(), 0. };
        }
        const auto upper =
            static_cast< index_t >( std::upper_bound( coordinates.begin(),
                                        coordinates.end(), coordinate )
                                    - coordinates.begin() );
        const auto lower = upper - 1;
        const auto slope = ( values[upper] - values[lower] )
                           / ( coordinates[upper] - coordinates[lower] );
        return { values[lower] + slope * ( coordinate - coordinates[lower] ),
            slope };
    }
} // namespace geode::detail
