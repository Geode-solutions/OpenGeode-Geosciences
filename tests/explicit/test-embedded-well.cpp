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
#include <string_view>
#include <vector>

#include <geode/basic/assert.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/uuid.hpp>

#include <geode/model/mixin/core/line.hpp>

#include <geode/geosciences/explicit/mixin/core/embedded_well.hpp>
#include <geode/geosciences/explicit/representation/builder/cross_section_builder.hpp>
#include <geode/geosciences/explicit/representation/builder/structural_model_builder.hpp>
#include <geode/geosciences/explicit/representation/core/cross_section.hpp>
#include <geode/geosciences/explicit/representation/core/structural_model.hpp>

namespace
{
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

    template < typename Model >
    void check_items( const Model& model,
        const geode::uuid& well_id,
        std::vector< geode::uuid > expected_items )
    {
        std::vector< geode::uuid > items;
        for( const auto& line :
            model.embedded_well_items( model.embedded_well( well_id ) ) )
        {
            items.push_back( line.id() );
        }
        std::sort( items.begin(), items.end() );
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
    void test_model()
    {
        test_creation< Model >();
        test_active< Model >();
        test_removals< Model >();
        test_copy< Model >();
        test_copy_in_non_empty_model< Model >();
        test_clone< Model >();
    }
} // namespace

int main()
{
    try
    {
        geode::OpenGeodeGeosciencesExplicitLibrary::initialize();

        test_model< geode::StructuralModel >();
        test_model< geode::CrossSection >();

        geode::Logger::info( "TEST SUCCESS" );
        return 0;
    }
    catch( ... )
    {
        return geode::geode_lippincott();
    }
}
