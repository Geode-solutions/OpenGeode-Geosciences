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

#include <geode/basic/assert.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/range.hpp>

#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/representation/builder/wire_builder.hpp>
#include <geode/model/representation/core/wire.hpp>

#include <geode/geosciences/explicit/mixin/core/horizon.hpp>
#include <geode/geosciences/explicit/mixin/core/stratigraphic_unit.hpp>
#include <geode/geosciences/explicit/representation/builder/well_builder.hpp>
#include <geode/geosciences/explicit/representation/core/well.hpp>

template < class ItemRange >
geode::index_t count_items( ItemRange items )
{
    geode::index_t count{ 0 };
    for( const auto& item : items )
    {
        geode_unused( item );
        count++;
    }
    return count;
}

struct WellUuids
{
    std::vector< geode::uuid > corners;
    std::vector< geode::uuid > lines;
    std::vector< geode::uuid > horizons;
    std::vector< geode::uuid > units;
};

WellUuids build_well( geode::Well& well, geode::WellBuilder& builder )
{
    WellUuids ids;
    const auto& horizon0 = builder.add_horizon();
    ids.horizons.push_back( horizon0 );
    ids.horizons.push_back(
        builder.add_horizon( geode::Horizon1D::CONTACT_TYPE::erosion ) );
    ids.horizons.push_back( builder.add_horizon() );
    builder.set_horizon_name( well.horizon( ids.horizons[1] ), "top_chalk" );
    ids.units.push_back( builder.add_stratigraphic_unit() );
    ids.units.push_back( builder.add_stratigraphic_unit() );
    builder.set_stratigraphic_unit_name(
        well.stratigraphic_unit( ids.units[1] ), "cretaceous" );
    for( const auto i : geode::Range{ 4 } )
    {
        geode_unused( i );
        ids.corners.push_back( builder.add_corner() );
    }
    for( const auto i : geode::Range{ 3 } )
    {
        ids.lines.push_back( builder.add_line() );
        builder.add_corner_line_boundary_relationship(
            well.corner( ids.corners[i] ), well.line( ids.lines[i] ) );
        builder.add_corner_line_boundary_relationship(
            well.corner( ids.corners[i + 1] ), well.line( ids.lines[i] ) );
    }

    geode::OpenGeodeGeosciencesExplicitException::test(
        well.nb_horizons() == 3 && well.nb_stratigraphic_units() == 2,
        "Wrong number of Horizons or StratigraphicUnits in Well" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        well.horizon( ids.horizons[0] ).contact_type()
                == geode::Horizon1D::CONTACT_TYPE::conformal
            && well.horizon( ids.horizons[1] ).contact_type()
                   == geode::Horizon1D::CONTACT_TYPE::erosion,
        "Wrong Horizon contact type" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        well.horizon( ids.horizons[1] ).name() == "top_chalk"
            && well.stratigraphic_unit( ids.units[1] ).name() == "cretaceous",
        "Wrong Horizon or StratigraphicUnit name" );

    builder.add_corner_in_horizon(
        well.corner( ids.corners[0] ), well.horizon( ids.horizons[0] ) );
    builder.add_corner_in_horizon(
        well.corner( ids.corners[1] ), well.horizon( ids.horizons[2] ) );
    builder.add_corner_in_horizon(
        well.corner( ids.corners[2] ), well.horizon( ids.horizons[2] ) );
    builder.add_line_in_stratigraphic_unit(
        well.line( ids.lines[0] ), well.stratigraphic_unit( ids.units[0] ) );
    builder.add_line_in_stratigraphic_unit(
        well.line( ids.lines[1] ), well.stratigraphic_unit( ids.units[1] ) );
    builder.add_line_in_stratigraphic_unit(
        well.line( ids.lines[2] ), well.stratigraphic_unit( ids.units[0] ) );
    return ids;
}

void check_relations( const geode::Well& well, const WellUuids& ids )
{
    geode::OpenGeodeGeosciencesExplicitException::test(
        well.nb_items( ids.horizons[0] ) == 1
            && well.nb_items( ids.horizons[1] ) == 0
            && well.nb_items( ids.horizons[2] ) == 2,
        "Wrong number of items in Horizons" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        well.nb_items( ids.units[0] ) == 2
            && well.nb_items( ids.units[1] ) == 1,
        "Wrong number of items in StratigraphicUnits" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        count_items( well.horizon_items( well.horizon( ids.horizons[2] ) ) )
            == 2,
        "Wrong number of iterations on Horizon items" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        count_items( well.stratigraphic_unit_items(
            well.stratigraphic_unit( ids.units[0] ) ) )
            == 2,
        "Wrong number of iterations on StratigraphicUnit items" );
    for( const auto& corner :
        well.horizon_items( well.horizon( ids.horizons[0] ) ) )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            corner.id() == ids.corners[0], "Wrong Horizon item" );
    }
    for( const auto& line : well.stratigraphic_unit_items(
             well.stratigraphic_unit( ids.units[1] ) ) )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            line.id() == ids.lines[1], "Wrong StratigraphicUnit item" );
    }
    geode::OpenGeodeGeosciencesExplicitException::test(
        well.is_horizon_item(
            well.corner( ids.corners[0] ), well.horizon( ids.horizons[0] ) )
            && !well.is_horizon_item(
                well.corner( ids.corners[0] ), well.horizon( ids.horizons[2] ) )
            && !well.is_horizon_item( well.corner( ids.corners[3] ),
                well.horizon( ids.horizons[0] ) ),
        "Wrong Horizon item membership" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        well.is_stratigraphic_unit_item(
            well.line( ids.lines[1] ), well.stratigraphic_unit( ids.units[1] ) )
            && !well.is_stratigraphic_unit_item( well.line( ids.lines[1] ),
                well.stratigraphic_unit( ids.units[0] ) ),
        "Wrong StratigraphicUnit item membership" );
    // reverse lookups through the relationships
    geode::OpenGeodeGeosciencesExplicitException::test(
        well.nb_collections( ids.corners[1] ) == 1
            && well.nb_collections( ids.corners[3] ) == 0
            && well.nb_collections( ids.lines[0] ) == 1,
        "Wrong number of collections of components" );
    for( const auto& collection : well.collections( ids.lines[2] ) )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            collection.id == ids.units[0], "Wrong collection of Line" );
    }
}

void check_counts( const geode::Well& well, std::string_view what )
{
    geode::OpenGeodeGeosciencesExplicitException::test(
        well.nb_corners() == 4 && well.nb_lines() == 3
            && well.nb_horizons() == 3 && well.nb_stratigraphic_units() == 2,
        "Wrong number of components in ", what );
}

void test_clone( const geode::Well& well, const WellUuids& ids )
{
    const auto cloned = well.clone();
    check_counts( cloned, "cloned Well" );
    check_relations( cloned, ids );
}

void test_copy( const geode::Well& well, const WellUuids& ids )
{
    geode::Well copy;
    geode::WellBuilder copier{ copy };
    const auto mappings = copier.copy( well );
    check_counts( copy, "copied Well" );
    geode::index_t nb_horizon_items{ 0 };
    for( const auto& horizon : copy.horizons() )
    {
        nb_horizon_items += count_items( copy.horizon_items( horizon ) );
        geode::OpenGeodeGeosciencesExplicitException::test(
            horizon.name()
                == well
                    .horizon(
                        mappings.at( geode::Horizon1D::component_type_static() )
                            .out2in( horizon.id() ) )
                    .name(),
            "Horizon names should be copied" );
    }
    geode::index_t nb_unit_items{ 0 };
    for( const auto& unit : copy.stratigraphic_units() )
    {
        nb_unit_items += count_items( copy.stratigraphic_unit_items( unit ) );
    }
    geode::OpenGeodeGeosciencesExplicitException::test(
        nb_horizon_items == 3 && nb_unit_items == 3,
        "Wrong number of items in copied Well" );
    geode_unused( ids );

    geode::Well target;
    geode::WellBuilder target_builder{ target };
    const auto& uid = target_builder.add_horizon();
    geode_unused( uid );
    bool thrown{ false };
    try
    {
        const auto unused = target_builder.copy( well );
        geode_unused( unused );
    }
    catch( const geode::OpenGeodeException& /*unused*/ )
    {
        thrown = true;
    }
    geode::OpenGeodeGeosciencesExplicitException::test(
        thrown, "Copy in a non-empty Well should throw" );
}

void test_from_wire( const geode::Well& well, const WellUuids& ids )
{
    geode::Wire wire;
    geode::WireBuilder wire_builder{ wire };
    const auto corner_id = wire_builder.add_corner();
    const auto line_id = wire_builder.add_line();
    geode::Well from_wire{ std::move( wire ) };
    geode::OpenGeodeGeosciencesExplicitException::test(
        from_wire.nb_corners() == 1 && from_wire.nb_lines() == 1
            && from_wire.nb_horizons() == 0
            && from_wire.nb_stratigraphic_units() == 0,
        "Well built from a Wire should keep its components and have no "
        "geology" );
    geode::WellBuilder builder{ from_wire };
    const auto& horizon = from_wire.horizon( builder.add_horizon() );
    builder.add_corner_in_horizon( from_wire.corner( corner_id ), horizon );
    geode::OpenGeodeGeosciencesExplicitException::test(
        from_wire.nb_items( horizon.id() ) == 1,
        "Geology should be addable in a Well built from a Wire" );
    geode_unused( line_id );

    // mapping constructor: all lines of the well are merged in one line
    geode::Wire new_wire;
    geode::WireBuilder new_builder{ new_wire };
    const auto merged_id = new_builder.add_line();
    const auto corner_a = new_builder.add_corner();
    geode::ModelGenericMapping mappings;
    auto& lines_mapping = mappings[geode::Line1D::component_type_static()];
    for( const auto& line : well.lines() )
    {
        lines_mapping.map( line.id(), merged_id );
    }
    mappings[geode::Corner1D::component_type_static()].map(
        ids.corners[0], corner_a );
    geode::Well transferred{ well, std::move( new_wire ), mappings };
    geode::OpenGeodeGeosciencesExplicitException::test(
        transferred.nb_horizons() == 3
            && transferred.nb_stratigraphic_units() == 2,
        "Geological components should be transferred" );
    for( const auto& unit : well.stratigraphic_units() )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            transferred.nb_items( unit.id() ) == 1
                && transferred.is_stratigraphic_unit_item(
                    transferred.line( merged_id ),
                    transferred.stratigraphic_unit( unit.id() ) ),
            "Merged Line should be in each transferred StratigraphicUnit" );
    }
    geode::OpenGeodeGeosciencesExplicitException::test(
        transferred.nb_items( ids.horizons[0] ) == 1
            && transferred.nb_items( ids.horizons[2] ) == 0,
        "Wrong Horizon items after transfer" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        transferred.horizon( ids.horizons[1] ).name() == "top_chalk",
        "Horizon name should be transferred" );

    geode::ModelGenericMapping stale;
    auto& stale_lines = stale[geode::Line1D::component_type_static()];
    for( const auto& line : well.lines() )
    {
        stale_lines.map( line.id(), geode::uuid{} );
    }
    bool thrown{ false };
    try
    {
        geode::Well bad{ well, geode::Wire{}, stale };
    }
    catch( const std::exception& /*unused*/ )
    {
        thrown = true;
    }
    geode::OpenGeodeGeosciencesExplicitException::test(
        thrown, "Transfer with a stale mapping should throw" );
}

void test_item_ranges_with_mistyped_items()
{
    geode::Well well;
    geode::WellBuilder builder{ well };
    const auto& corner = well.corner( builder.add_corner() );
    const auto& line = well.line( builder.add_line() );
    const auto& horizon = well.horizon( builder.add_horizon() );
    const auto& unit =
        well.stratigraphic_unit( builder.add_stratigraphic_unit() );
    builder.add_item_in_collection(
        line.component_id(), horizon.component_id() );
    builder.add_corner_in_horizon( corner, horizon );
    builder.add_item_in_collection(
        corner.component_id(), unit.component_id() );
    builder.add_line_in_stratigraphic_unit( line, unit );
    geode::OpenGeodeGeosciencesExplicitException::test(
        count_items( well.horizon_items( horizon ) ) == 1,
        "Horizon item range should skip items which are not Corners" );
    for( const auto& item : well.horizon_items( horizon ) )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            item.id() == corner.id(), "Wrong Horizon item" );
    }
    geode::OpenGeodeGeosciencesExplicitException::test(
        count_items( well.stratigraphic_unit_items( unit ) ) == 1,
        "StratigraphicUnit item range should skip items which are not Lines" );
    for( const auto& item : well.stratigraphic_unit_items( unit ) )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            item.id() == line.id(), "Wrong StratigraphicUnit item" );
    }
}

void test_removals(
    geode::Well& well, geode::WellBuilder& builder, const WellUuids& ids )
{
    builder.remove_horizon( well.horizon( ids.horizons[0] ) );
    geode::OpenGeodeGeosciencesExplicitException::test(
        well.nb_horizons() == 2 && !well.has_horizon( ids.horizons[0] ),
        "Horizon should be removed" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        well.nb_collections( ids.corners[0] ) == 0,
        "Removed Horizon should not hold its Corner anymore" );
    builder.remove_stratigraphic_unit(
        well.stratigraphic_unit( ids.units[0] ) );
    geode::OpenGeodeGeosciencesExplicitException::test(
        well.nb_stratigraphic_units() == 1
            && well.nb_collections( ids.lines[0] ) == 0,
        "StratigraphicUnit should be removed" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        well.nb_corners() == 4 && well.nb_lines() == 3,
        "Geometry should be kept when removing geology" );
}

int main()
{
    try
    {
        geode::OpenGeodeGeosciencesExplicitLibrary::initialize();

        geode::Well well;
        geode::WellBuilder builder{ well };
        const auto ids = build_well( well, builder );
        check_counts( well, "Well" );
        check_relations( well, ids );
        geode::OpenGeodeGeosciencesExplicitException::test(
            well.native_extension() == "og_well", "Wrong native extension" );

        test_clone( well, ids );
        test_copy( well, ids );
        test_from_wire( well, ids );
        test_item_ranges_with_mistyped_items();
        test_removals( well, builder, ids );

        geode::Logger::info( "TEST SUCCESS" );
        return 0;
    }
    catch( ... )
    {
        return geode::geode_lippincott();
    }
}
