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

#include <geode/model/mixin/core/block.hpp>
#include <geode/model/mixin/core/block_collection.hpp>
#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/corner_collection.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/line_collection.hpp>
#include <geode/model/mixin/core/model_boundary.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/mixin/core/surface_collection.hpp>
#include <geode/model/representation/core/brep.hpp>
#include <geode/model/representation/core/mapping.hpp>

#include <geode/geosciences/explicit/mixin/core/embedded_wells.hpp>
#include <geode/geosciences/explicit/mixin/core/fault_blocks.hpp>
#include <geode/geosciences/explicit/mixin/core/faults.hpp>
#include <geode/geosciences/explicit/mixin/core/horizons.hpp>
#include <geode/geosciences/explicit/mixin/core/stratigraphic_units.hpp>

namespace geode
{
    class StructuralModelBuilder;
} // namespace geode

namespace geode
{
    /*!
     * BRep composed of Faults and Horizons (as Surfaces), FaultBlocks and
     * StratigraphicUnits (as Blocks) and EmbeddedWells (as Lines). It is
     * modified through StructuralModelBuilder; besides its own methods it
     * inherits those of BRep, Faults3D, Horizons3D, FaultBlocks3D,
     * StratigraphicUnits3D and EmbeddedWells3D
     */
    class opengeode_geosciences_explicit_api StructuralModel
        : public BRep,
          public Faults3D,
          public Horizons3D,
          public FaultBlocks3D,
          public StratigraphicUnits3D,
          public EmbeddedWells3D
    {
    public:
        class opengeode_geosciences_explicit_api HorizonItemRange
            : public Relationships::ItemRangeIterator
        {
        public:
            HorizonItemRange( const StructuralModel& structural_model,
                const Horizon3D& horizon );
            HorizonItemRange( const HorizonItemRange& range );
            ~HorizonItemRange();

            [[nodiscard]] const HorizonItemRange& begin() const;

            [[nodiscard]] const HorizonItemRange& end() const;

            void operator++();

            [[nodiscard]] const Surface3D& operator*() const;

        private:
            const StructuralModel& structural_model_;
        };

        class opengeode_geosciences_explicit_api FaultItemRange
            : public Relationships::ItemRangeIterator
        {
        public:
            FaultItemRange(
                const StructuralModel& structural_model, const Fault3D& fault );
            FaultItemRange( const FaultItemRange& range );
            ~FaultItemRange();

            [[nodiscard]] const FaultItemRange& begin() const;

            [[nodiscard]] const FaultItemRange& end() const;

            void operator++();

            [[nodiscard]] const Surface3D& operator*() const;

        private:
            const StructuralModel& structural_model_;
        };

        class opengeode_geosciences_explicit_api FaultBlockItemRange
            : public Relationships::ItemRangeIterator
        {
        public:
            FaultBlockItemRange( const StructuralModel& structural_model,
                const FaultBlock3D& fault_block );
            FaultBlockItemRange( const FaultBlockItemRange& range );
            ~FaultBlockItemRange();

            [[nodiscard]] const FaultBlockItemRange& begin() const;

            [[nodiscard]] const FaultBlockItemRange& end() const;

            void operator++();

            [[nodiscard]] const Block3D& operator*() const;

        private:
            const StructuralModel& structural_model_;
        };

        class opengeode_geosciences_explicit_api StratigraphicUnitItemRange
            : public Relationships::ItemRangeIterator
        {
        public:
            StratigraphicUnitItemRange( const StructuralModel& structural_model,
                const StratigraphicUnit3D& stratigraphic_unit );
            StratigraphicUnitItemRange(
                const StratigraphicUnitItemRange& range );
            ~StratigraphicUnitItemRange();

            [[nodiscard]] const StratigraphicUnitItemRange& begin() const;

            [[nodiscard]] const StratigraphicUnitItemRange& end() const;

            void operator++();

            [[nodiscard]] const Block3D& operator*() const;

        private:
            const StructuralModel& structural_model_;
        };

        class opengeode_geosciences_explicit_api EmbeddedWellItemRange
            : public Relationships::ItemRangeIterator
        {
        public:
            EmbeddedWellItemRange( const StructuralModel& structural_model,
                const EmbeddedWell3D& embedded_well );
            EmbeddedWellItemRange( const EmbeddedWellItemRange& range );
            ~EmbeddedWellItemRange();

            [[nodiscard]] const EmbeddedWellItemRange& begin() const;

            [[nodiscard]] const EmbeddedWellItemRange& end() const;

            void operator++();

            [[nodiscard]] const Line3D& operator*() const;

        private:
            const StructuralModel& structural_model_;
        };

    public:
        static constexpr index_t dim{ 3 };
        using Builder = StructuralModelBuilder;
        using CollectionComponents = tuple_cat< BRep::CollectionComponents,
            std::tuple< Faults3D,
                Horizons3D,
                FaultBlocks3D,
                StratigraphicUnits3D,
                EmbeddedWells3D > >;
        using Components = tuple_cat< MeshComponents, CollectionComponents >;

        /*!
         * Build an empty StructuralModel
         */
        StructuralModel() = default;
        StructuralModel( BITSERY );
        StructuralModel( StructuralModel&& ) noexcept = default;
        explicit StructuralModel( BRep&& brep ) noexcept;
        StructuralModel( const StructuralModel& initial_model,
            BRep&& brep,
            const ModelGenericMapping& initial_to_brep_mappings );

        /*!
         * Return a deep copy of the model, with its geological components
         */
        [[nodiscard]] StructuralModel clone() const;

        /*!
         * Return the component of the StructuralModel with the given uuid,
         * whatever its type (mesh component, collection or geological
         * component)
         * @exception OpenGeodeException if the StructuralModel has no component
         * with this uuid (data error)
         */
        [[nodiscard]] const Component3D& component( const uuid& id ) const;

        [[nodiscard]] static constexpr std::string_view
            native_extension_static()
        {
            return "og_strm";
        }

        /*!
         * Return the extension of the native file format of the model (og_strm)
         */
        [[nodiscard]] std::string_view native_extension() const
        {
            return native_extension_static();
        }

        [[nodiscard]] HorizonItemRange horizon_items(
            const Horizon3D& horizon ) const;

        [[nodiscard]] FaultItemRange fault_items( const Fault3D& fault ) const;

        [[nodiscard]] FaultBlockItemRange fault_block_items(
            const FaultBlock3D& fault_block ) const;

        [[nodiscard]] StratigraphicUnitItemRange stratigraphic_unit_items(
            const StratigraphicUnit3D& stratigraphic_unit ) const;

        /*!
         * Return the range of the Lines of the EmbeddedWell
         */
        [[nodiscard]] EmbeddedWellItemRange embedded_well_items(
            const EmbeddedWell3D& embedded_well ) const;
    };
} // namespace geode
