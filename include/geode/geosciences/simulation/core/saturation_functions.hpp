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

#include <string_view>
#include <vector>

#include <absl/types/span.h>

#include <geode/geosciences/simulation/common.hpp>
#include <geode/geosciences/simulation/core/fluid.hpp>

namespace bitsery
{
    class Access;
} // namespace bitsery

namespace geode
{
    /*!
     * Sampled curve f(S) of the saturation S, linearly interpolated
     */
    struct opengeode_geosciences_simulation_api SaturationTable
    {
        /*!
         * Saturations, strictly increasing in [0, 1]
         */
        std::vector< double > saturations;
        /*!
         * Value of the curve for each saturation
         */
        std::vector< double > values;

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );
    };

    /*!
     * Relative permeability law of a Material. The leaf classes are
     * BrooksCoreyRelativePermeability and TableRelativePermeability
     *
     * Leaf classes must never be renamed: their type name is written in saved
     * files.
     */
    class opengeode_geosciences_simulation_api RelativePermeability
    {
    public:
        virtual ~RelativePermeability();

        /*!
         * Return the name of the type of the law, written in the saved files
         */
        [[nodiscard]] virtual std::string_view type_name() const = 0;

        /*!
         * Return the list of the Phases, whose order gives the phase index of
         * every per-phase vector
         */
        [[nodiscard]] absl::Span< const PHASE > phases() const
        {
            return phases_;
        }

    protected:
        RelativePermeability();
        explicit RelativePermeability( std::vector< PHASE > phases );
        RelativePermeability( const RelativePermeability& );
        RelativePermeability( RelativePermeability&& ) noexcept;
        RelativePermeability& operator=( const RelativePermeability& );
        RelativePermeability& operator=( RelativePermeability&& ) noexcept;

        template < typename Archive >
        void serialize( Archive& archive );

    private:
        friend class bitsery::Access;
        std::vector< PHASE > phases_;
    };

    /*!
     * Brooks-Corey relative permeability law
     */
    class opengeode_geosciences_simulation_api BrooksCoreyRelativePermeability
        final : public RelativePermeability
    {
    public:
        /*!
         * Build an empty law
         */
        BrooksCoreyRelativePermeability();
        /*!
         * Build a law from its phases and one residual saturation, exponent and
         * maximum value per phase, in the phase order. The values are not
         * validated (see BRepSimulator::check)
         */
        BrooksCoreyRelativePermeability( std::vector< PHASE > phases,
            std::vector< double > residual_saturations,
            std::vector< double > exponents,
            std::vector< double > max_values );

        /*!
         * Return the name of the type (BrooksCoreyRelativePermeability)
         */
        [[nodiscard]] static std::string_view type_name_static()
        {
            return "BrooksCoreyRelativePermeability";
        }

        [[nodiscard]] std::string_view type_name() const final;

        /*!
         * Return the residual saturation of each phase
         */
        [[nodiscard]] absl::Span< const double > residual_saturations() const
        {
            return residual_saturations_;
        }

        /*!
         * Return the exponent of each phase
         */
        [[nodiscard]] absl::Span< const double > exponents() const
        {
            return exponents_;
        }

        /*!
         * Return the maximum relative permeability of each phase
         */
        [[nodiscard]] absl::Span< const double > max_values() const
        {
            return max_values_;
        }

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );

    private:
        std::vector< double > residual_saturations_;
        std::vector< double > exponents_;
        std::vector< double > max_values_;
    };

    /*!
     * Relative permeability curves of two phases (SWOF or SGOF like)
     */
    struct
        opengeode_geosciences_simulation_api TwoPhaseRelativePermeabilityTable
    {
        /*!
         * Wetting Phase
         */
        PHASE wetting_phase{ PHASE::water };
        /*!
         * Non wetting Phase
         */
        PHASE non_wetting_phase{ PHASE::oil };
        /*!
         * Relative permeability of the wetting phase versus its saturation
         */
        SaturationTable wetting_kr;
        /*!
         * Relative permeability of the non wetting phase versus its saturation
         */
        SaturationTable non_wetting_kr;

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );
    };

    /*!
     * Relative permeability law given by tables
     */
    class opengeode_geosciences_simulation_api TableRelativePermeability final
        : public RelativePermeability
    {
    public:
        /*!
         * Build an empty law
         */
        TableRelativePermeability();
        /*!
         * Build a law from its phases and one table for two phases, two
         * (water-oil and gas-oil) for three. The values are not validated (see
         * BRepSimulator::check)
         */
        TableRelativePermeability( std::vector< PHASE > phases,
            std::vector< TwoPhaseRelativePermeabilityTable > tables );

        /*!
         * Return the name of the type (TableRelativePermeability)
         */
        [[nodiscard]] static std::string_view type_name_static()
        {
            return "TableRelativePermeability";
        }

        [[nodiscard]] std::string_view type_name() const final;

        /// One table for two phases, two (water-oil and gas-oil) for three
        [[nodiscard]] absl::Span< const TwoPhaseRelativePermeabilityTable >
            tables() const
        {
            return tables_;
        }

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );

    private:
        std::vector< TwoPhaseRelativePermeabilityTable > tables_;
    };

    /*!
     * Capillary pressure law of a Material. The leaf classes are
     * BrooksCoreyCapillaryPressure and TableCapillaryPressure
     *
     * Leaf classes must never be renamed: their type name is written in saved
     * files.
     */
    class opengeode_geosciences_simulation_api CapillaryPressure
    {
    public:
        virtual ~CapillaryPressure();

        /*!
         * Return the name of the type of the law, written in the saved files
         */
        [[nodiscard]] virtual std::string_view type_name() const = 0;

        /*!
         * Return the list of the Phases, whose order gives the phase index of
         * every per-phase vector
         */
        [[nodiscard]] absl::Span< const PHASE > phases() const
        {
            return phases_;
        }

    protected:
        CapillaryPressure();
        explicit CapillaryPressure( std::vector< PHASE > phases );
        CapillaryPressure( const CapillaryPressure& );
        CapillaryPressure( CapillaryPressure&& ) noexcept;
        CapillaryPressure& operator=( const CapillaryPressure& );
        CapillaryPressure& operator=( CapillaryPressure&& ) noexcept;

        template < typename Archive >
        void serialize( Archive& archive );

    private:
        friend class bitsery::Access;
        std::vector< PHASE > phases_;
    };

    /*!
     * Brooks-Corey capillary pressure law: Pc = entry_pressure * Se^(-1/lambda)
     */
    class opengeode_geosciences_simulation_api BrooksCoreyCapillaryPressure
        final : public CapillaryPressure
    {
    public:
        /*!
         * Build an empty law
         */
        BrooksCoreyCapillaryPressure();
        /*!
         * Build a law from its phases and one residual saturation, entry
         * pressure (Pa) and pore size distribution index (lambda) per phase, in
         * the phase order. The values are not validated (see
         * BRepSimulator::check)
         */
        BrooksCoreyCapillaryPressure( std::vector< PHASE > phases,
            std::vector< double > residual_saturations,
            std::vector< double > entry_pressures,
            std::vector< double > pore_size_distribution_indices );

        /*!
         * Return the name of the type (BrooksCoreyCapillaryPressure)
         */
        [[nodiscard]] static std::string_view type_name_static()
        {
            return "BrooksCoreyCapillaryPressure";
        }

        [[nodiscard]] std::string_view type_name() const final;

        /*!
         * Return the residual saturation of each phase
         */
        [[nodiscard]] absl::Span< const double > residual_saturations() const
        {
            return residual_saturations_;
        }

        /*!
         * Return the entry pressure of each phase in Pa
         */
        [[nodiscard]] absl::Span< const double > entry_pressures() const
        {
            return entry_pressures_;
        }

        /*!
         * Return the pore size distribution index (lambda) of each phase
         */
        [[nodiscard]] absl::Span< const double >
            pore_size_distribution_indices() const
        {
            return pore_size_distribution_indices_;
        }

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );

    private:
        std::vector< double > residual_saturations_;
        std::vector< double > entry_pressures_;
        std::vector< double > pore_size_distribution_indices_;
    };

    /*!
     * Capillary pressure curve of two phases
     *
     * Capillary pressure (Pa) versus wetting phase saturation.
     */
    struct opengeode_geosciences_simulation_api TwoPhaseCapillaryPressureTable
    {
        /*!
         * Wetting Phase
         */
        PHASE wetting_phase{ PHASE::water };
        /*!
         * Non wetting Phase
         */
        PHASE non_wetting_phase{ PHASE::oil };
        /*!
         * Capillary pressure in Pa versus the wetting phase saturation
         */
        SaturationTable pressure;

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );
    };

    /*!
     * Capillary pressure law given by tables
     */
    class opengeode_geosciences_simulation_api TableCapillaryPressure final
        : public CapillaryPressure
    {
    public:
        /*!
         * Build an empty law
         */
        TableCapillaryPressure();
        /*!
         * Build a law from its phases and its tables. The values are not
         * validated (see BRepSimulator::check)
         */
        TableCapillaryPressure( std::vector< PHASE > phases,
            std::vector< TwoPhaseCapillaryPressureTable > tables );

        /*!
         * Return the name of the type (TableCapillaryPressure)
         */
        [[nodiscard]] static std::string_view type_name_static()
        {
            return "TableCapillaryPressure";
        }

        [[nodiscard]] std::string_view type_name() const final;

        [[nodiscard]] absl::Span< const TwoPhaseCapillaryPressureTable >
            tables() const
        {
            return tables_;
        }

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );

    private:
        std::vector< TwoPhaseCapillaryPressureTable > tables_;
    };
} // namespace geode
