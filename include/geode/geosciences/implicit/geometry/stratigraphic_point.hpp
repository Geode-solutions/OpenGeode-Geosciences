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

#include <sstream>

#include <geode/geometry/point.hpp>

#include <geode/geosciences/implicit/common.hpp>

namespace geode
{
    /*!
     * Point of the stratigraphic space: an implicit value and the position of
     * the point in the stratigraphic space, a point of dimension - 1 (the
     * stratigraphic location)
     */
    template < index_t dimension >
    class StratigraphicPoint
    {
        static constexpr auto location_dim = dimension - 1;

    public:
        /*!
         * Build a point with a null location and a null implicit value
         */
        StratigraphicPoint()
            : stratigraphic_location_{ Point< location_dim >() },
              implicit_value_{ 0 }
        {
        }
        /*!
         * Build a point from its stratigraphic location and its implicit value
         */
        StratigraphicPoint( Point< location_dim > stratigraphic_location,
            double implicit_value )
            : stratigraphic_location_{ std::move( stratigraphic_location ) },
              implicit_value_{ implicit_value }
        {
        }
        /*!
         * Build a point from its coordinates: the stratigraphic location then
         * the implicit value as the last one
         */
        explicit StratigraphicPoint(
            const std::array< double, dimension >& values )
            : implicit_value_{ values[dimension - 1] }
        {
            for( const auto d : LRange{ location_dim } )
            {
                stratigraphic_location_.set_value( d, values[d] );
            }
        }
        /*!
         * Build a point from the stratigraphic coordinates: the stratigraphic
         * location then the implicit value as the last coordinate
         */
        StratigraphicPoint(
            const Point< dimension >& stratigraphic_coordinates )
            : implicit_value_{ stratigraphic_coordinates.value(
                  dimension - 1 ) }
        {
            for( const auto d : LRange{ location_dim } )
            {
                stratigraphic_location_.set_value(
                    d, stratigraphic_coordinates.value( d ) );
            }
        }

        /*!
         * Return the stratigraphic location of the point (a point of dimension
         * - 1)
         */
        [[nodiscard]] const Point< location_dim >&
            stratigraphic_location() const
        {
            return stratigraphic_location_;
        }

        /*!
         * Return the implicit value of the point
         */
        [[nodiscard]] double implicit_value() const
        {
            return implicit_value_;
        }

        /*!
         * Return the stratigraphic coordinates of the point: the stratigraphic
         * location then the implicit value as the last coordinate
         */
        [[nodiscard]] Point< dimension > stratigraphic_coordinates() const
        {
            Point< dimension > result;
            for( const auto d : LRange{ location_dim } )
            {
                result.set_value( d, stratigraphic_location_.value( d ) );
            }
            result.set_value( location_dim, implicit_value_ );
            return result;
        }

        /*!
         * Set the stratigraphic location of the point
         */
        void set_stratigraphic_location(
            Point< location_dim > stratigraphic_location )
        {
            stratigraphic_location_ = std::move( stratigraphic_location );
        }

        /*!
         * Set the implicit value of the point
         */
        void set_implicit_value( double implicit_value )
        {
            implicit_value_ = implicit_value;
        }

        [[nodiscard]] std::string string() const
        {
            std::ostringstream oss;
            oss.precision( std::numeric_limits< double >::digits10 );
            const auto* sep = "";
            for( const auto i : LRange{ location_dim } )
            {
                oss << sep << stratigraphic_location_.value( i );
                sep = " ";
            }
            oss << sep << implicit_value_;
            return oss.str();
        }

    private:
        Point< location_dim > stratigraphic_location_;
        double implicit_value_;
    };
    ALIAS_2D_AND_3D( StratigraphicPoint );
} // namespace geode
