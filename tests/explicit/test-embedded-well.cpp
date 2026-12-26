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

#include <algorithm>
#include <array>
#include <exception>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include <absl/strings/match.h>
#include <absl/strings/str_cat.h>

#include <geode/basic/assert.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/logger_client.hpp>
#include <geode/basic/logger_manager.hpp>
#include <geode/basic/range.hpp>
#include <geode/basic/uuid.hpp>

#include <geode/mesh/core/edged_curve.hpp>

#include <geode/model/mixin/core/block.hpp>
#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/line_collection.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/builder/brep_builder.hpp>
#include <geode/model/representation/builder/section_builder.hpp>
#include <geode/model/representation/core/brep.hpp>
#include <geode/model/representation/core/mapping.hpp>
#include <geode/model/representation/core/section.hpp>

#include <geode/tests_config.hpp>

#include <geode/geosciences/explicit/mixin/core/embedded_well.hpp>
#include <geode/geosciences/explicit/mixin/core/fault.hpp>
#include <geode/geosciences/explicit/mixin/core/fault_block.hpp>
#include <geode/geosciences/explicit/mixin/core/horizon.hpp>
#include <geode/geosciences/explicit/mixin/core/stratigraphic_unit.hpp>
#include <geode/geosciences/explicit/representation/builder/cross_section_builder.hpp>
#include <geode/geosciences/explicit/representation/builder/structural_model_builder.hpp>
#include <geode/geosciences/explicit/representation/core/cross_section.hpp>
#include <geode/geosciences/explicit/representation/core/detail/clone.hpp>
#include <geode/geosciences/explicit/representation/core/detail/helpers.hpp>
#include <geode/geosciences/explicit/representation/core/structural_model.hpp>
#include <geode/geosciences/explicit/representation/io/cross_section_input.hpp>
#include <geode/geosciences/explicit/representation/io/cross_section_output.hpp>
#include <geode/geosciences/explicit/representation/io/structural_model_input.hpp>
#include <geode/geosciences/explicit/representation/io/structural_model_output.hpp>

namespace
{
    class WarningRecorder : public geode::LoggerClient
    {
    public:
        void trace( const std::string& /*message*/ ) override {}
        void debug( const std::string& /*message*/ ) override {}
        void info( const std::string& /*message*/ ) override {}
        void warning( const std::string& message ) override
        {
            const std::lock_guard< std::mutex > lock{ mutex() };
            warnings().push_back( message );
        }
        void error( const std::string& /*message*/ ) override {}
        void critical( const std::string& /*message*/ ) override {}

        static void clear()
        {
            const std::lock_guard< std::mutex > lock{ mutex() };
            warnings().clear();
        }

        static void check_no_warning_with( std::string_view text )
        {
            const std::lock_guard< std::mutex > lock{ mutex() };
            for( const auto& warning : warnings() )
            {
                geode::OpenGeodeGeosciencesExplicitException::test(
                    !absl::StrContains( warning, text ),
                    "Unexpected warning: ", warning );
            }
        }

        static void check_no_warning()
        {
            check_no_warning_with( "" );
        }

    private:
        static std::mutex& mutex()
        {
            static std::mutex mutex;
            return mutex;
        }

        static std::vector< std::string >& warnings()
        {
            static std::vector< std::string > warnings;
            return warnings;
        }
    };

    template < typename Model >
    Model load_model( std::string_view filename )
    {
        if constexpr( Model::dim == 3 )
        {
            return geode::load_one(
                geode::load_structural_model( filename ), filename );
        }
        else
        {
            return geode::load_one(
                geode::load_cross_section( filename ), filename );
        }
    }

    template < typename Model >
    Model save_and_reload( const Model& model, std::string_view name )
    {
        const auto filename =
            absl::StrCat( name, ".", Model::native_extension_static() );
        if constexpr( Model::dim == 3 )
        {
            geode::save_structural_model( model, filename );
        }
        else
        {
            geode::save_cross_section( model, filename );
        }
        return load_model< Model >( filename );
    }

    struct ModelIds
    {
        std::array< geode::uuid, 4 > lines;
        geode::uuid main;
        geode::uuid sidetrack;
    };

    template < typename Model >
    ModelIds build_model( Model& model )
    {
        typename Model::Builder builder{ model };
        ModelIds ids;
        for( auto& line_id : ids.lines )
        {
            line_id = builder.add_line();
        }
        builder.add_embedded_well( ids.main );
        const auto& main = model.embedded_well( ids.main );
        builder.set_embedded_well_name( main, "main" );
        builder.add_line_in_embedded_well( model.line( ids.lines[0] ), main );
        builder.add_line_in_embedded_well( model.line( ids.lines[1] ), main );
        builder.add_line_in_embedded_well( model.line( ids.lines[2] ), main );

        ids.sidetrack = builder.add_embedded_well();
        const auto& sidetrack = model.embedded_well( ids.sidetrack );
        builder.set_embedded_well_name( sidetrack, "sidetrack" );
        builder.add_line_in_embedded_well(
            model.line( ids.lines[1] ), sidetrack );
        builder.add_line_in_embedded_well(
            model.line( ids.lines[3] ), sidetrack );
        return ids;
    }

    template < typename Range >
    std::vector< geode::uuid > sorted_ids( const Range& range )
    {
        std::vector< geode::uuid > ids;
        for( const auto& component : range )
        {
            ids.push_back( component.id() );
        }
        std::sort( ids.begin(), ids.end() );
        return ids;
    }

    template < typename Model >
    void check_items( const Model& model,
        const geode::uuid& well_id,
        std::vector< geode::uuid > expected_items )
    {
        const auto items = sorted_ids(
            model.embedded_well_items( model.embedded_well( well_id ) ) );
        std::sort( expected_items.begin(), expected_items.end() );
        geode::OpenGeodeGeosciencesExplicitException::test(
            items == expected_items, "Wrong items in EmbeddedWell ",
            well_id.string() );
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.nb_items( well_id ) == expected_items.size(),
            "Wrong number of items in EmbeddedWell ", well_id.string() );
    }

    template < typename Model >
    void check_name_and_active( const Model& model,
        const geode::uuid& well_id,
        std::string_view name,
        bool active )
    {
        const auto& well = model.embedded_well( well_id );
        geode::OpenGeodeGeosciencesExplicitException::test(
            well.name() == name, "Wrong EmbeddedWell name" );
        geode::OpenGeodeGeosciencesExplicitException::test(
            well.is_active() == active, "Wrong EmbeddedWell active status" );
    }

    template < typename Model >
    void test_creation()
    {
        Model model;
        const auto ids = build_model( model );
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.nb_embedded_wells() == 2,
            "Number of EmbeddedWells should be 2" );
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.has_embedded_well( ids.main ),
            "EmbeddedWell should have the given uuid" );
        geode::OpenGeodeGeosciencesExplicitException::test(
            !model.has_embedded_well( ids.lines[0] ),
            "A Line should not be an EmbeddedWell" );
        check_name_and_active( model, ids.main, "main", true );
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.embedded_well( ids.main ).component_type().get()
                == "EmbeddedWell",
            "Wrong EmbeddedWell component type" );
        check_items(
            model, ids.main, { ids.lines[0], ids.lines[1], ids.lines[2] } );
        check_items( model, ids.sidetrack, { ids.lines[1], ids.lines[3] } );
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.nb_collections( ids.lines[1] ) == 2,
            "Shared Line should be in 2 collections" );
        const auto& component = model.component( ids.main );
        geode::OpenGeodeGeosciencesExplicitException::test(
            component.id() == ids.main
                && component.component_type()
                       == model.embedded_well( ids.main ).component_type(),
            "EmbeddedWell should be found as a component of the model" );
    }

    template < typename Model >
    void test_active()
    {
        Model model;
        const auto ids = build_model( model );
        typename Model::Builder builder{ model };
        builder.set_embedded_well_active(
            model.embedded_well( ids.sidetrack ), false );
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.nb_embedded_wells() == 2,
            "Inactive EmbeddedWell should stay in the model" );
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.nb_active_embedded_wells() == 1,
            "Number of active EmbeddedWells should be 1" );
        std::vector< geode::uuid > active_wells;
        for( const auto& well : model.active_embedded_wells() )
        {
            active_wells.push_back( well.id() );
        }
        geode::OpenGeodeGeosciencesExplicitException::test(
            active_wells == std::vector< geode::uuid >{ ids.main },
            "Only the main EmbeddedWell should be active" );
    }

    template < typename Model >
    void test_removals()
    {
        Model model;
        const auto ids = build_model( model );
        typename Model::Builder builder{ model };
        builder.remove_embedded_well( model.embedded_well( ids.main ) );
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.nb_embedded_wells() == 1
                && !model.has_embedded_well( ids.main ),
            "Main EmbeddedWell should be removed" );
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.nb_lines() == 4,
            "Lines should be kept when removing their EmbeddedWell" );
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.nb_collections( ids.lines[1] ) == 1,
            "Shared Line should be in 1 collection" );

        builder.remove_line( model.line( ids.lines[3] ) );
        check_items( model, ids.sidetrack, { ids.lines[1] } );
    }

    template < typename Model >
    void test_copy()
    {
        Model model;
        const auto ids = build_model( model );
        typename Model::Builder builder{ model };
        builder.set_embedded_well_active(
            model.embedded_well( ids.sidetrack ), false );

        Model copy;
        typename Model::Builder copy_builder{ copy };
        const auto mapping = copy_builder.copy( model );
        const auto& wells = mapping.at(
            geode::EmbeddedWell< Model::dim >::component_type_static() );
        const auto& lines =
            mapping.at( geode::Line< Model::dim >::component_type_static() );
        geode::OpenGeodeGeosciencesExplicitException::test(
            copy.nb_embedded_wells() == 2,
            "Number of EmbeddedWells in copy should be 2" );
        const auto& main = wells.in2out( ids.main );
        const auto& sidetrack = wells.in2out( ids.sidetrack );
        geode::OpenGeodeGeosciencesExplicitException::test(
            main != ids.main && sidetrack != ids.sidetrack,
            "Copied EmbeddedWells should have new uuids" );
        check_name_and_active( copy, main, "main", true );
        check_name_and_active( copy, sidetrack, "sidetrack", false );
        check_items( copy, main,
            { lines.in2out( ids.lines[0] ), lines.in2out( ids.lines[1] ),
                lines.in2out( ids.lines[2] ) } );
        check_items( copy, sidetrack,
            { lines.in2out( ids.lines[1] ), lines.in2out( ids.lines[3] ) } );
    }

    template < typename Model >
    void test_copy_in_non_empty_model()
    {
        Model model;
        build_model( model );
        Model target;
        typename Model::Builder target_builder{ target };
        target_builder.add_embedded_well( geode::uuid{} );
        bool thrown{ false };
        try
        {
            target_builder.copy( model );
        }
        catch( const geode::OpenGeodeException& /*unused*/ )
        {
            thrown = true;
        }
        geode::OpenGeodeGeosciencesExplicitException::test( thrown,
            "Copy in a model holding only an EmbeddedWell should throw" );
        geode::OpenGeodeGeosciencesExplicitException::test(
            target.nb_embedded_wells() == 1 && target.nb_lines() == 0,
            "Non-empty model should not be modified" );
    }

    template < typename Model >
    void test_clone()
    {
        Model model;
        const auto ids = build_model( model );
        typename Model::Builder builder{ model };
        builder.set_embedded_well_active(
            model.embedded_well( ids.sidetrack ), false );

        const auto clone = model.clone();
        geode::OpenGeodeGeosciencesExplicitException::test(
            clone.nb_embedded_wells() == 2,
            "Number of EmbeddedWells in clone should be 2" );
        check_name_and_active( clone, ids.main, "main", true );
        check_name_and_active( clone, ids.sidetrack, "sidetrack", false );
        check_items(
            clone, ids.main, { ids.lines[0], ids.lines[1], ids.lines[2] } );
        check_items( clone, ids.sidetrack, { ids.lines[1], ids.lines[3] } );
    }

    template < typename Model >
    using BaseModel =
        std::conditional_t< Model::dim == 3, geode::BRep, geode::Section >;

    template < typename Model >
    ModelIds build_model_with_inactive_sidetrack( Model& model )
    {
        const auto ids = build_model( model );
        typename Model::Builder builder{ model };
        builder.set_embedded_well_active(
            model.embedded_well( ids.sidetrack ), false );
        return ids;
    }

    template < typename Model >
    void check_transferred_wells( const Model& model, const ModelIds& ids )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.nb_embedded_wells() == 2,
            "Number of transferred EmbeddedWells should be 2" );
        check_name_and_active( model, ids.main, "main", true );
        check_name_and_active( model, ids.sidetrack, "sidetrack", false );
    }

    template < typename Model >
    void test_transfer_split_line()
    {
        Model model;
        const auto ids = build_model_with_inactive_sidetrack( model );
        BaseModel< Model > new_model;
        typename BaseModel< Model >::Builder new_builder{ new_model };
        std::array< geode::uuid, 5 > new_lines;
        for( auto& line_id : new_lines )
        {
            line_id = new_builder.add_line();
        }
        geode::ModelGenericMapping mappings;
        auto& lines_mapping =
            mappings[geode::Line< Model::dim >::component_type_static()];
        lines_mapping.map( ids.lines[0], new_lines[0] );
        lines_mapping.map( ids.lines[0], new_lines[1] );
        lines_mapping.map( ids.lines[1], new_lines[2] );
        lines_mapping.map( ids.lines[2], new_lines[3] );
        lines_mapping.map( ids.lines[3], new_lines[4] );

        const Model transferred{ model, std::move( new_model ), mappings };
        check_transferred_wells( transferred, ids );
        check_items( transferred, ids.main,
            { new_lines[0], new_lines[1], new_lines[2], new_lines[3] } );
        check_items(
            transferred, ids.sidetrack, { new_lines[2], new_lines[4] } );
        geode::OpenGeodeGeosciencesExplicitException::test(
            transferred.nb_collections( new_lines[2] ) == 2,
            "Transferred shared Line should be in 2 collections" );
    }

    template < typename Model >
    void test_transfer_dropped_line()
    {
        Model model;
        const auto ids = build_model_with_inactive_sidetrack( model );
        BaseModel< Model > new_model;
        typename BaseModel< Model >::Builder new_builder{ new_model };
        geode::ModelGenericMapping mappings;
        auto& lines_mapping =
            mappings[geode::Line< Model::dim >::component_type_static()];
        std::array< geode::uuid, 3 > new_lines;
        for( const auto index : geode::Indices{ new_lines } )
        {
            new_lines[index] = new_builder.add_line();
            lines_mapping.map( ids.lines[index], new_lines[index] );
        }

        const Model transferred{ model, std::move( new_model ), mappings };
        check_transferred_wells( transferred, ids );
        check_items( transferred, ids.main,
            { new_lines[0], new_lines[1], new_lines[2] } );
        check_items( transferred, ids.sidetrack, { new_lines[1] } );
    }

    template < typename Model >
    void test_transfer_without_lines()
    {
        Model model;
        const auto ids = build_model_with_inactive_sidetrack( model );
        const Model transferred{ model, BaseModel< Model >{},
            geode::ModelGenericMapping{} };
        check_transferred_wells( transferred, ids );
        check_items( transferred, ids.main, {} );
        check_items( transferred, ids.sidetrack, {} );
    }

    template < typename Model >
    void test_transfer_with_stale_mapping()
    {
        Model model;
        const auto ids = build_model( model );
        geode::ModelGenericMapping mappings;
        mappings[geode::Line< Model::dim >::component_type_static()].map(
            ids.lines[0], geode::uuid{} );
        bool thrown{ false };
        try
        {
            const Model transferred{ model, BaseModel< Model >{}, mappings };
        }
        catch( const std::exception& /*unused*/ )
        {
            thrown = true;
        }
        geode::OpenGeodeGeosciencesExplicitException::test(
            thrown, "Transfer with a stale Line mapping should throw" );
    }

    template < typename Model >
    void test_geological_components_mappings()
    {
        Model model;
        const auto ids = build_model( model );
        geode::ModelCopyMapping geological_mappings;
        geode::detail::add_geology_clone_mapping( geological_mappings, model );
        geode::ModelGenericMapping component_mappings;
        geode::detail::add_geological_components_mappings< Model::dim >(
            geological_mappings, component_mappings );
        const auto& type =
            geode::EmbeddedWell< Model::dim >::component_type_static();
        geode::OpenGeodeGeosciencesExplicitException::test(
            component_mappings.has_mapping_type( type ),
            "EmbeddedWells should be in the component mappings" );
        const auto& wells_mapping = component_mappings.at( type );
        for( const auto& well_id : { ids.main, ids.sidetrack } )
        {
            const auto& new_wells = wells_mapping.in2out( well_id );
            geode::OpenGeodeGeosciencesExplicitException::test(
                new_wells.size() == 1 && new_wells.front() == well_id,
                "Wrong component mapping of EmbeddedWell ", well_id.string() );
        }
    }

    template < typename Model >
    void test_io()
    {
        Model model;
        const auto ids = build_model( model );
        typename Model::Builder builder{ model };
        builder.set_embedded_well_active(
            model.embedded_well( ids.sidetrack ), false );

        const auto reloaded = save_and_reload( model, "test_embedded_well" );
        geode::OpenGeodeGeosciencesExplicitException::test(
            reloaded.nb_embedded_wells() == 2,
            "Number of reloaded EmbeddedWells should be 2, not ",
            reloaded.nb_embedded_wells() );
        check_name_and_active( reloaded, ids.main, "main", true );
        check_name_and_active( reloaded, ids.sidetrack, "sidetrack", false );
        check_items(
            reloaded, ids.main, { ids.lines[0], ids.lines[1], ids.lines[2] } );
        check_items( reloaded, ids.sidetrack, { ids.lines[1], ids.lines[3] } );
        geode::OpenGeodeGeosciencesExplicitException::test(
            reloaded.nb_collections( ids.lines[1] ) == 2,
            "Reloaded shared Line should be in 2 collections" );
    }

    template < typename Range >
    geode::uuid id_from_name( const Range& range, std::string_view name )
    {
        for( const auto& component : range )
        {
            if( component.name() == name )
            {
                return component.id();
            }
        }
        throw geode::OpenGeodeGeosciencesExplicitException{ nullptr,
            geode::OpenGeodeException::TYPE::data, "No component named ",
            name };
    }

    template < typename Range >
    void check_components( const Range& range,
        std::vector< geode::uuid > expected_ids,
        std::string_view what )
    {
        std::sort( expected_ids.begin(), expected_ids.end() );
        geode::OpenGeodeGeosciencesExplicitException::test(
            sorted_ids( range ) == expected_ids, "Wrong ", what );
    }

    template < typename Model >
    std::array< geode::uuid, 4 > check_boundary_loop( const Model& model )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.nb_corners() == 4 && model.nb_lines() == 4,
            "Wrong number of Corners or Lines" );
        std::array< geode::uuid, 4 > corners;
        std::array< geode::uuid, 4 > lines;
        for( const auto index : geode::Indices{ lines } )
        {
            corners[index] = id_from_name(
                model.corners(), absl::StrCat( "corner", index ) );
            lines[index] =
                id_from_name( model.lines(), absl::StrCat( "line", index ) );
        }
        for( const auto index : geode::Indices{ lines } )
        {
            const auto& line = model.line( lines[index] );
            const auto& first = model.corner( corners[index] );
            const auto& last = model.corner( corners[( index + 1 ) % 4] );
            check_components( model.boundaries( line ),
                { first.id(), last.id() }, "Line boundaries" );
            geode::OpenGeodeGeosciencesExplicitException::test(
                model.unique_vertex( { line.component_id(), 0 } )
                        == model.unique_vertex( { first.component_id(), 0 } )
                    && model.unique_vertex( { line.component_id(),
                           line.mesh().nb_vertices() - 1 } )
                           == model.unique_vertex( { last.component_id(), 0 } ),
                "Wrong extremities of ", line.name().value() );
        }
        return lines;
    }

    template < typename Model >
    void check_geology( const Model& model,
        const geode::uuid& fault_item,
        const geode::uuid& horizon_item,
        const geode::uuid& unit_item )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.nb_faults() == 1 && model.nb_horizons() == 1
                && model.nb_fault_blocks() == 1
                && model.nb_stratigraphic_units() == 1,
            "Wrong number of geological components" );
        const auto& fault =
            model.fault( id_from_name( model.faults(), "fault" ) );
        geode::OpenGeodeGeosciencesExplicitException::test(
            fault.type() == geode::Fault< Model::dim >::FAULT_TYPE::normal,
            "Wrong Fault type" );
        check_components(
            model.fault_items( fault ), { fault_item }, "Fault items" );
        const auto& horizon =
            model.horizon( id_from_name( model.horizons(), "horizon" ) );
        geode::OpenGeodeGeosciencesExplicitException::test(
            horizon.contact_type()
                == geode::Horizon< Model::dim >::CONTACT_TYPE::erosion,
            "Wrong Horizon contact type" );
        check_components(
            model.horizon_items( horizon ), { horizon_item }, "Horizon items" );
        const auto& fault_block = model.fault_block(
            id_from_name( model.fault_blocks(), "fault_block" ) );
        check_components( model.fault_block_items( fault_block ), { unit_item },
            "FaultBlock items" );
        const auto& unit = model.stratigraphic_unit(
            id_from_name( model.stratigraphic_units(), "unit" ) );
        check_components( model.stratigraphic_unit_items( unit ), { unit_item },
            "StratigraphicUnit items" );
    }

    /*!
     * Check everything stored in the before_embedded_wells files, and return
     * the two Lines of the "trajectory" LineCollection.
     */
    template < typename Model >
    std::vector< geode::uuid > check_content_from_before_embedded_wells(
        const Model& model )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.name() == "before embedded wells", "Wrong model name" );
        const auto lines = check_boundary_loop( model );
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.nb_surfaces() == 1, "Number of Surfaces should be 1" );
        const auto surface_id = id_from_name( model.surfaces(), "surface" );
        check_components( model.boundaries( model.surface( surface_id ) ),
            { lines.begin(), lines.end() }, "Surface boundaries" );
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.nb_line_collections() == 1,
            "Number of LineCollections should be 1" );
        const std::vector< geode::uuid > trajectory_lines{ lines[0], lines[1] };
        check_components(
            model.line_collection_items( model.line_collection(
                id_from_name( model.line_collections(), "trajectory" ) ) ),
            trajectory_lines, "LineCollection items" );
        if constexpr( Model::dim == 3 )
        {
            geode::OpenGeodeGeosciencesExplicitException::test(
                model.nb_unique_vertices() == 5,
                "Number of unique vertices should be 5" );
            geode::OpenGeodeGeosciencesExplicitException::test(
                model.nb_blocks() == 1, "Number of Blocks should be 1" );
            const auto block_id = id_from_name( model.blocks(), "block" );
            check_components( model.boundaries( model.block( block_id ) ),
                { surface_id }, "Block boundaries" );
            check_geology( model, surface_id, surface_id, block_id );
        }
        else
        {
            geode::OpenGeodeGeosciencesExplicitException::test(
                model.nb_unique_vertices() == 4,
                "Number of unique vertices should be 4" );
            check_geology( model, lines[2], lines[3], surface_id );
        }
        return trajectory_lines;
    }

    template < typename Model >
    void test_files_from_before_embedded_wells()
    {
        WarningRecorder::clear();
        auto model = load_model< Model >( absl::StrCat( geode::DATA_PATH,
            "before_embedded_wells.", Model::native_extension_static() ) );
        WarningRecorder::check_no_warning();
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.nb_embedded_wells() == 0,
            "File from before EmbeddedWells should not have any" );
        const auto trajectory_lines =
            check_content_from_before_embedded_wells( model );

        typename Model::Builder builder{ model };
        const auto well_id = builder.add_embedded_well();
        const auto& well = model.embedded_well( well_id );
        builder.set_embedded_well_name( well, "well" );
        for( const auto& line_id : trajectory_lines )
        {
            builder.add_line_in_embedded_well( model.line( line_id ), well );
        }
        const auto upgraded =
            save_and_reload( model, "test_upgraded_with_embedded_well" );
        check_content_from_before_embedded_wells( upgraded );
        geode::OpenGeodeGeosciencesExplicitException::test(
            upgraded.nb_embedded_wells() == 1,
            "Upgraded file should have 1 EmbeddedWell, not ",
            upgraded.nb_embedded_wells() );
        check_name_and_active( upgraded, well_id, "well", true );
        check_items( upgraded, well_id, trajectory_lines );
    }

    void test_older_file()
    {
        WarningRecorder::clear();
        const auto model = load_model< geode::StructuralModel >(
            absl::StrCat( geode::DATA_PATH,
                "structural_model_without_fault_blocks_and_units.og_strm" ) );
        WarningRecorder::check_no_warning_with( "embedded_wells" );
        geode::OpenGeodeGeosciencesExplicitException::test(
            model.nb_embedded_wells() == 0,
            "Older file should not have any EmbeddedWell" );
    }

    template < typename Model >
    void test_model()
    {
        test_creation< Model >();
        test_active< Model >();
        test_removals< Model >();
        test_copy< Model >();
        test_copy_in_non_empty_model< Model >();
        test_clone< Model >();
        test_transfer_split_line< Model >();
        test_transfer_dropped_line< Model >();
        test_transfer_without_lines< Model >();
        test_transfer_with_stale_mapping< Model >();
        test_geological_components_mappings< Model >();
        test_io< Model >();
        test_files_from_before_embedded_wells< Model >();
    }
} // namespace

int main()
{
    try
    {
        geode::OpenGeodeGeosciencesExplicitLibrary::initialize();
        geode::LoggerManager::register_client(
            std::make_unique< WarningRecorder >() );

        test_model< geode::StructuralModel >();
        test_model< geode::CrossSection >();
        test_older_file();

        geode::Logger::info( "TEST SUCCESS" );
        return 0;
    }
    catch( ... )
    {
        return geode::geode_lippincott();
    }
}
