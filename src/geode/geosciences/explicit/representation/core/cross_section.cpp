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

#include <geode/geosciences/explicit/representation/core/cross_section.hpp>

#include <geode/model/representation/core/detail/clone.hpp>
#include <geode/model/representation/core/detail/model_component.hpp>

#include <geode/geosciences/explicit/representation/builder/cross_section_builder.hpp>
#include <geode/geosciences/explicit/representation/core/detail/clone.hpp>
#include <geode/geosciences/explicit/representation/core/detail/helpers.hpp>

namespace geode
{
    CrossSection::HorizonItemRange::HorizonItemRange(
        const CrossSection& cross_section, const Horizon2D& horizon )
        : Relationships::ItemRangeIterator( cross_section, horizon.id() ),
          cross_section_( cross_section )
    {
        detail::skip_other_type_items( *this, Line2D::component_type_static() );
    }
    CrossSection::HorizonItemRange::HorizonItemRange(
        const HorizonItemRange& range )
        : Relationships::ItemRangeIterator{ range },
          cross_section_( range.cross_section_ )
    {
    }

    CrossSection::HorizonItemRange::~HorizonItemRange() = default;

    auto CrossSection::HorizonItemRange::begin() const
        -> const HorizonItemRange&
    {
        return *this;
    }

    auto CrossSection::HorizonItemRange::end() const -> const HorizonItemRange&
    {
        return *this;
    }

    const Line2D& CrossSection::HorizonItemRange::operator*() const
    {
        return cross_section_.line(
            Relationships::ItemRangeIterator::operator*().id );
    }

    void CrossSection::HorizonItemRange::operator++()
    {
        Relationships::ItemRangeIterator::operator++();
        detail::skip_other_type_items( *this, Line2D::component_type_static() );
    }

    CrossSection::HorizonItemRange CrossSection::horizon_items(
        const Horizon2D& horizon ) const
    {
        return { *this, horizon };
    }

    CrossSection::FaultItemRange::FaultItemRange(
        const CrossSection& cross_section, const Fault2D& fault )
        : Relationships::ItemRangeIterator( cross_section, fault.id() ),
          cross_section_( cross_section )
    {
        detail::skip_other_type_items( *this, Line2D::component_type_static() );
    }

    CrossSection::FaultItemRange::FaultItemRange( const FaultItemRange& range )
        : Relationships::ItemRangeIterator{ range },
          cross_section_( range.cross_section_ )
    {
    }

    CrossSection::FaultItemRange::~FaultItemRange() = default;

    auto CrossSection::FaultItemRange::begin() const -> const FaultItemRange&
    {
        return *this;
    }

    auto CrossSection::FaultItemRange::end() const -> const FaultItemRange&
    {
        return *this;
    }

    const Line2D& CrossSection::FaultItemRange::operator*() const
    {
        return cross_section_.line(
            Relationships::ItemRangeIterator::operator*().id );
    }

    void CrossSection::FaultItemRange::operator++()
    {
        Relationships::ItemRangeIterator::operator++();
        detail::skip_other_type_items( *this, Line2D::component_type_static() );
    }

    CrossSection::FaultItemRange CrossSection::fault_items(
        const Fault2D& fault ) const
    {
        return { *this, fault };
    }

    CrossSection::FaultBlockItemRange::FaultBlockItemRange(
        const CrossSection& cross_section, const FaultBlock2D& fault_block )
        : Relationships::ItemRangeIterator( cross_section, fault_block.id() ),
          cross_section_( cross_section )
    {
        detail::skip_other_type_items(
            *this, Surface2D::component_type_static() );
    }

    CrossSection::FaultBlockItemRange::FaultBlockItemRange(
        const FaultBlockItemRange& range )
        : Relationships::ItemRangeIterator{ range },
          cross_section_( range.cross_section_ )
    {
    }

    CrossSection::FaultBlockItemRange::~FaultBlockItemRange() = default;

    auto CrossSection::FaultBlockItemRange::begin() const
        -> const FaultBlockItemRange&
    {
        return *this;
    }

    auto CrossSection::FaultBlockItemRange::end() const
        -> const FaultBlockItemRange&
    {
        return *this;
    }

    const Surface2D& CrossSection::FaultBlockItemRange::operator*() const
    {
        return cross_section_.surface(
            Relationships::ItemRangeIterator::operator*().id );
    }

    void CrossSection::FaultBlockItemRange::operator++()
    {
        Relationships::ItemRangeIterator::operator++();
        detail::skip_other_type_items(
            *this, Surface2D::component_type_static() );
    }

    CrossSection::FaultBlockItemRange CrossSection::fault_block_items(
        const FaultBlock2D& fault_block ) const
    {
        return { *this, fault_block };
    }

    CrossSection::StratigraphicUnitItemRange::StratigraphicUnitItemRange(
        const CrossSection& cross_section,
        const StratigraphicUnit2D& stratigraphic_unit )
        : Relationships::ItemRangeIterator(
              cross_section, stratigraphic_unit.id() ),
          cross_section_( cross_section )
    {
        detail::skip_other_type_items(
            *this, Surface2D::component_type_static() );
    }

    CrossSection::StratigraphicUnitItemRange::StratigraphicUnitItemRange(
        const StratigraphicUnitItemRange& range )
        : Relationships::ItemRangeIterator{ range },
          cross_section_( range.cross_section_ )
    {
    }

    CrossSection::StratigraphicUnitItemRange::~StratigraphicUnitItemRange() =
        default;

    auto CrossSection::StratigraphicUnitItemRange::begin() const
        -> const StratigraphicUnitItemRange&
    {
        return *this;
    }

    auto CrossSection::StratigraphicUnitItemRange::end() const
        -> const StratigraphicUnitItemRange&
    {
        return *this;
    }

    const Surface2D& CrossSection::StratigraphicUnitItemRange::operator*() const
    {
        return cross_section_.surface(
            Relationships::ItemRangeIterator::operator*().id );
    }

    void CrossSection::StratigraphicUnitItemRange::operator++()
    {
        Relationships::ItemRangeIterator::operator++();
        detail::skip_other_type_items(
            *this, Surface2D::component_type_static() );
    }

    CrossSection::StratigraphicUnitItemRange
        CrossSection::stratigraphic_unit_items(
            const StratigraphicUnit2D& stratigraphic_unit ) const
    {
        return { *this, stratigraphic_unit };
    }

    CrossSection::EmbeddedWellItemRange::EmbeddedWellItemRange(
        const CrossSection& cross_section, const EmbeddedWell2D& embedded_well )
        : Relationships::ItemRangeIterator( cross_section, embedded_well.id() ),
          cross_section_( cross_section )
    {
        detail::skip_other_type_items( *this, Line2D::component_type_static() );
    }

    CrossSection::EmbeddedWellItemRange::EmbeddedWellItemRange(
        const EmbeddedWellItemRange& range )
        : Relationships::ItemRangeIterator{ range },
          cross_section_( range.cross_section_ )
    {
    }

    CrossSection::EmbeddedWellItemRange::~EmbeddedWellItemRange() = default;

    auto CrossSection::EmbeddedWellItemRange::begin() const
        -> const EmbeddedWellItemRange&
    {
        return *this;
    }

    auto CrossSection::EmbeddedWellItemRange::end() const
        -> const EmbeddedWellItemRange&
    {
        return *this;
    }

    const Line2D& CrossSection::EmbeddedWellItemRange::operator*() const
    {
        return cross_section_.line(
            Relationships::ItemRangeIterator::operator*().id );
    }

    void CrossSection::EmbeddedWellItemRange::operator++()
    {
        Relationships::ItemRangeIterator::operator++();
        detail::skip_other_type_items( *this, Line2D::component_type_static() );
    }

    CrossSection::EmbeddedWellItemRange CrossSection::embedded_well_items(
        const EmbeddedWell2D& embedded_well ) const
    {
        return { *this, embedded_well };
    }

    CrossSection::CrossSection( BITSERY bitsery ) : Section{ bitsery } {}

    CrossSection::CrossSection( Section&& section ) noexcept
        : Section{ std::move( section ) }
    {
    }

    CrossSection::CrossSection( const CrossSection& initial_model,
        Section&& section,
        const ModelGenericMapping& initial_to_section_mappings )
        : Section{ std::move( section ) }
    {
        CrossSectionBuilder builder{ *this };
        detail::transfer_geological_information(
            initial_model, *this, builder, initial_to_section_mappings );
    }

    const Component2D& CrossSection::component( const uuid& id ) const
    {
        return detail::model_component( *this, id );
    }

    CrossSection CrossSection::clone() const
    {
        CrossSection model_clone;
        CrossSectionBuilder clone_builder{ model_clone };
        clone_builder.copy_identifier( *this );
        auto mappings = detail::section_clone_mapping( *this );
        detail::add_geology_clone_mapping( mappings, *this );
        clone_builder.copy_components( mappings, *this );
        clone_builder.copy_component_geometry( mappings, *this );
        clone_builder.copy_geological_components( mappings, *this );
        clone_builder.copy_relationships( mappings, *this );
        return model_clone;
    }
} // namespace geode