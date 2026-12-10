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

#include <geode/geosciences/explicit/representation/core/well.hpp>

#include <geode/model/representation/core/detail/clone.hpp>
#include <geode/model/representation/core/detail/model_component.hpp>

#include <geode/geosciences/explicit/representation/builder/well_builder.hpp>
#include <geode/geosciences/explicit/representation/core/detail/clone.hpp>
#include <geode/geosciences/explicit/representation/core/detail/helpers.hpp>

namespace geode
{
    Well::HorizonItemRange::HorizonItemRange(
        const Well& well, const Horizon1D& horizon )
        : Relationships::ItemRangeIterator( well, horizon.id() ), well_( well )
    {
        detail::skip_other_type_items(
            *this, Corner1D::component_type_static() );
    }
    Well::HorizonItemRange::HorizonItemRange( const HorizonItemRange& range )
        : Relationships::ItemRangeIterator{ range }, well_( range.well_ )
    {
    }

    Well::HorizonItemRange::~HorizonItemRange() = default;

    auto Well::HorizonItemRange::begin() const -> const HorizonItemRange&
    {
        return *this;
    }

    auto Well::HorizonItemRange::end() const -> const HorizonItemRange&
    {
        return *this;
    }

    const Corner1D& Well::HorizonItemRange::operator*() const
    {
        return well_.corner( Relationships::ItemRangeIterator::operator*().id );
    }

    void Well::HorizonItemRange::operator++()
    {
        Relationships::ItemRangeIterator::operator++();
        detail::skip_other_type_items(
            *this, Corner1D::component_type_static() );
    }

    Well::HorizonItemRange Well::horizon_items( const Horizon1D& horizon ) const
    {
        return { *this, horizon };
    }

    Well::StratigraphicUnitItemRange::StratigraphicUnitItemRange(
        const Well& well, const StratigraphicUnit1D& stratigraphic_unit )
        : Relationships::ItemRangeIterator( well, stratigraphic_unit.id() ),
          well_( well )
    {
        detail::skip_other_type_items( *this, Line1D::component_type_static() );
    }

    Well::StratigraphicUnitItemRange::StratigraphicUnitItemRange(
        const StratigraphicUnitItemRange& range )
        : Relationships::ItemRangeIterator{ range }, well_( range.well_ )
    {
    }

    Well::StratigraphicUnitItemRange::~StratigraphicUnitItemRange() = default;

    auto Well::StratigraphicUnitItemRange::begin() const
        -> const StratigraphicUnitItemRange&
    {
        return *this;
    }

    auto Well::StratigraphicUnitItemRange::end() const
        -> const StratigraphicUnitItemRange&
    {
        return *this;
    }

    const Line1D& Well::StratigraphicUnitItemRange::operator*() const
    {
        return well_.line( Relationships::ItemRangeIterator::operator*().id );
    }

    void Well::StratigraphicUnitItemRange::operator++()
    {
        Relationships::ItemRangeIterator::operator++();
        detail::skip_other_type_items( *this, Line1D::component_type_static() );
    }

    Well::StratigraphicUnitItemRange Well::stratigraphic_unit_items(
        const StratigraphicUnit1D& stratigraphic_unit ) const
    {
        return { *this, stratigraphic_unit };
    }

    bool Well::is_horizon_item(
        const Corner1D& corner, const Horizon1D& horizon ) const
    {
        return is_item( corner.id(), horizon.id() );
    }

    bool Well::is_stratigraphic_unit_item( const Line1D& line,
        const StratigraphicUnit1D& stratigraphic_unit ) const
    {
        return is_item( line.id(), stratigraphic_unit.id() );
    }

    Well::Well( BITSERY bitsery ) : Wire{ bitsery } {}

    Well::Well( Wire&& wire ) noexcept : Wire{ std::move( wire ) } {}

    Well::Well( const Well& initial_model,
        Wire&& wire,
        const ModelGenericMapping& initial_to_wire_mappings )
        : Wire{ std::move( wire ) }
    {
        WellBuilder builder{ *this };
        detail::transfer_geological_information(
            initial_model, *this, builder, initial_to_wire_mappings );
    }

    const Component1D& Well::component( const uuid& id ) const
    {
        return detail::model_component( *this, id );
    }

    Well Well::clone() const
    {
        Well model_clone;
        WellBuilder clone_builder{ model_clone };
        clone_builder.copy_identifier( *this );
        auto mappings = detail::wire_clone_mapping( *this );
        detail::add_geology_clone_mapping( mappings, *this );
        clone_builder.copy_components( mappings, *this );
        clone_builder.copy_component_geometry( mappings, *this );
        clone_builder.copy_geological_components( mappings, *this );
        clone_builder.copy_relationships( mappings, *this );
        return model_clone;
    }
} // namespace geode
