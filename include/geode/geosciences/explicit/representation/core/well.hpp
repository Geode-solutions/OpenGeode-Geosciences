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

#include <geode/basic/algorithm.hpp>
#include <geode/basic/bitsery_archive.hpp>

#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/representation/core/mapping.hpp>
#include <geode/model/representation/core/wire.hpp>

#include <geode/geosciences/explicit/mixin/core/horizons.hpp>
#include <geode/geosciences/explicit/mixin/core/stratigraphic_units.hpp>

namespace geode
{
    class WellBuilder;
} // namespace geode

namespace geode
{
    /*!
     * Wire composed of Horizons (as Corners) and StratigraphicUnits (as Lines).
     * It is modified through WellBuilder; besides its own methods it inherits
     * those of Wire, Horizons1D and StratigraphicUnits1D
     */
    class opengeode_geosciences_explicit_api Well : public Wire,
                                                    public Horizons1D,
                                                    public StratigraphicUnits1D
    {
    public:
        class opengeode_geosciences_explicit_api HorizonItemRange
            : public Relationships::ItemRangeIterator
        {
        public:
            HorizonItemRange( const Well& well, const Horizon1D& horizon );
            HorizonItemRange( const HorizonItemRange& range );
            ~HorizonItemRange();

            [[nodiscard]] const HorizonItemRange& begin() const;

            [[nodiscard]] const HorizonItemRange& end() const;

            void operator++();

            [[nodiscard]] const Corner1D& operator*() const;

        private:
            const Well& well_;
        };

        class opengeode_geosciences_explicit_api StratigraphicUnitItemRange
            : public Relationships::ItemRangeIterator
        {
        public:
            StratigraphicUnitItemRange( const Well& well,
                const StratigraphicUnit1D& stratigraphic_unit );
            StratigraphicUnitItemRange(
                const StratigraphicUnitItemRange& range );
            ~StratigraphicUnitItemRange();

            [[nodiscard]] const StratigraphicUnitItemRange& begin() const;

            [[nodiscard]] const StratigraphicUnitItemRange& end() const;

            void operator++();

            [[nodiscard]] const Line1D& operator*() const;

        private:
            const Well& well_;
        };

    public:
        static constexpr index_t dim{ 1 };
        using Builder = WellBuilder;
        using CollectionComponents = tuple_cat< Wire::CollectionComponents,
            std::tuple< Horizons1D, StratigraphicUnits1D > >;
        using Components = tuple_cat< MeshComponents, CollectionComponents >;

        /*!
         * Build an empty Well
         */
        Well() = default;
        Well( BITSERY );
        Well( Well&& ) noexcept = default;
        explicit Well( Wire&& wire ) noexcept;
        Well( const Well& initial_model,
            Wire&& wire,
            const ModelGenericMapping& initial_to_wire_mappings );

        /*!
         * Return a deep copy of the well, with its geological components
         */
        [[nodiscard]] Well clone() const;

        /*!
         * Return the component of the Well with the given uuid, whatever its
         * type (mesh component, collection or geological component)
         * @exception OpenGeodeException if the Well has no component with this
         * uuid (data error)
         */
        [[nodiscard]] const Component1D& component( const uuid& id ) const;

        [[nodiscard]] static constexpr std::string_view
            native_extension_static()
        {
            return "og_well";
        }

        /*!
         * Return the extension of the native file format of the well (og_well)
         */
        [[nodiscard]] std::string_view native_extension() const
        {
            return native_extension_static();
        }

        [[nodiscard]] HorizonItemRange horizon_items(
            const Horizon1D& horizon ) const;

        [[nodiscard]] StratigraphicUnitItemRange stratigraphic_unit_items(
            const StratigraphicUnit1D& stratigraphic_unit ) const;

        /*!
         * Return true if the Corner belongs to the Horizon
         */
        [[nodiscard]] bool is_horizon_item(
            const Corner1D& corner, const Horizon1D& horizon ) const;

        /*!
         * Return true if the Line belongs to the StratigraphicUnit
         */
        [[nodiscard]] bool is_stratigraphic_unit_item( const Line1D& line,
            const StratigraphicUnit1D& stratigraphic_unit ) const;
    };
} // namespace geode
