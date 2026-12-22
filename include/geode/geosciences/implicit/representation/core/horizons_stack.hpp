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

#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/identifier.hpp>
#include <geode/basic/pimpl.hpp>

#include <geode/geosciences/explicit/mixin/core/horizons.hpp>
#include <geode/geosciences/explicit/mixin/core/stratigraphic_units.hpp>
#include <geode/geosciences/implicit/common.hpp>
#include <geode/geosciences/implicit/mixin/core/stratigraphic_relationships.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Component );
    FORWARD_DECLARATION_DIMENSION_CLASS( HorizonsStackBuilder );
    FORWARD_DECLARATION_DIMENSION_CLASS( Horizon );
    FORWARD_DECLARATION_DIMENSION_CLASS( StratigraphicUnit );
    struct uuid;
} // namespace geode

namespace geode
{
    /*!
     * Set of Horizons and StratigraphicUnits linked by the relations defining
     * how they are stacked (which unit is above or under which horizon). It is
     * modified through HorizonsStackBuilder; besides its own methods it
     * inherits those of StratigraphicRelationships, Horizons and
     * StratigraphicUnits
     */
    template < index_t dimension >
    class HorizonsStack : public StratigraphicRelationships,
                          public Horizons< dimension >,
                          public StratigraphicUnits< dimension >,
                          public Identifier
    {
    public:
        PASSKEY( HorizonsStackBuilder< dimension >, HorizonsStackBuilderKey );

        enum struct RANGEORDER
        {
            bottom_to_top,
            top_to_bottom
        };
        class opengeode_geosciences_implicit_api HorizonOrderedRange
        {
        public:
            HorizonOrderedRange(
                const HorizonsStack& horizons_stack, RANGEORDER range_order );
            HorizonOrderedRange( HorizonOrderedRange&& other ) noexcept;
            HorizonOrderedRange( const HorizonOrderedRange& other );
            ~HorizonOrderedRange();

            [[nodiscard]] bool operator!=(
                const HorizonOrderedRange& /*unused*/ ) const;

            void operator++();

            [[nodiscard]] const HorizonOrderedRange& begin() const
            {
                return *this;
            }

            [[nodiscard]] const HorizonOrderedRange& end() const
            {
                return *this;
            }

            [[nodiscard]] const Horizon< dimension >& operator*() const;

        protected:
            IMPLEMENTATION_MEMBER( impl_ );
        };

        class opengeode_geosciences_implicit_api StratigraphicUnitOrderedRange
        {
        public:
            StratigraphicUnitOrderedRange(
                const HorizonsStack& horizons_stack, RANGEORDER range_order );
            StratigraphicUnitOrderedRange(
                StratigraphicUnitOrderedRange&& other ) noexcept;
            StratigraphicUnitOrderedRange(
                const StratigraphicUnitOrderedRange& other );
            ~StratigraphicUnitOrderedRange();

            [[nodiscard]] bool operator!=(
                const StratigraphicUnitOrderedRange& /*unused*/ ) const;

            void operator++();

            [[nodiscard]] const StratigraphicUnitOrderedRange& begin() const
            {
                return *this;
            }

            [[nodiscard]] const StratigraphicUnitOrderedRange& end() const
            {
                return *this;
            }

            [[nodiscard]] const StratigraphicUnit< dimension >&
                operator*() const;

        protected:
            IMPLEMENTATION_MEMBER( impl_ );
        };

    public:
        static constexpr auto dim = dimension;
        using Builder = HorizonsStackBuilder< dimension >;
        using MeshComponents = std::tuple<>;
        using CollectionComponents =
            tuple_cat< std::tuple< Horizons< dimension >,
                StratigraphicUnits< dimension > > >;
        using Components = tuple_cat< MeshComponents, CollectionComponents >;

        /*!
         * Build an empty HorizonsStack
         */
        HorizonsStack();
        HorizonsStack( BITSERY );
        HorizonsStack( HorizonsStack< dimension >&& horizons_stack ) noexcept;
        ~HorizonsStack();

        HorizonsStack< dimension >& operator=(
            HorizonsStack< dimension >&& other ) noexcept;

        /*!
         * Return a deep copy of the stack
         */
        [[nodiscard]] HorizonsStack< dimension > clone() const;

        /*!
         * Return the Horizon or StratigraphicUnit with the given uuid
         * @exception OpenGeodeException if the stack has no component with this
         * uuid (data error)
         */
        [[nodiscard]] const Component< dimension >& component(
            const uuid& id ) const;

        [[nodiscard]] static std::string_view native_extension_static()
        {
            static const auto extension =
                absl::StrCat( "og_hst", dimension, "d" );
            return extension;
        }

        /*!
         * Return the extension of the native file format of the stack (og_hst2d
         * or og_hst3d)
         */
        [[nodiscard]] std::string_view native_extension() const
        {
            return native_extension_static();
        }

        /*!
         * Return the uuid of the top Horizon, or std::nullopt if it is not
         * computed (compute_top_and_bottom_horizons of the builder)
         */
        [[nodiscard]] std::optional< uuid > top_horizon() const;

        /*!
         * Return the uuid of the bottom Horizon, or std::nullopt if it is not
         * computed (compute_top_and_bottom_horizons of the builder)
         */
        [[nodiscard]] std::optional< uuid > bottom_horizon() const;

        [[nodiscard]] HorizonOrderedRange bottom_to_top_horizons() const;

        [[nodiscard]] StratigraphicUnitOrderedRange bottom_to_top_units() const;

        [[nodiscard]] HorizonOrderedRange top_to_bottom_horizons() const;

        [[nodiscard]] StratigraphicUnitOrderedRange top_to_bottom_units() const;

        /*!
         * Return true if the contact above the Horizon is conformal or an
         * erosion, or if the Horizon above the StratigraphicUnit is conformal
         * or a baselap
         * @exception OpenGeodeException if the component is not in the stack,
         * or if the unit has no Horizon above (data error)
         */
        [[nodiscard]] bool is_conformal_above( const uuid& component ) const;

        /*!
         * Return true if the contact under the Horizon is conformal or a
         * baselap, or if the Horizon under the StratigraphicUnit is conformal
         * or an erosion
         * @exception OpenGeodeException if the component is not in the stack,
         * or if the unit has no Horizon under (data error)
         */
        [[nodiscard]] bool is_conformal_under( const uuid& component ) const;

        /*!
         * Return a readable description of the stack
         */
        [[nodiscard]] std::string string() const;

    public:
        void compute_top_and_bottom_horizons( HorizonsStackBuilderKey key );

        void set_top_horizon(
            const uuid& horizon_id, HorizonsStackBuilderKey key );

        void set_bottom_horizon(
            const uuid& horizon_id, HorizonsStackBuilderKey key );

    protected:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_2D_AND_3D( HorizonsStack );
} // namespace geode