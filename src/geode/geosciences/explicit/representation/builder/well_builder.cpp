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

#include <geode/geosciences/explicit/representation/builder/well_builder.hpp>

#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/relationships.hpp>
#include <geode/model/representation/builder/detail/copy.hpp>
#include <geode/model/representation/builder/detail/register.hpp>

#include <geode/geosciences/explicit/mixin/core/horizon.hpp>
#include <geode/geosciences/explicit/mixin/core/stratigraphic_unit.hpp>
#include <geode/geosciences/explicit/representation/builder/detail/copy.hpp>
#include <geode/geosciences/explicit/representation/core/well.hpp>

namespace geode
{
    WellBuilder::WellBuilder( Well& well )
        : WireBuilder( well ),
          HorizonsBuilder1D( well ),
          StratigraphicUnitsBuilder1D( well ),
          well_( well )
    {
    }

    ModelCopyMapping WellBuilder::copy( const Well& well )
    {
        const auto nb_components =
            well_.nb_corners() + well_.nb_lines() + well_.nb_model_boundaries()
            + well_.nb_corner_collections() + well_.nb_line_collections()
            + well_.nb_horizons() + well_.nb_stratigraphic_units()
            + well_.nb_unique_vertices() + well_.nb_components_with_relations();
        OpenGeodeGeosciencesExplicitException::check_exception(
            nb_components == 0, nullptr, OpenGeodeException::TYPE::data,
            "[WellBuilder::copy] Well should be empty before copy. To add "
            "components in a Well which is not empty, use ModelConcatener." );
        if( const auto name = well.name() )
        {
            set_name( name.value() );
        }
        auto mappings = copy_components( well );
        copy_component_geometry( mappings, well );
        copy_geological_components( mappings, well );
        copy_relationships( mappings, well );
        return mappings;
    }

    void WellBuilder::copy_geological_components(
        ModelCopyMapping& mappings, const Well& well )
    {
        detail::copy_horizons(
            well, well_, *this, mappings[Horizon1D::component_type_static()] );
        detail::copy_stratigraphic_units( well, well_, *this,
            mappings[StratigraphicUnit1D::component_type_static()] );
    }

    const uuid& WellBuilder::add_horizon()
    {
        const auto& id = create_horizon();
        detail::add_collection_component( *this, well_.horizon( id ) );
        return id;
    }

    const uuid& WellBuilder::add_horizon(
        typename Horizon1D::CONTACT_TYPE contact_type )
    {
        const auto& id = create_horizon( contact_type );
        detail::add_collection_component( *this, well_.horizon( id ) );
        return id;
    }

    void WellBuilder::add_horizon( const uuid& horizon_id )
    {
        create_horizon( horizon_id );
        detail::add_collection_component( *this, well_.horizon( horizon_id ) );
    }

    void WellBuilder::add_horizon(
        const uuid& horizon_id, typename Horizon1D::CONTACT_TYPE contact_type )
    {
        create_horizon( horizon_id, contact_type );
        detail::add_collection_component( *this, well_.horizon( horizon_id ) );
    }

    index_t WellBuilder::add_corner_in_horizon(
        const Corner1D& corner, const Horizon1D& horizon )
    {
        return add_item_in_collection(
            corner.component_id(), horizon.component_id() );
    }

    void WellBuilder::remove_horizon( const Horizon1D& horizon )
    {
        detail::remove_collection_component( *this, horizon );
        delete_horizon( horizon );
    }

    const uuid& WellBuilder::add_stratigraphic_unit()
    {
        const auto& id = create_stratigraphic_unit();
        detail::add_collection_component(
            *this, well_.stratigraphic_unit( id ) );
        return id;
    }

    void WellBuilder::add_stratigraphic_unit(
        const uuid& stratigraphic_unit_id )
    {
        create_stratigraphic_unit( stratigraphic_unit_id );
        detail::add_collection_component(
            *this, well_.stratigraphic_unit( stratigraphic_unit_id ) );
    }

    index_t WellBuilder::add_line_in_stratigraphic_unit(
        const Line1D& line, const StratigraphicUnit1D& stratigraphic_unit )
    {
        return add_item_in_collection(
            line.component_id(), stratigraphic_unit.component_id() );
    }

    void WellBuilder::remove_stratigraphic_unit(
        const StratigraphicUnit1D& stratigraphic_unit )
    {
        detail::remove_collection_component( *this, stratigraphic_unit );
        delete_stratigraphic_unit( stratigraphic_unit );
    }
} // namespace geode
