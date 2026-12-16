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

#include <geode/geosciences/explicit/representation/io/well_input.hpp>

#include <absl/strings/str_cat.h>
#include <string_view>

#include <geode/basic/detail/geode_input_impl.hpp>
#include <geode/basic/logger.hpp>

#include <geode/model/representation/io/wire_input.hpp>

#include <geode/geosciences/explicit/representation/builder/well_builder.hpp>
#include <geode/geosciences/explicit/representation/core/well.hpp>

namespace geode
{
    std::vector< Well > load_well( std::string_view filename )
    {
        constexpr auto TYPE = "Well";
        try
        {
            auto wells = detail::geode_object_input_impl< WellInputFactory >(
                TYPE, filename );
            for( const auto& well : wells )
            {
                auto message = absl::StrCat( TYPE, " has: " );
                detail::add_to_message(
                    message, well.nb_corners(), " Corners, " );
                detail::add_to_message( message, well.nb_lines(), " Lines, " );
                detail::add_to_message(
                    message, well.nb_model_boundaries(), " ModelBoundaries, " );
                detail::add_to_message(
                    message, well.nb_horizons(), " Horizons, " );
                detail::add_to_message( message, well.nb_stratigraphic_units(),
                    " StratigraphicUnits" );
                Logger::info( message );
            }
            return wells;
        }
        catch( const std::exception& exception )
        {
            detail::throw_geode_object_input_exception<
                OpenGeodeGeosciencesExplicitException, WellInputFactory,
                WireInputFactory >( TYPE, filename, exception, "Wire" );
        }
    }

    AdditionalFiles well_additional_files( std::string_view filename )
    {
        const auto input =
            detail::geode_object_input_reader< WellInputFactory >( filename );
        return input->additional_files();
    }

    Percentage is_well_loadable( std::string_view filename )
    {
        try
        {
            const auto input =
                detail::geode_object_input_reader< WellInputFactory >(
                    filename );
            return input->is_loadable();
        }
        catch( const std::exception& )
        {
            return Percentage{ 0 };
        }
    }

    index_t well_object_priority( std::string_view filename )
    {
        const auto input =
            detail::geode_object_input_reader< WellInputFactory >( filename );
        return input->object_priority();
    }
} // namespace geode
