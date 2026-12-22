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

#include <geode/geosciences/simulation/helpers/detail/csmp_options.hpp>

#include <cmath>
#include <optional>
#include <string_view>

#include <absl/strings/numbers.h>
#include <absl/strings/str_cat.h>

#include <geode/geosciences/simulation/core/physical_problem.hpp>
#include <geode/geosciences/simulation/core/solver_options.hpp>
#include <geode/geosciences/simulation/helpers/internal/simulation_checker_helpers.hpp>

namespace
{
    constexpr auto GROWTH_FACTOR_KEY = "time_step/growth_factor";
    constexpr auto COUPLING_KEY = "coupling";
    constexpr auto TOLERANCE_KEY = "coupling/tolerance";
    constexpr auto MAX_ITERATIONS_KEY = "coupling/max_iterations";
    constexpr auto CFL_KEY = "transport/cfl";

    std::optional< double > positive_number( std::string_view value )
    {
        double number{ 0 };
        if( !absl::SimpleAtod( value, &number ) || !std::isfinite( number )
            || number <= 0 )
        {
            return std::nullopt;
        }
        return number;
    }

    class CsmpOptionsReader
    {
    public:
        explicit CsmpOptionsReader( const geode::PhysicalProblem& problem )
            : problem_( problem )
        {
        }

        geode::detail::CsmpOptionsReport read()
        {
            for( const auto& [key, value] :
                problem_.solver_options().options( "csmp" ) )
            {
                read_option( key, value );
                check_ignored_option( key );
            }
            return std::move( report_ );
        }

    private:
        void read_option( std::string_view key, std::string_view value )
        {
            auto& options = report_.options;
            if( key == GROWTH_FACTOR_KEY )
            {
                const auto factor = positive_number( value );
                if( !factor || factor.value() < 1 )
                {
                    add_error( key, value, "a number >= 1" );
                    return;
                }
                options.time_step_growth_factor = factor.value();
            }
            else if( key == COUPLING_KEY )
            {
                if( value == "monolithic" )
                {
                    options.coupling = geode::detail::CSMP_COUPLING::monolithic;
                }
                else if( value == "fixed_stress" )
                {
                    options.coupling =
                        geode::detail::CSMP_COUPLING::fixed_stress;
                }
                else
                {
                    add_error( key, value, "monolithic or fixed_stress" );
                }
            }
            else if( key == TOLERANCE_KEY )
            {
                const auto tolerance = positive_number( value );
                if( !tolerance )
                {
                    add_error( key, value, "a positive number" );
                    return;
                }
                options.coupling_tolerance = tolerance.value();
            }
            else if( key == MAX_ITERATIONS_KEY )
            {
                geode::index_t iterations{ 0 };
                if( !absl::SimpleAtoi( value, &iterations ) || iterations == 0 )
                {
                    add_error( key, value, "a positive integer" );
                    return;
                }
                options.coupling_max_iterations = iterations;
            }
            else if( key == CFL_KEY )
            {
                const auto cfl = positive_number( value );
                if( !cfl || cfl.value() > 1 )
                {
                    add_error( key, value, "a number in ]0, 1]" );
                    return;
                }
                options.transport_cfl = cfl.value();
            }
            else
            {
                report_.errors.push_back( absl::StrCat(
                    "Unknown CSMP solver option \"", key, "\"" ) );
            }
        }

        void check_ignored_option( std::string_view key )
        {
            if( ( key == COUPLING_KEY || key == TOLERANCE_KEY
                    || key == MAX_ITERATIONS_KEY )
                && !( problem_.has_flow() && problem_.solid_mechanics() ) )
            {
                add_warning( key, "without flow and mechanics coupling" );
            }
            else if( key == CFL_KEY
                     && !geode::internal::is_multiphase( problem_ ) )
            {
                add_warning( key, "without multiphase flow" );
            }
        }

        void add_warning( std::string_view key, std::string_view reason )
        {
            report_.warnings.push_back(
                absl::StrCat( "\"", key, "\" is ignored by CSMP ", reason ) );
        }

        void add_error( std::string_view key,
            std::string_view value,
            std::string_view expected )
        {
            report_.errors.push_back( absl::StrCat( "CSMP solver option \"",
                key, "\" is \"", value, "\": expected ", expected ) );
        }

    private:
        const geode::PhysicalProblem& problem_;
        geode::detail::CsmpOptionsReport report_;
    };
} // namespace

namespace geode::detail
{
    CsmpOptionsReport read_csmp_options( const PhysicalProblem& problem )
    {
        return CsmpOptionsReader{ problem }.read();
    }
} // namespace geode::detail
