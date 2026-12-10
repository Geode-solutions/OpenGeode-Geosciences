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

#include <absl/strings/str_cat.h>

#include <geode/basic/assert.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/range.hpp>

#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/point_set.hpp>

#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/corner_collection.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/line_collection.hpp>
#include <geode/model/mixin/core/model_boundary.hpp>
#include <geode/model/representation/builder/wire_builder.hpp>
#include <geode/model/representation/core/wire.hpp>

#include <geode/geosciences/explicit/geometry/geographic_coordinate_system.hpp>
#include <geode/geosciences/explicit/mixin/core/horizon.hpp>
#include <geode/geosciences/explicit/mixin/core/stratigraphic_unit.hpp>
#include <geode/geosciences/explicit/representation/builder/well_builder.hpp>
#include <geode/geosciences/explicit/representation/core/well.hpp>
#include <geode/geosciences/explicit/representation/io/well_input.hpp>
#include <geode/geosciences/explicit/representation/io/well_output.hpp>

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
    for( const auto corner : geode::Range{ 4 } )
    {
        geode_unused( corner );
        ids.corners.push_back( builder.add_corner() );
    }
    for( const auto line : geode::Range{ 3 } )
    {
        ids.lines.push_back( builder.add_line() );
        builder.add_corner_line_boundary_relationship(
            well.corner( ids.corners[line] ), well.line( ids.lines[line] ) );
        builder.add_corner_line_boundary_relationship(
            well.corner( ids.corners[line + 1] ),
            well.line( ids.lines[line] ) );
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
}

void check_reverse_lookups( const geode::Well& well, const WellUuids& ids )
{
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

void check_all_relations( const geode::Well& well, const WellUuids& ids )
{
    check_relations( well, ids );
    check_reverse_lookups( well, ids );
}

void test_clone( const geode::Well& well, const WellUuids& ids )
{
    const auto cloned = well.clone();
    check_counts( cloned, "cloned Well" );
    check_all_relations( cloned, ids );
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

constexpr auto CRS_NAME = "trajectory";

geode::Point3D trajectory_point( geode::index_t vertex )
{
    const auto value = static_cast< double >( vertex );
    return geode::Point3D{ { 1. + value, 2. * value, -3. * value } };
}

struct IoUuids
{
    geode::uuid model_boundary;
    geode::uuid corner_collection;
    geode::uuid line_collection;
};

IoUuids add_wire_data(
    geode::Well& well, geode::WellBuilder& builder, const WellUuids& ids )
{
    for( const auto corner : geode::Range{ 4 } )
    {
        builder.corner_mesh_builder( well.corner( ids.corners[corner] ) )
            ->create_point(
                geode::Point1D{ { 10. * static_cast< double >( corner ) } } );
    }
    for( const auto line : geode::Range{ 3 } )
    {
        auto line_builder =
            builder.line_mesh_builder( well.line( ids.lines[line] ) );
        line_builder->create_point(
            geode::Point1D{ { 10. * static_cast< double >( line ) } } );
        line_builder->create_point(
            geode::Point1D{ { 10. * static_cast< double >( line + 1 ) } } );
        line_builder->create_edge( 0, 1 );
    }
    builder.create_unique_vertices( 4 );
    for( const auto corner : geode::Range{ 4 } )
    {
        builder.set_unique_vertex(
            { well.corner( ids.corners[corner] ).component_id(), 0 }, corner );
    }
    for( const auto line : geode::Range{ 3 } )
    {
        builder.set_unique_vertex(
            { well.line( ids.lines[line] ).component_id(), 0 }, line );
        builder.set_unique_vertex(
            { well.line( ids.lines[line] ).component_id(), 1 }, line + 1 );
    }

    IoUuids io_ids;
    io_ids.model_boundary = builder.add_model_boundary();
    builder.set_model_boundary_name(
        well.model_boundary( io_ids.model_boundary ), "boundary" );
    builder.add_corner_in_model_boundary( well.corner( ids.corners[0] ),
        well.model_boundary( io_ids.model_boundary ) );
    io_ids.corner_collection = builder.add_corner_collection();
    builder.set_corner_collection_name(
        well.corner_collection( io_ids.corner_collection ), "corner_set" );
    builder.add_corner_in_corner_collection( well.corner( ids.corners[3] ),
        well.corner_collection( io_ids.corner_collection ) );
    io_ids.line_collection = builder.add_line_collection();
    builder.set_line_collection_name(
        well.line_collection( io_ids.line_collection ), "line_set" );
    builder.add_line_in_line_collection( well.line( ids.lines[0] ),
        well.line_collection( io_ids.line_collection ) );

    const auto& line = well.line( ids.lines[0] );
    auto line_builder = builder.line_mesh_builder( line );
    auto crs_builder =
        line_builder->coordinate_reference_system_manager_builder3D();
    crs_builder.register_coordinate_reference_system( CRS_NAME,
        std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
            line.mesh().vertex_attribute_manager(), CRS_NAME ) );
    auto& crs = crs_builder.coordinate_reference_system( CRS_NAME );
    for( const auto vertex : geode::Range{ line.mesh().nb_vertices() } )
    {
        crs.set_point( vertex, trajectory_point( vertex ) );
    }
    crs_builder.set_active_coordinate_reference_system( CRS_NAME );
    return io_ids;
}

void test_io(
    const geode::Well& well, const WellUuids& ids, const IoUuids& io_ids )
{
    geode::OpenGeodeGeosciencesExplicitException::test(
        geode::is_well_saveable( well, "well.og_well" )
            && !geode::is_well_saveable( well, "well.og_wire" ),
        "Well should be saveable only in og_well" );
    const auto filename = absl::StrCat( "test_well.", well.native_extension() );
    geode::save_well( well, filename );
    geode::OpenGeodeGeosciencesExplicitException::test(
        geode::is_well_loadable( filename ).value() == 1.,
        "Saved Well should be loadable" );
    auto wells = geode::load_well( filename );
    geode::OpenGeodeGeosciencesExplicitException::test(
        wells.size() == 1, "Native file should give exactly one Well" );
    const auto& loaded = wells.front();
    check_counts( loaded, "loaded Well" );
    check_relations( loaded, ids );
    for( const auto& component : well.corners() )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            loaded.nb_collections( component.id() )
                == well.nb_collections( component.id() ),
            "Wrong number of collections of Corner in loaded Well" );
    }
    for( const auto& component : well.lines() )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            loaded.nb_collections( component.id() )
                == well.nb_collections( component.id() ),
            "Wrong number of collections of Line in loaded Well" );
    }
    geode::OpenGeodeGeosciencesExplicitException::test(
        loaded.nb_model_boundaries() == 1 && loaded.nb_corner_collections() == 1
            && loaded.nb_line_collections() == 1,
        "Wrong number of Wire collections in loaded Well" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        loaded.horizon( ids.horizons[0] ).contact_type()
                == geode::Horizon1D::CONTACT_TYPE::conformal
            && loaded.horizon( ids.horizons[1] ).contact_type()
                   == geode::Horizon1D::CONTACT_TYPE::erosion
            && loaded.horizon( ids.horizons[1] ).name() == "top_chalk"
            && loaded.stratigraphic_unit( ids.units[1] ).name() == "cretaceous",
        "Wrong geological names or contact types in loaded Well" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        loaded.model_boundary( io_ids.model_boundary ).name() == "boundary"
            && loaded.corner_collection( io_ids.corner_collection ).name()
                   == "corner_set"
            && loaded.line_collection( io_ids.line_collection ).name()
                   == "line_set",
        "Wrong Wire collection names in loaded Well" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        loaded.is_model_boundary_item( loaded.corner( ids.corners[0] ),
            loaded.model_boundary( io_ids.model_boundary ) ),
        "ModelBoundary item lost in the roundtrip" );
    for( const auto corner : geode::Range{ 4 } )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            loaded.corner( ids.corners[corner] ).mesh().point( 0 )
                == geode::Point1D{ { 10. * static_cast< double >( corner ) } },
            "Corner point lost in the roundtrip" );
    }
    for( const auto line : geode::Range{ 3 } )
    {
        const auto& mesh = loaded.line( ids.lines[line] ).mesh();
        geode::OpenGeodeGeosciencesExplicitException::test(
            mesh.nb_edges() == 1
                && mesh.point( 1 )
                       == geode::Point1D{ { 10.
                                            * static_cast< double >(
                                                line + 1 ) } },
            "Line mesh lost in the roundtrip" );
    }
    const auto& mesh = loaded.line( ids.lines[0] ).mesh();
    const auto& manager = mesh.coordinate_reference_system_manager3D();
    geode::OpenGeodeGeosciencesExplicitException::test(
        manager.coordinate_reference_system_exists( CRS_NAME )
            && manager.active_coordinate_reference_system_name() == CRS_NAME,
        "Extra 3D CRS lost in the roundtrip" );
    for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            manager.active_coordinate_reference_system()
                .point( vertex )
                .inexact_equal( trajectory_point( vertex ) ),
            "Wrong 3D CRS point after the roundtrip" );
    }
}

void test_clone_keeps_trajectory(
    const geode::Well& well, const WellUuids& ids )
{
    const auto cloned = well.clone();
    check_relations( cloned, ids );
    const auto& mesh = cloned.line( ids.lines[0] ).mesh();
    const auto& manager = mesh.coordinate_reference_system_manager3D();
    geode::OpenGeodeGeosciencesExplicitException::test(
        manager.coordinate_reference_system_exists( CRS_NAME )
            && manager.active_coordinate_reference_system_name() == CRS_NAME,
        "Extra 3D CRS lost in the Well clone" );
    for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            manager.active_coordinate_reference_system()
                .point( vertex )
                .inexact_equal( trajectory_point( vertex ) ),
            "Wrong 3D CRS point in the Well clone" );
    }
}

void test_clone_keeps_geographic_trajectory()
{
    geode::Well well;
    geode::WellBuilder builder{ well };
    const auto& line_id = builder.add_line();
    const auto& line = well.line( line_id );
    auto line_builder = builder.line_mesh_builder( line );
    line_builder->create_point( geode::Point1D{ { 0. } } );
    line_builder->create_point( geode::Point1D{ { 10. } } );
    line_builder->create_edge( 0, 1 );
    auto crs_builder =
        line_builder->coordinate_reference_system_manager_builder3D();
    crs_builder.register_coordinate_reference_system(
        CRS_NAME, std::make_shared< geode::GeographicCoordinateSystem3D >(
                      line.mesh().vertex_attribute_manager(),
                      geode::GeographicCoordinateSystemInfo{
                          "EPSG", "27571", CRS_NAME } ) );
    auto& crs = crs_builder.coordinate_reference_system( CRS_NAME );
    for( const auto vertex : geode::Range{ line.mesh().nb_vertices() } )
    {
        crs.set_point( vertex, trajectory_point( vertex ) );
    }
    crs_builder.set_active_coordinate_reference_system( CRS_NAME );

    const auto cloned = well.clone();
    const auto& mesh = cloned.line( line_id ).mesh();
    const auto& manager = mesh.coordinate_reference_system_manager3D();
    geode::OpenGeodeGeosciencesExplicitException::test(
        manager.active_coordinate_reference_system_name() == CRS_NAME,
        "Geographic trajectory should stay active in the Well clone" );
    const auto& cloned_crs = manager.active_coordinate_reference_system();
    geode::OpenGeodeGeosciencesExplicitException::test(
        cloned_crs.type_name()
            == geode::GeographicCoordinateSystem3D::type_name_static(),
        "Geographic trajectory should keep its type in the Well clone" );
    const auto& geographic =
        dynamic_cast< const geode::GeographicCoordinateSystem3D& >(
            cloned_crs );
    geode::OpenGeodeGeosciencesExplicitException::test(
        geographic.info().authority == "EPSG"
            && geographic.info().code == "27571"
            && geographic.info().name == CRS_NAME,
        "Geographic trajectory should keep its info in the Well clone" );
    for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            cloned_crs.point( vertex ).inexact_equal(
                trajectory_point( vertex ) ),
            "Wrong geographic trajectory point in the Well clone" );
    }
    crs.set_point( 0, geode::Point3D{ { -1., -1., -1. } } );
    geode::OpenGeodeGeosciencesExplicitException::test(
        cloned_crs.point( 0 ).inexact_equal( trajectory_point( 0 ) ),
        "Well clone should not read the source trajectory attribute" );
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
        check_all_relations( well, ids );
        geode::OpenGeodeGeosciencesExplicitException::test(
            well.native_extension() == "og_well", "Wrong native extension" );

        test_clone( well, ids );
        test_copy( well, ids );
        test_from_wire( well, ids );
        test_item_ranges_with_mistyped_items();
        test_removals( well, builder, ids );

        geode::Well io_well;
        geode::WellBuilder io_builder{ io_well };
        const auto io_ids = build_well( io_well, io_builder );
        const auto wire_ids = add_wire_data( io_well, io_builder, io_ids );
        test_io( io_well, io_ids, wire_ids );
        test_clone_keeps_trajectory( io_well, io_ids );
        test_clone_keeps_geographic_trajectory();

        geode::Logger::info( "TEST SUCCESS" );
        return 0;
    }
    catch( ... )
    {
        return geode::geode_lippincott();
    }
}
