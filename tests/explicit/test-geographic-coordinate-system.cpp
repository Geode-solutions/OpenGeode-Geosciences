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

#include <array>
#include <cmath>
#include <fstream>
#include <iterator>
#include <memory>
#include <mutex>
#include <optional>

#include <absl/algorithm/container.h>
#include <absl/strings/str_cat.h>
#include <absl/types/span.h>

#include <geode/basic/assert.hpp>
#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/progress_logger.hpp>
#include <geode/basic/progress_logger_client.hpp>
#include <geode/basic/progress_logger_manager.hpp>
#include <geode/basic/progress_operation.hpp>
#include <geode/basic/range.hpp>
#include <geode/basic/timer.hpp>

#include <geode/geometry/bounding_box.hpp>
#include <geode/geometry/coordinate_system.hpp>
#include <geode/geometry/point.hpp>
#include <geode/geometry/vector.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/builder/grid_coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/builder/triangulated_surface_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/grid_coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/light_regular_grid.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/core/triangulated_surface.hpp>
#include <geode/mesh/io/light_regular_grid_input.hpp>
#include <geode/mesh/io/light_regular_grid_output.hpp>
#include <geode/mesh/io/triangulated_surface_input.hpp>
#include <geode/mesh/io/triangulated_surface_output.hpp>

#include <geode/model/helpers/component_mesh_point3d.hpp>
#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/builder/brep_builder.hpp>
#include <geode/model/representation/builder/section_builder.hpp>
#include <geode/model/representation/builder/wire_builder.hpp>
#include <geode/model/representation/core/brep.hpp>
#include <geode/model/representation/core/section.hpp>
#include <geode/model/representation/core/wire.hpp>
#include <geode/model/representation/io/wire_input.hpp>
#include <geode/model/representation/io/wire_output.hpp>

#include <geode/geosciences/explicit/geometry/geographic_coordinate_system.hpp>
#include <geode/geosciences/explicit/geometry/geographic_coordinate_system_helper.hpp>
#include <geode/geosciences/explicit/representation/builder/well_builder.hpp>
#include <geode/geosciences/explicit/representation/core/well.hpp>
#include <geode/geosciences/explicit/representation/io/well_input.hpp>
#include <geode/geosciences/explicit/representation/io/well_output.hpp>

#include <geode/tests_config.hpp>

namespace
{
    class RecordingClient : public geode::ProgressLoggerClient
    {
    public:
        static std::vector< geode::ProgressOperation > take()
        {
            const std::lock_guard< std::mutex > locking{ mutex() };
            auto result = std::move( operations() );
            operations().clear();
            return result;
        }

        static std::vector< geode::uuid > take_failed()
        {
            const std::lock_guard< std::mutex > locking{ mutex() };
            auto result = std::move( failed_loggers() );
            failed_loggers().clear();
            return result;
        }

    private:
        static std::vector< geode::uuid >& failed_loggers()
        {
            static std::vector< geode::uuid > loggers;
            return loggers;
        }

        static std::mutex& mutex()
        {
            static std::mutex mutex;
            return mutex;
        }

        static std::vector< geode::ProgressOperation >& operations()
        {
            static std::vector< geode::ProgressOperation > operations;
            return operations;
        }

        void start( const geode::uuid& /*progress_logger_id*/,
            geode::Logger::LEVEL /*level*/,
            const std::string& /*message*/,
            geode::index_t /*nb_steps*/ ) override
        {
        }

        void update( const geode::uuid& /*progress_logger_id*/,
            geode::Logger::LEVEL /*level*/,
            geode::index_t /*current_step*/,
            geode::index_t /*nb_steps*/ ) override
        {
        }

        void completed( const geode::uuid& /*progress_logger_id*/,
            geode::Logger::LEVEL /*level*/ ) override
        {
        }

        void failed( const geode::uuid& progress_logger_id,
            geode::Logger::LEVEL /*level*/ ) override
        {
            const std::lock_guard< std::mutex > locking{ mutex() };
            failed_loggers().push_back( progress_logger_id );
        }

        void operation_update(
            const geode::ProgressOperation& operation ) override
        {
            const std::lock_guard< std::mutex > locking{ mutex() };
            operations().push_back( operation );
        }
    };

    class EveryOperationEvent
    {
    public:
        EveryOperationEvent()
        {
            geode::ProgressLoggerManager::set_operation_refresh_interval(
                absl::ZeroDuration() );
            RecordingClient::take();
            RecordingClient::take_failed();
        }

        ~EveryOperationEvent()
        {
            geode::ProgressLoggerManager::set_operation_refresh_interval(
                absl::Seconds( 1 ) );
        }

        EveryOperationEvent( const EveryOperationEvent& ) = delete;
        EveryOperationEvent& operator=( const EveryOperationEvent& ) = delete;
        EveryOperationEvent( EveryOperationEvent&& ) = delete;
        EveryOperationEvent& operator=( EveryOperationEvent&& ) = delete;
    };

    /*
     * Check that the recorded events hold one operation, started by the test
     * as an application would, in which the logger with the given message
     * has a child logger in a running snapshot, that no logger failed, and
     * that the operation completes with fraction 1.
     */
    void check_progress_operation( std::string_view message )
    {
        const auto operations = RecordingClient::take();
        geode::OpenGeodeGeosciencesExplicitException::test(
            RecordingClient::take_failed().empty(), "Progress operation ",
            message, " should not end any logger as failed" );
        std::optional< geode::uuid > operation_id;
        bool has_child{ false };
        for( const auto& operation : operations )
        {
            if( operation.status != geode::PROGRESS_STATUS::running )
            {
                continue;
            }
            for( const auto& logger : operation.loggers )
            {
                if( logger.message != message )
                {
                    continue;
                }
                operation_id = operation.id;
                has_child = has_child
                            || absl::c_any_of( operation.loggers,
                                [&logger]( const auto& other ) {
                                    return other.parent == logger.id;
                                } );
            }
        }
        geode::OpenGeodeGeosciencesExplicitException::test(
            operation_id.has_value(), "No progress operation named ", message );
        geode::OpenGeodeGeosciencesExplicitException::test( has_child,
            "Progress operation ", message,
            " should report its phases as child loggers" );
        const auto completed = absl::c_any_of(
            operations, [&operation_id]( const auto& operation ) {
                return operation.id == operation_id.value()
                       && operation.status == geode::PROGRESS_STATUS::completed
                       && operation.fraction == 1.;
            } );
        geode::OpenGeodeGeosciencesExplicitException::test( completed,
            "Progress operation ", message,
            " should complete with fraction 1" );
    }

    /*
     * Run the conversion inside an operation root of the test, as an
     * application does, and check the progress of the conversion.
     */
    template < typename Conversion >
    void check_conversion_progress( Conversion&& conversion )
    {
        const EveryOperationEvent every_event;
        {
            geode::ProgressLogger operation{ geode::ProgressLogger::root,
                geode::Logger::LEVEL::info, "Test operation", 1 };
            conversion();
            operation.increment();
        }
        check_progress_operation( "Converting model coordinates" );
    }
} // namespace

void test_bitsery()
{
    const auto data_file =
        absl::StrCat( geode::DATA_PATH, "3patches.og_tsf2d" );
    auto surf = geode::load_one(
        geode::load_triangulated_surface< 2 >( data_file ), data_file );
    auto builder = geode::TriangulatedSurfaceBuilder2D::create( *surf );
    geode::assign_surface_mesh_geographic_coordinate_system_info(
        *surf, *builder, "test", { "EPSG", "2005", "test" } );
    geode::convert_surface_mesh_coordinate_reference_system(
        *surf, *builder, "test2", { "EPSG", "2008", "test2" } );
    geode::save_triangulated_surface( *surf, "crs.og_tsf2d" );

    geode::convert_surface_mesh_coordinate_reference_system(
        *surf, *builder, "back", { "EPSG", "2005", "back" } );
    const auto& original_crs = surf->main_coordinate_reference_system_manager()
                                   .find_coordinate_reference_system( "test" );
    for( const auto v : geode::Range{ surf->nb_vertices() } )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            surf->point( v ).inexact_equal( original_crs.point( v ) ),
            "Wrong round trip coordinate conversion" );
    }
    builder->main_coordinate_reference_system_manager_builder()
        .set_active_coordinate_reference_system( "test2" );

    const auto reloaded = geode::load_one(
        geode::load_triangulated_surface< 2 >( "crs.og_tsf2d" ),
        "crs.og_tsf2d" );
    const auto& crs_manager =
        reloaded->main_coordinate_reference_system_manager();
    geode::OpenGeodeGeosciencesExplicitException::test(
        crs_manager.active_coordinate_reference_system_name() == "test2",
        "Wrong reloaded active CRS name" );
    const auto& crs =
        dynamic_cast< const geode::GeographicCoordinateSystem2D& >(
            crs_manager.active_coordinate_reference_system() );
    geode::OpenGeodeGeosciencesExplicitException::test(
        crs.info().authority == "EPSG" && crs.info().code == "2008"
            && crs.info().name == "test2",
        "Wrong reloaded CRS info" );
    for( const auto v : geode::Range{ surf->nb_vertices() } )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            reloaded->point( v ) == surf->point( v ),
            "Wrong reloaded CRS coordinates" );
    }
}

void test_corrupted_info_size()
{
    std::string content;
    {
        std::ifstream file{ "crs.og_tsf2d", std::ifstream::binary };
        content.assign( std::istreambuf_iterator< char >{ file },
            std::istreambuf_iterator< char >{} );
    }
    const std::string code{ "\x04"
                            "2008" };
    const auto position = content.find( code );
    geode::OpenGeodeGeosciencesExplicitException::test(
        position != std::string::npos, "[Test] CRS code not found" );
    // Largest size bitsery can encode: 0x3FFFFFFF
    content.replace( position, 1, "\xFF\xFF\xFF\xFF" );
    {
        std::ofstream file{ "corrupted_crs.og_tsf2d", std::ofstream::binary };
        file << content;
    }
    try
    {
        const auto mesh = geode::load_one(
            geode::load_triangulated_surface< 2 >( "corrupted_crs.og_tsf2d" ),
            "corrupted_crs.og_tsf2d" );
    }
    catch( const geode::OpenGeodeException& exception )
    {
        geode::Logger::info(
            "Corrupted CRS info throws as expected: ", exception.what() );
        return;
    }
    throw geode::OpenGeodeGeosciencesExplicitException{ nullptr,
        geode::OpenGeodeException::TYPE::internal,
        "[Test] Corrupted CRS info should not be loaded" };
}

template < typename Function >
void check_throws( const Function& function, std::string_view message )
{
    try
    {
        function();
    }
    catch( const geode::OpenGeodeException& exception )
    {
        geode::Logger::info(
            message, " throws as expected: ", exception.what() );
        return;
    }
    throw geode::OpenGeodeGeosciencesExplicitException{ nullptr,
        geode::OpenGeodeException::TYPE::internal, "[Test] ", message,
        " should throw" };
}

constexpr geode::index_t NB_POSITIONS{ 4 };

// Positions ( p, p, p ) given in EPSG:27571
std::array< geode::Point3D, NB_POSITIONS > lambert1_positions()
{
    std::array< geode::Point3D, NB_POSITIONS > positions;
    for( const auto p : geode::Range{ NB_POSITIONS } )
    {
        const auto value = static_cast< double >( p );
        positions[p] = geode::Point3D{ { value, value, value } };
    }
    return positions;
}

// lambert1_positions() converted to EPSG:27572
std::array< geode::Point3D, NB_POSITIONS > lambert2_positions()
{
    return { geode::Point3D{ { 4273.64251995017, 1302920.55457198, 0 } },
        geode::Point3D{ { 4274.63159306906, 1302921.55102308, 1 } },
        geode::Point3D{ { 4275.62066620018, 1302922.54747419, 2 } },
        geode::Point3D{ { 4276.60973934352, 1302923.5439253, 3 } } };
}

void test_failed_mesh_conversion_leaves_no_attribute()
{
    const auto data_file =
        absl::StrCat( geode::DATA_PATH, "3patches.og_tsf2d" );
    auto surf = geode::load_one(
        geode::load_triangulated_surface< 2 >( data_file ), data_file );
    auto builder = geode::TriangulatedSurfaceBuilder2D::create( *surf );
    const auto nb_attributes =
        surf->vertex_attribute_manager().attribute_ids().size();
    check_throws(
        [&] {
            geode::convert_surface_mesh_coordinate_reference_system(
                *surf, *builder, "geo", { "EPSG", "2008", "geo" } );
        },
        "Conversion from a non geographic CRS" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        surf->vertex_attribute_manager().attribute_ids().size()
            == nb_attributes,
        "Failed conversion from a non geographic CRS created an attribute" );

    geode::assign_surface_mesh_geographic_coordinate_system_info(
        *surf, *builder, "unknown", { "EPSG", "99999", "unknown" } );
    check_throws(
        [&] {
            geode::convert_surface_mesh_coordinate_reference_system(
                *surf, *builder, "geo", { "EPSG", "2008", "geo" } );
        },
        "Conversion from an unknown CRS" );
    const auto& crs_manager = surf->main_coordinate_reference_system_manager();
    geode::OpenGeodeGeosciencesExplicitException::test(
        surf->vertex_attribute_manager().attribute_ids().size() == nb_attributes
            && !crs_manager.coordinate_reference_system_exists( "geo" )
            && crs_manager.active_coordinate_reference_system_name()
                   == "unknown",
        "Failed conversion from an unknown CRS modified the mesh" );
}

void test_assign_validation()
{
    const auto data_file =
        absl::StrCat( geode::DATA_PATH, "3patches.og_tsf2d" );
    auto surf = geode::load_one(
        geode::load_triangulated_surface< 2 >( data_file ), data_file );
    auto builder = geode::TriangulatedSurfaceBuilder2D::create( *surf );
    geode::assign_surface_mesh_geographic_coordinate_system_info(
        *surf, *builder, "first", { "EPSG", "2005", "first" } );
    geode::convert_surface_mesh_coordinate_reference_system(
        *surf, *builder, "second", { "EPSG", "2008", "second" } );
    const auto& crs_manager = surf->main_coordinate_reference_system_manager();
    const auto active_crs = [&crs_manager]() -> decltype( auto ) {
        return dynamic_cast< const geode::GeographicCoordinateSystem2D& >(
            crs_manager.active_coordinate_reference_system() );
    };
    check_throws(
        [&] {
            geode::assign_surface_mesh_geographic_coordinate_system_info(
                *surf, *builder, "first", { "EPSG", "2005", "renamed" } );
        },
        "Assignment to an existing CRS name" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        crs_manager.active_coordinate_reference_system_name() == "second"
            && active_crs().attribute_name() == "second"
            && active_crs().info().code == "2008",
        "Failed assignment modified the mesh" );

    geode::assign_surface_mesh_geographic_coordinate_system_info(
        *surf, *builder, "second", { "EPSG", "2154", "renamed" } );
    geode::OpenGeodeGeosciencesExplicitException::test(
        crs_manager.active_coordinate_reference_system_name() == "second"
            && active_crs().attribute_name() == "renamed"
            && active_crs().info().code == "2154",
        "Wrong assignment to the active CRS name" );
}

struct ModelState
{
    std::vector< std::string > active_names;
    std::vector< geode::index_t > nb_attributes;
};

// The 3D CRS manager of a BRep mesh is its main CRS manager
template < typename Model >
ModelState model_state( const Model& model )
{
    ModelState state;
    const auto add_state = [&state]( const auto& mesh ) {
        state.active_names.emplace_back(
            mesh.coordinate_reference_system_manager3D()
                .active_coordinate_reference_system_name() );
        state.nb_attributes.push_back(
            mesh.vertex_attribute_manager().attribute_ids().size() );
    };
    for( const auto& corner : model.corners() )
    {
        add_state( corner.mesh() );
    }
    for( const auto& line : model.lines() )
    {
        add_state( line.mesh() );
    }
    return state;
}

template < typename Model >
void check_model_unchanged( const Model& model, const ModelState& state )
{
    const auto new_state = model_state( model );
    geode::OpenGeodeGeosciencesExplicitException::test(
        new_state.active_names == state.active_names
            && new_state.nb_attributes == state.nb_attributes,
        "Failed model operation partially modified the model" );
}

// Corners are processed before lines: make only the line invalid
void test_brep_atomicity(
    const geode::GeographicCoordinateSystemInfo& line_info,
    bool register_target_on_line )
{
    geode::BRep brep;
    geode::BRepBuilder builder{ brep };
    for( const auto c : geode::Range{ 3 } )
    {
        const auto& corner_id = builder.add_corner();
        const auto& corner = brep.corner( corner_id );
        auto mesh_builder = builder.corner_mesh_builder( corner );
        const auto value = static_cast< double >( c );
        mesh_builder->create_point( geode::Point3D{ { value, value, 0 } } );
        geode::assign_point_set_geographic_coordinate_system_info(
            corner.mesh(), *mesh_builder, "geo", { "EPSG", "27571", "geo" } );
    }
    const auto& line_id = builder.add_line();
    const auto& line = brep.line( line_id );
    auto line_builder = builder.line_mesh_builder( line );
    line_builder->create_point( geode::Point3D{ { 0, 0, 0 } } );
    line_builder->create_point( geode::Point3D{ { 1, 1, 0 } } );
    line_builder->create_edge( 0, 1 );
    if( !line_info.authority.empty() )
    {
        geode::assign_edged_curve_geographic_coordinate_system_info(
            line.mesh(), *line_builder, "geo", line_info );
    }
    if( register_target_on_line )
    {
        line_builder->main_coordinate_reference_system_manager_builder()
            .register_coordinate_reference_system( "target",
                std::make_shared< geode::GeographicCoordinateSystem3D >(
                    line.mesh().vertex_attribute_manager(),
                    geode::GeographicCoordinateSystemInfo{
                        "EPSG", "27572", "target" } ) );
    }
    line_builder.reset();
    const auto state = model_state( brep );
    check_throws(
        [&] {
            geode::convert_brep_coordinate_reference_system(
                brep, builder, "target", { "EPSG", "27572", "target" } );
        },
        "Invalid BRep conversion" );
    check_model_unchanged( brep, state );
    if( register_target_on_line )
    {
        check_throws(
            [&] {
                geode::assign_brep_geographic_coordinate_system_info(
                    brep, builder, "target", { "EPSG", "27572", "target" } );
            },
            "Invalid BRep assignment" );
        check_model_unchanged( brep, state );
    }
}

void test_brep_conversion_atomicity()
{
    test_brep_atomicity( { "", "", "" }, false );
    test_brep_atomicity( { "EPSG", "99999", "unknown" }, false );
    test_brep_atomicity( { "EPSG", "27571", "geo" }, true );
}

void test_brep_conversion()
{
    geode::BRep brep;
    geode::BRepBuilder builder{ brep };
    constexpr geode::index_t NB_CORNERS{ 4 };
    for( const auto c : geode::Range{ NB_CORNERS } )
    {
        const auto& corner = brep.corner( builder.add_corner() );
        auto mesh_builder = builder.corner_mesh_builder( corner );
        const auto value = static_cast< double >( c );
        mesh_builder->create_point( geode::Point3D{ { value, value, value } } );
    }
    const auto& line = brep.line( builder.add_line() );
    {
        auto line_builder = builder.line_mesh_builder( line );
        line_builder->create_point( geode::Point3D{ { 1000, 2000, 3 } } );
        line_builder->create_point( geode::Point3D{ { 4000, 5000, 6 } } );
        line_builder->create_edge( 0, 1 );
    }
    geode::assign_brep_geographic_coordinate_system_info(
        brep, builder, "lambert", { "EPSG", "27571", "I" } );
    {
        // The line is already in the target CRS
        auto line_builder = builder.line_mesh_builder( line );
        geode::assign_edged_curve_geographic_coordinate_system_info(
            line.mesh(), *line_builder, "lambert", { "EPSG", "27572", "II" } );
    }
    check_conversion_progress( [&] {
        geode::convert_brep_coordinate_reference_system(
            brep, builder, "lambert2", { "EPSG", "27572", "II" } );
    } );
    const auto answers = lambert2_positions();
    for( const auto& corner : brep.corners() )
    {
        const auto& mesh = corner.mesh();
        geode::OpenGeodeGeosciencesExplicitException::test(
            mesh.main_coordinate_reference_system_manager()
                    .active_coordinate_reference_system_name()
                == "lambert2",
            "Wrong active CRS after BRep conversion" );
        const auto& point = mesh.point( 0 );
        const auto c =
            static_cast< geode::index_t >( std::round( point.value( 2 ) ) );
        geode::OpenGeodeGeosciencesExplicitException::test(
            c < NB_CORNERS && point.inexact_equal( answers[c] ),
            "Wrong corner coordinates after BRep conversion: ",
            point.string() );
    }
    geode::OpenGeodeGeosciencesExplicitException::test(
        line.mesh().point( 0 ).inexact_equal(
            geode::Point3D{ { 1000, 2000, 3 } } )
            && line.mesh().point( 1 ).inexact_equal(
                geode::Point3D{ { 4000, 5000, 6 } } ),
        "Wrong line coordinates after BRep conversion" );
}

void test_section_conversion()
{
    geode::Section section;
    geode::SectionBuilder builder{ section };
    constexpr geode::index_t NB_CORNERS{ 4 };
    for( const auto c : geode::Range{ NB_CORNERS } )
    {
        const auto& corner = section.corner( builder.add_corner() );
        auto mesh_builder = builder.corner_mesh_builder( corner );
        const auto value = 1000. * static_cast< double >( c + 1 );
        mesh_builder->create_point( geode::Point2D{ { value, value } } );
    }
    geode::assign_section_geographic_coordinate_system_info(
        section, builder, "lambert", { "EPSG", "27571", "I" } );
    check_conversion_progress( [&] {
        geode::convert_section_coordinate_reference_system(
            section, builder, "lambert2", { "EPSG", "27572", "II" } );
    } );
    for( const auto& corner : section.corners() )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            corner.mesh()
                    .main_coordinate_reference_system_manager()
                    .active_coordinate_reference_system_name()
                == "lambert2",
            "Wrong active CRS after Section conversion" );
    }
}

// Wire vertex w has the native 1D coordinate 10 * w and the 3D position
// lambert1_positions()[w]
constexpr double WIRE_SPACING{ 10 };

template < typename Mesh >
geode::index_t wire_vertex( const Mesh& mesh, geode::index_t vertex )
{
    return static_cast< geode::index_t >(
        std::round( mesh.point( vertex ).value( 0 ) / WIRE_SPACING ) );
}

// Register and activate the 3D CRS COMPONENT_MESH_3D_CRS_NAME, based on an
// attribute if the info has no authority, geographic otherwise
template < typename Mesh, typename MeshBuilder >
void add_position_3d( const Mesh& mesh,
    MeshBuilder& builder,
    const geode::GeographicCoordinateSystemInfo& info )
{
    std::shared_ptr< geode::AttributeCoordinateReferenceSystem3D > crs;
    if( info.authority.empty() )
    {
        crs = std::make_shared< geode::AttributeCoordinateReferenceSystem3D >(
            mesh.vertex_attribute_manager(),
            geode::COMPONENT_MESH_3D_CRS_NAME );
    }
    else
    {
        crs = std::make_shared< geode::GeographicCoordinateSystem3D >(
            mesh.vertex_attribute_manager(), info );
    }
    const auto positions = lambert1_positions();
    for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
    {
        crs->set_point( vertex, positions[wire_vertex( mesh, vertex )] );
    }
    auto crs_builder = builder.coordinate_reference_system_manager_builder3D();
    crs_builder.register_coordinate_reference_system(
        geode::COMPONENT_MESH_3D_CRS_NAME, std::move( crs ) );
    crs_builder.set_active_coordinate_reference_system(
        geode::COMPONENT_MESH_3D_CRS_NAME );
}

template < typename Model, typename Builder >
const geode::Line1D& add_wire_line(
    const Model& wire, Builder& builder, geode::index_t first_vertex )
{
    const auto& line = wire.line( builder.add_line() );
    auto mesh_builder = builder.line_mesh_builder( line );
    for( const auto vertex : geode::Range{ first_vertex, first_vertex + 2 } )
    {
        mesh_builder->create_point( geode::Point1D{
            { WIRE_SPACING * static_cast< double >( vertex ) } } );
    }
    mesh_builder->create_edge( 0, 1 );
    return line;
}

// One Corner on each Wire vertex and one Line between consecutive Corners,
// all with a 3D CRS COMPONENT_MESH_3D_CRS_NAME. Return the last Line.
template < typename Model, typename Builder >
const geode::Line1D& build_wire( const Model& wire,
    Builder& builder,
    const geode::GeographicCoordinateSystemInfo& info,
    const geode::GeographicCoordinateSystemInfo& last_line_info )
{
    for( const auto vertex : geode::Range{ NB_POSITIONS } )
    {
        const auto& corner = wire.corner( builder.add_corner() );
        auto mesh_builder = builder.corner_mesh_builder( corner );
        mesh_builder->create_point( geode::Point1D{
            { WIRE_SPACING * static_cast< double >( vertex ) } } );
        add_position_3d( corner.mesh(), *mesh_builder, info );
    }
    const geode::Line1D* last_line{ nullptr };
    for( const auto vertex : geode::Range{ NB_POSITIONS - 1 } )
    {
        last_line = &add_wire_line( wire, builder, vertex );
        add_position_3d( last_line->mesh(),
            *builder.line_mesh_builder( *last_line ),
            vertex == NB_POSITIONS - 2 ? last_line_info : info );
    }
    return *last_line;
}

// Native 1D coordinates and 1D CRS of every Corner and Line mesh
struct NativeState
{
    std::vector< geode::Point1D > points;
    std::vector< std::string > crs_names;
    std::vector< geode::index_t > nb_crs;
};

template < typename Model >
NativeState native_state( const Model& wire )
{
    NativeState state;
    const auto add_state = [&state]( const auto& mesh ) {
        for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
        {
            state.points.push_back( mesh.point( vertex ) );
        }
        const auto& manager = mesh.main_coordinate_reference_system_manager();
        state.crs_names.emplace_back(
            manager.active_coordinate_reference_system_name() );
        state.nb_crs.push_back( manager.nb_coordinate_reference_systems() );
    };
    for( const auto& corner : wire.corners() )
    {
        add_state( corner.mesh() );
    }
    for( const auto& line : wire.lines() )
    {
        add_state( line.mesh() );
    }
    return state;
}

template < typename Model >
void check_native_state(
    const Model& wire, const NativeState& state, std::string_view context )
{
    const auto new_state = native_state( wire );
    geode::OpenGeodeGeosciencesExplicitException::test(
        new_state.points == state.points
            && new_state.crs_names == state.crs_names
            && new_state.nb_crs == state.nb_crs,
        context, ": native 1D coordinates or 1D CRS changed" );
}

template < typename Mesh >
void check_position_3d( const Mesh& mesh,
    std::string_view crs_name,
    const geode::GeographicCoordinateSystemInfo& info,
    absl::Span< const geode::Point3D > positions,
    std::string_view context )
{
    const auto& manager = mesh.coordinate_reference_system_manager3D();
    geode::OpenGeodeGeosciencesExplicitException::test(
        manager.active_coordinate_reference_system_name() == crs_name, context,
        ": wrong active 3D CRS name" );
    const auto* crs =
        dynamic_cast< const geode::GeographicCoordinateSystem3D* >(
            &manager.active_coordinate_reference_system() );
    geode::OpenGeodeGeosciencesExplicitException::test(
        crs != nullptr && crs->info().authority_code() == info.authority_code()
            && crs->info().name == info.name,
        context, ": wrong geographic 3D CRS" );
    for( const auto vertex : geode::Range{ mesh.nb_vertices() } )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            crs->point( vertex ).inexact_equal(
                positions[wire_vertex( mesh, vertex )] ),
            context, ": wrong 3D point ", crs->point( vertex ).string() );
    }
}

template < typename Model >
void check_wire_crs( const Model& wire,
    const geode::uuid& skipped_line,
    std::string_view crs_name,
    const geode::GeographicCoordinateSystemInfo& info,
    absl::Span< const geode::Point3D > positions,
    std::string_view context )
{
    for( const auto& corner : wire.corners() )
    {
        check_position_3d( corner.mesh(), crs_name, info, positions,
            absl::StrCat( context, " Corner" ) );
    }
    for( const auto& line : wire.lines() )
    {
        if( line.id() != skipped_line )
        {
            check_position_3d( line.mesh(), crs_name, info, positions,
                absl::StrCat( context, " Line" ) );
        }
    }
    geode::OpenGeodeGeosciencesExplicitException::test(
        wire.line( skipped_line )
                .mesh()
                .coordinate_reference_system_manager3D()
                .nb_coordinate_reference_systems()
            == 0,
        context, ": Line without 3D CRS should be skipped" );
}

geode::Wire save_and_reload( const geode::Wire& wire )
{
    const auto filename = absl::StrCat( "crs.", wire.native_extension() );
    geode::save_wire( wire, filename );
    return geode::load_one( geode::load_wire( filename ), filename );
}

geode::Well save_and_reload( const geode::Well& well )
{
    const auto filename = absl::StrCat( "crs.", well.native_extension() );
    geode::save_well( well, filename );
    return geode::load_one( geode::load_well( filename ), filename );
}

template < typename Model, typename Builder >
void test_wire_conversion( std::string_view type )
{
    Model wire;
    Builder builder{ wire };
    build_wire( wire, builder, { "", "", "" }, { "", "", "" } );
    const auto& skipped_line = add_wire_line( wire, builder, 0 );
    const auto nb_skipped_attributes =
        skipped_line.mesh().vertex_attribute_manager().attribute_ids().size();
    const auto state = native_state( wire );

    const geode::GeographicCoordinateSystemInfo lambert1{ "EPSG", "27571",
        "I" };
    geode::assign_wire_geographic_coordinate_system_info(
        wire, builder, "lambert1", lambert1 );
    check_wire_crs( wire, skipped_line.id(), "lambert1", lambert1,
        lambert1_positions(), absl::StrCat( type, " assignment" ) );
    check_native_state( wire, state, absl::StrCat( type, " assignment" ) );

    const geode::GeographicCoordinateSystemInfo lambert2{ "EPSG", "27572",
        "II" };
    check_conversion_progress( [&] {
        geode::convert_wire_coordinate_reference_system(
            wire, builder, "lambert2", lambert2 );
    } );
    check_wire_crs( wire, skipped_line.id(), "lambert2", lambert2,
        lambert2_positions(), absl::StrCat( type, " conversion" ) );
    check_native_state( wire, state, absl::StrCat( type, " conversion" ) );
    geode::OpenGeodeGeosciencesExplicitException::test(
        skipped_line.mesh().vertex_attribute_manager().attribute_ids().size()
            == nb_skipped_attributes,
        type, ": skipped Line should keep its attributes" );

    const auto reloaded = save_and_reload( wire );
    check_wire_crs( reloaded, skipped_line.id(), "lambert2", lambert2,
        lambert2_positions(), absl::StrCat( "Reloaded ", type ) );
    check_native_state( reloaded, state, absl::StrCat( "Reloaded ", type ) );
}

void test_wire_without_position_3d()
{
    geode::Wire wire;
    geode::WireBuilder builder{ wire };
    builder.corner_mesh_builder( wire.corner( builder.add_corner() ) )
        ->create_point( geode::Point1D{ { 0 } } );
    add_wire_line( wire, builder, 0 );
    const auto state = model_state( wire );
    check_throws(
        [&] {
            geode::assign_wire_geographic_coordinate_system_info(
                wire, builder, "lambert1", { "EPSG", "27571", "I" } );
        },
        "Wire assignment without 3D CRS" );
    check_model_unchanged( wire, state );
    check_throws(
        [&] {
            geode::convert_wire_coordinate_reference_system(
                wire, builder, "lambert2", { "EPSG", "27572", "II" } );
        },
        "Wire conversion without 3D CRS" );
    check_model_unchanged( wire, state );
}

// Corners and Lines are processed in this order: make only the last Line
// invalid
void test_wire_atomicity(
    const geode::GeographicCoordinateSystemInfo& last_line_info,
    bool register_target_on_last_line )
{
    geode::Wire wire;
    geode::WireBuilder builder{ wire };
    const auto& last_line =
        build_wire( wire, builder, { "EPSG", "27571", "geo" }, last_line_info );
    if( register_target_on_last_line )
    {
        builder.line_mesh_builder( last_line )
            ->coordinate_reference_system_manager_builder3D()
            .register_coordinate_reference_system( "target",
                std::make_shared< geode::GeographicCoordinateSystem3D >(
                    last_line.mesh().vertex_attribute_manager(),
                    geode::GeographicCoordinateSystemInfo{
                        "EPSG", "27572", "target" } ) );
    }
    const auto state = model_state( wire );
    check_throws(
        [&] {
            geode::convert_wire_coordinate_reference_system(
                wire, builder, "target", { "EPSG", "27572", "target" } );
        },
        "Invalid Wire conversion" );
    check_model_unchanged( wire, state );
    if( register_target_on_last_line )
    {
        check_throws(
            [&] {
                geode::assign_wire_geographic_coordinate_system_info(
                    wire, builder, "target", { "EPSG", "27572", "target" } );
            },
            "Invalid Wire assignment" );
        check_model_unchanged( wire, state );
    }
}

void test_wire_conversion_atomicity()
{
    test_wire_atomicity( { "", "", "" }, false );
    test_wire_atomicity( { "EPSG", "99999", "unknown" }, false );
    test_wire_atomicity( { "EPSG", "27571", "geo" }, true );
}

void test_crs()
{
    const auto infos =
        geode::GeographicCoordinateSystemInfo::geographic_coordinate_systems();
    geode::OpenGeodeGeosciencesExplicitException::test(
        infos.size() == 13181, "Wrong number of supported CRS" );

    constexpr geode::index_t NB_POINTS{ 4 };
    geode::AttributeManager manager;
    manager.resize( NB_POINTS );

    geode::GeographicCoordinateSystem3D lambert1{ manager,
        { "EPSG", "27571", "I" } };
    for( const auto p : geode::Range{ NB_POINTS } )
    {
        const auto value = static_cast< double >( p );
        lambert1.set_point( p, geode::Point3D{ { value, value, value } } );
    }
    geode::GeographicCoordinateSystem3D lambert2{ manager,
        { "EPSG", "27572", "II" } };
    lambert2.import_coordinates( lambert1 );
    const auto answers = lambert2_positions();
    for( const auto p : geode::Range{ NB_POINTS } )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            lambert2.point( p ).inexact_equal( answers[p] ),
            "Wrong coordinate conversion" );
    }
}

void test_axis_order()
{
    constexpr geode::index_t NB_POINTS{ 2 };
    geode::AttributeManager manager;
    manager.resize( NB_POINTS );
    // Longitude first, latitude second
    geode::GeographicCoordinateSystem2D wgs84{ manager,
        { "EPSG", "4326", "WGS 84" } };
    wgs84.set_point( 0, geode::Point2D{ { 2.35, 48.85 } } );
    wgs84.set_point( 1, geode::Point2D{ { -73.9857, 40.7484 } } );
    geode::GeographicCoordinateSystem2D mercator{ manager,
        { "EPSG", "3857", "Mercator" } };
    mercator.import_coordinates( wgs84 );
    const std::array< geode::Point2D, NB_POINTS > answers{
        geode::Point2D{ { 261600.8033641929, 6249447.752791281 } },
        geode::Point2D{ { -8236050.4499839, 4975301.253789808 } },
    };
    for( const auto p : geode::Range{ NB_POINTS } )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            mercator.point( p ).inexact_equal( answers[p] ),
            "Wrong WGS 84 to Mercator conversion: ",
            mercator.point( p ).string() );
    }
    geode::GeographicCoordinateSystem2D back{ manager,
        { "EPSG", "4326", "back" } };
    back.import_coordinates( mercator );
    for( const auto p : geode::Range{ NB_POINTS } )
    {
        geode::OpenGeodeGeosciencesExplicitException::test(
            back.point( p ).inexact_equal( wgs84.point( p ) ),
            "Wrong Mercator to WGS 84 conversion: ", back.point( p ).string() );
    }
}

void test_invalid_code( const geode::GeographicCoordinateSystemInfo& from,
    const geode::GeographicCoordinateSystemInfo& to )
{
    geode::AttributeManager manager;
    manager.resize( 2 );
    geode::GeographicCoordinateSystem3D from_crs{ manager, from };
    geode::GeographicCoordinateSystem3D to_crs{ manager, to };
    try
    {
        to_crs.import_coordinates( from_crs );
    }
    catch( const geode::OpenGeodeException& exception )
    {
        geode::Logger::info(
            "Invalid CRS code throws as expected: ", exception.what() );
        return;
    }
    throw geode::OpenGeodeGeosciencesExplicitException{ nullptr,
        geode::OpenGeodeException::TYPE::internal,
        "[Test] Conversion with an invalid CRS code should throw" };
}

void test_invalid_codes()
{
    test_invalid_code( { "EPSG", "27571", "I" }, { "EPSG", "99999", "bad" } );
    test_invalid_code( { "EPSG", "99999", "bad" }, { "EPSG", "27571", "I" } );
    test_invalid_code( { "EPSG", "27571", "I" }, { "", "", "empty" } );
}

void test_failed_point_conversion()
{
    geode::AttributeManager manager;
    manager.resize( 3 );
    geode::GeographicCoordinateSystem3D wgs84{ manager,
        { "EPSG", "4326", "WGS 84" } };
    wgs84.set_point( 0, geode::Point3D{ { 1000, 1000, 0 } } );
    wgs84.set_point( 1, geode::Point3D{ { 1, 1, 0 } } );
    wgs84.set_point( 2, geode::Point3D{ { -1000, 1000, 0 } } );
    geode::GeographicCoordinateSystem3D mercator{ manager,
        { "EPSG", "3857", "Mercator" } };
    try
    {
        mercator.import_coordinates( wgs84 );
    }
    catch( const geode::OpenGeodeException& exception )
    {
        geode::Logger::info(
            "Invalid point conversion throws as expected: ", exception.what() );
        geode::OpenGeodeGeosciencesExplicitException::test(
            std::string_view{ exception.what() }.find( "2 points" )
                != std::string_view::npos,
            "Wrong number of failed points reported" );
        return;
    }
    throw geode::OpenGeodeGeosciencesExplicitException{ nullptr,
        geode::OpenGeodeException::TYPE::internal,
        "[Test] Conversion of an invalid point should throw" };
}

void test_mesh_clone_keeps_geographic_crs()
{
    auto mesh = geode::PointSet3D::create();
    auto builder = geode::PointSetBuilder3D::create( *mesh );
    builder->create_point( geode::Point3D{ { 0, 0, 0 } } );
    builder->create_point( geode::Point3D{ { 10, 20, 30 } } );
    auto crs_manager_builder =
        builder->main_coordinate_reference_system_manager_builder();
    const geode::GeographicCoordinateSystemInfo info{ "EPSG", "27571", "I" };
    auto crs = std::make_shared< geode::GeographicCoordinateSystem3D >(
        mesh->vertex_attribute_manager(), info );
    const std::array< geode::Point3D, 3 > values{ geode::Point3D{ { 1, 2, 3 } },
        geode::Point3D{ { 5, 6, 7 } }, geode::Point3D{ { 0, 0, 0 } } };
    crs->set_point( 0, values[0] );
    crs->set_point( 1, values[1] );
    crs_manager_builder.register_coordinate_reference_system( "geo", crs );

    const auto check_mesh = [&]( const geode::PointSet3D& checked,
                                std::string_view context ) {
        const auto& manager =
            checked.main_coordinate_reference_system_manager();
        geode::OpenGeodeGeosciencesExplicitException::test(
            manager.active_coordinate_reference_system_name() == "points"
                && manager.coordinate_reference_system_exists( "geo" ),
            context, ": wrong CRS names" );
        const auto* geo =
            dynamic_cast< const geode::GeographicCoordinateSystem3D* >(
                &manager.find_coordinate_reference_system( "geo" ) );
        geode::OpenGeodeGeosciencesExplicitException::test(
            geo != nullptr, context, ": lost the geographic CRS type" );
        geode::OpenGeodeGeosciencesExplicitException::test(
            geo->info().authority == info.authority
                && geo->info().code == info.code
                && geo->info().name == info.name,
            context, ": wrong CRS info" );
        for( const auto v : geode::Range{ 2 } )
        {
            geode::OpenGeodeGeosciencesExplicitException::test(
                geo->point( v ) == values[v], context, ": wrong CRS values" );
        }
        const auto& attributes = checked.vertex_attribute_manager();
        geode::OpenGeodeGeosciencesExplicitException::test(
            !attributes
                    .find_generic_attribute( dynamic_cast<
                        const geode::AttributeCoordinateReferenceSystem3D& >(
                        manager.active_coordinate_reference_system() )
                            .attribute_id() )
                    ->properties()
                    .interpolable
                && attributes.find_generic_attribute( geo->attribute_id() )
                    ->properties()
                    .interpolable,
            context, ": wrong interpolable flags" );
    };
    check_mesh( *mesh, "Original" );
    const auto clone = mesh->clone();
    check_mesh( *clone, "Clone" );

    auto clone_builder = geode::PointSetBuilder3D::create( *clone );
    const geode::Point3D new_point{ { 100, 200, 300 } };
    const auto new_vertex = clone_builder->create_point( new_point );
    clone->vertex_attribute_manager().interpolate_attribute_value(
        { { 0, 1 }, { 0.5, 0.5 } }, new_vertex );
    const auto& geo =
        dynamic_cast< const geode::GeographicCoordinateSystem3D& >(
            clone->main_coordinate_reference_system_manager()
                .find_coordinate_reference_system( "geo" ) );
    geode::OpenGeodeGeosciencesExplicitException::test(
        clone->point( new_vertex ) == new_point,
        "Interpolation modified the active point" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        geo.point( new_vertex ).inexact_equal( geode::Point3D{ { 3, 4, 5 } } ),
        "Wrong interpolated geographic CRS value: ",
        geo.point( new_vertex ).string() );
}

void test_info_from_authority_code()
{
    const auto wgs84 =
        geode::GeographicCoordinateSystemInfo::from_authority_code(
            "EPSG:4326" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        wgs84.authority == "EPSG" && wgs84.code == "4326"
            && wgs84.name == "WGS 84",
        "Wrong info from authority code: ", wgs84.string() );
    const auto lambert =
        geode::GeographicCoordinateSystemInfo::from_authority_code( "3949" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        lambert.authority_code() == "EPSG:3949" && !lambert.name.empty(),
        "Wrong info from code without authority: ", lambert.string() );
    check_throws(
        [] {
            static_cast< void >(
                geode::GeographicCoordinateSystemInfo::from_authority_code(
                    "EPSG:99999" ) );
        },
        "Unknown authority code" );
}

void test_light_regular_grid_crs()
{
    constexpr std::array< geode::index_t, 2 > CELLS_NUMBER{ 4, 3 };
    const geode::Point2D origin{ { 600000, 2400000 } };
    const std::array< geode::Vector2D, 2 > directions{
        geode::Vector2D{ { 1000, 200 } }, geode::Vector2D{ { -100, 2000 } }
    };
    geode::LightRegularGrid2D grid{ origin, CELLS_NUMBER, directions };
    check_throws(
        [&grid] {
            geode::convert_light_regular_grid_coordinate_reference_system(
                grid, "lambert2", { "EPSG", "27572", "II" } );
        },
        "Grid conversion from a non geographic CRS" );

    geode::assign_light_regular_grid_geographic_coordinate_system_info(
        grid, "lambert1", { "EPSG", "27571", "I" } );
    const auto& crs_manager = grid.grid_coordinate_reference_system_manager();
    geode::OpenGeodeGeosciencesExplicitException::test(
        crs_manager.nb_coordinate_reference_systems() == 1
            && crs_manager.active_coordinate_reference_system_name()
                   == "lambert1",
        "Assigned grid CRS should replace the default one" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        grid.grid_coordinate_system().origin() == origin,
        "Assigning a grid CRS should not move the grid" );

    geode::convert_light_regular_grid_coordinate_reference_system(
        grid, "lambert2", { "EPSG", "27572", "II" } );
    const auto& active_crs =
        dynamic_cast< const geode::GeographicGridCoordinateSystem2D& >(
            crs_manager.active_coordinate_reference_system() );
    geode::OpenGeodeGeosciencesExplicitException::test(
        active_crs.info().authority_code() == "EPSG:27572",
        "Wrong converted grid CRS info" );

    geode::AttributeManager manager;
    manager.resize( 3 );
    geode::GeographicCoordinateSystem2D lambert1{ manager,
        { "EPSG", "27571", "I" } };
    lambert1.set_point( 0, origin );
    lambert1.set_point( 1, origin + directions[0] * CELLS_NUMBER[0] );
    lambert1.set_point( 2, origin + directions[1] * CELLS_NUMBER[1] );
    geode::GeographicCoordinateSystem2D lambert2{ manager,
        { "EPSG", "27572", "II" } };
    lambert2.import_coordinates( lambert1 );
    geode::OpenGeodeGeosciencesExplicitException::test(
        grid.grid_point( { 0, 0 } ).inexact_equal( lambert2.point( 0 ) )
            && grid.grid_point( { CELLS_NUMBER[0], 0 } )
                .inexact_equal( lambert2.point( 1 ) )
            && grid.grid_point( { 0, CELLS_NUMBER[1] } )
                .inexact_equal( lambert2.point( 2 ) ),
        "Wrong converted grid geometry" );

    const auto filename = absl::StrCat( "crs.", grid.native_extension() );
    geode::save_light_regular_grid( grid.clone(), filename );
    auto reloaded = geode::load_one(
        geode::load_light_regular_grid< 2 >( filename ), filename );
    const auto& reloaded_crs =
        dynamic_cast< const geode::GeographicGridCoordinateSystem2D& >(
            reloaded.grid_coordinate_reference_system_manager()
                .active_coordinate_reference_system() );
    geode::OpenGeodeGeosciencesExplicitException::test(
        reloaded_crs.info().authority_code() == "EPSG:27572"
            && reloaded.grid_point( { 1, 1 } ) == grid.grid_point( { 1, 1 } ),
        "Wrong reloaded grid CRS" );

    geode::GridCoordinateReferenceSystemManagerBuilder2D{ reloaded }
        .set_active_coordinate_reference_system( "lambert1" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        reloaded.grid_coordinate_system().origin() == origin
            && reloaded.grid_coordinate_system().direction( 0 )
                   == directions[0],
        "Switching back to the original grid CRS should restore the grid" );
}

namespace
{
    geode::BoundingBox2D extent_around( double x, double y, double size )
    {
        return { geode::Point2D{ { x - size, y - size } },
            geode::Point2D{ { x + size, y + size } } };
    }

    bool fits( absl::Span< const geode::GeographicCoordinateSystemInfo > infos,
        std::string_view authority_code )
    {
        return absl::c_any_of( infos, [&authority_code]( const auto& info ) {
            return info.authority_code() == authority_code;
        } );
    }

    // NZTM (EPSG:2193) extents, GIS order: easting, northing
    const auto nz_extent = extent_around( 1750000, 5880000, 1000 );
    const auto nz_other_extent = extent_around( 1570000, 5180000, 1000 );
    // Lambert-93 (EPSG:2154) extent around Paris
    const auto france_extent = extent_around( 652000, 6861000, 1000 );
} // namespace

// Must be the first test calling fitting_geographic_coordinate_systems: it
// measures the build of the cache of the areas of use
void test_fitting_crs_timing()
{
    const std::array extents{ nz_extent };
    geode::Timer timer;
    const auto first = geode::GeographicCoordinateSystemInfo::
        fitting_geographic_coordinate_systems( extents );
    const auto first_duration = timer.raw_duration();
    geode::Logger::info( "First fitting CRS call: ", timer.duration() );
    timer.reset();
    const auto second = geode::GeographicCoordinateSystemInfo::
        fitting_geographic_coordinate_systems( extents );
    const auto second_duration = timer.raw_duration();
    geode::Logger::info( "Second fitting CRS call: ", timer.duration() );
    geode::OpenGeodeGeosciencesExplicitException::test(
        second_duration < absl::Milliseconds( 100 )
            && second_duration < first_duration,
        "[Test] Fitting CRS should be cached after the first call" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        first.size() == second.size(),
        "[Test] Fitting CRS should not depend on the cache state" );
}

void test_fitting_crs_projected()
{
    const std::array extents{ nz_extent };
    const auto infos = geode::GeographicCoordinateSystemInfo::
        fitting_geographic_coordinate_systems( extents );
    geode::Logger::info( "NZTM extent fits ", infos.size(), " CRSs" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        fits( infos, "EPSG:2193" ), "[Test] NZTM extent should fit EPSG:2193" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        !fits( infos, "EPSG:2154" ),
        "[Test] NZTM extent should not fit EPSG:2154" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        !fits( infos, "EPSG:4326" ),
        "[Test] NZTM extent should not fit EPSG:4326" );
    const auto nztm = absl::c_find_if( infos, []( const auto& info ) {
        return info.authority_code() == "EPSG:2193";
    } );
    geode::OpenGeodeGeosciencesExplicitException::test(
        nztm->name == "NZGD2000 / New Zealand Transverse Mercator 2000",
        "[Test] Wrong fitting CRS name" );
}

void test_fitting_crs_several_extents()
{
    const std::array mixed_extents{ nz_extent, france_extent };
    const auto mixed = geode::GeographicCoordinateSystemInfo::
        fitting_geographic_coordinate_systems( mixed_extents );
    geode::OpenGeodeGeosciencesExplicitException::test(
        !fits( mixed, "EPSG:2193" ) && !fits( mixed, "EPSG:2154" ),
        "[Test] NZ and France extents should not fit a NZ or France CRS" );
    const std::array nz_extents{ nz_extent, nz_other_extent };
    const auto nz = geode::GeographicCoordinateSystemInfo::
        fitting_geographic_coordinate_systems( nz_extents );
    geode::OpenGeodeGeosciencesExplicitException::test(
        fits( nz, "EPSG:2193" ), "[Test] Two NZ extents should fit EPSG:2193" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        geode::GeographicCoordinateSystemInfo::
            fitting_geographic_coordinate_systems( {} )
                .empty(),
        "[Test] No extent should fit no CRS" );
}

void test_fitting_crs_antimeridian()
{
    // Fiji 1986 / Fiji Map Grid: area of use from 176.81E to 178.15W
    const std::array projected_extents{ extent_around( 1967000, 3874000, 1000 ),
        extent_around( 2259000, 3865000, 1000 ) };
    geode::OpenGeodeGeosciencesExplicitException::test(
        fits( geode::GeographicCoordinateSystemInfo::
                  fitting_geographic_coordinate_systems( projected_extents ),
            "EPSG:3460" ),
        "[Test] Extents on both sides of the antimeridian should fit "
        "EPSG:3460" );
    // Fiji 1986, longitude and latitude in degrees
    const std::array geographic_extents{ extent_around( 178.44, -18.14, 0.01 ),
        extent_around( -178.8, -18.2, 0.01 ) };
    const auto geographic = geode::GeographicCoordinateSystemInfo::
        fitting_geographic_coordinate_systems( geographic_extents );
    geode::OpenGeodeGeosciencesExplicitException::test(
        fits( geographic, "EPSG:4720" ),
        "[Test] Extents on both sides of the antimeridian should fit "
        "EPSG:4720" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        fits( geographic, "EPSG:4326" ),
        "[Test] Degree extents should fit EPSG:4326" );
}

void test_fitting_crs_compound()
{
    // RGF93 v1 / Lambert-93 + NGF-IGN69 height: horizontal part EPSG:2154
    const std::array extents{ france_extent };
    const auto infos = geode::GeographicCoordinateSystemInfo::
        fitting_geographic_coordinate_systems( extents );
    geode::OpenGeodeGeosciencesExplicitException::test(
        fits( infos, "EPSG:2154" ) && fits( infos, "EPSG:5698" ),
        "[Test] Lambert-93 extent should fit EPSG:5698" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        !fits( geode::GeographicCoordinateSystemInfo::
                   fitting_geographic_coordinate_systems(
                       std::array{ nz_extent } ),
            "EPSG:5698" ),
        "[Test] NZTM extent should not fit EPSG:5698" );
}

void test_fitting_crs_geographic()
{
    const std::array extents{ extent_around( 175.0, -41.0, 0.1 ) };
    const auto infos = geode::GeographicCoordinateSystemInfo::
        fitting_geographic_coordinate_systems( extents );
    geode::OpenGeodeGeosciencesExplicitException::test(
        fits( infos, "EPSG:4167" ),
        "[Test] NZ degree extent should fit EPSG:4167" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        !fits( infos, "EPSG:2193" ),
        "[Test] NZ degree extent should not fit EPSG:2193" );
    const auto nzgd2000 = absl::c_find_if( infos, []( const auto& info ) {
        return info.authority_code() == "EPSG:4167";
    } );
    const auto wgs84 = absl::c_find_if( infos, []( const auto& info ) {
        return info.authority_code() == "EPSG:4326";
    } );
    geode::OpenGeodeGeosciencesExplicitException::test(
        wgs84 != infos.end(), "[Test] NZ degree extent should fit EPSG:4326" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        nzgd2000 < wgs84, "[Test] Smallest area of use should come first" );
}

void test_fitting_crs_paris_meridian_in_grads()
{
    // NTF (Paris): grads from the Paris meridian, Brest at -7.585, 53.767
    const std::array geographic_extents{ extent_around(
        -7.585, 53.767, 0.01 ) };
    geode::OpenGeodeGeosciencesExplicitException::test(
        fits( geode::GeographicCoordinateSystemInfo::
                  fitting_geographic_coordinate_systems( geographic_extents ),
            "EPSG:4807" ),
        "[Test] Grad extent should fit EPSG:4807" );
    // NTF (Paris) / Lambert zone II, around Brest
    const std::array projected_extents{ extent_around( 94900, 2398700, 1000 ) };
    geode::OpenGeodeGeosciencesExplicitException::test(
        fits( geode::GeographicCoordinateSystemInfo::
                  fitting_geographic_coordinate_systems( projected_extents ),
            "EPSG:27572" ),
        "[Test] Lambert zone II extent around Brest should fit EPSG:27572" );
    // Same system, around Madrid: south of its area of use, whose northing
    // starts at about 1 720 000
    const std::array spain_extents{ extent_around( 84800, 1509300, 1000 ) };
    geode::OpenGeodeGeosciencesExplicitException::test(
        !fits( geode::GeographicCoordinateSystemInfo::
                   fitting_geographic_coordinate_systems( spain_extents ),
            "EPSG:27572" ),
        "[Test] Lambert zone II extent around Madrid should not fit "
        "EPSG:27572" );
}

void test_fitting_crs_us_feet()
{
    // NAD83 / California zone 3 (ftUS): area of use from 5 823 000 to
    // 7 345 000 ftUS east, 1 724 000 to 2 457 000 ftUS north
    const std::array feet_extents{ extent_around( 6000000, 2100000, 1000 ) };
    geode::OpenGeodeGeosciencesExplicitException::test(
        fits( geode::GeographicCoordinateSystemInfo::
                  fitting_geographic_coordinate_systems( feet_extents ),
            "EPSG:2227" ),
        "[Test] US feet extent should fit EPSG:2227" );
    // 122W 37.5N in metres: fits the metre version of the zone (EPSG:26943)
    // but not EPSG:2227, whose area of use is in US feet
    const std::array metre_extents{ extent_around( 1867400, 612000, 1000 ) };
    const auto metre_infos = geode::GeographicCoordinateSystemInfo::
        fitting_geographic_coordinate_systems( metre_extents );
    geode::OpenGeodeGeosciencesExplicitException::test(
        fits( metre_infos, "EPSG:26943" ),
        "[Test] Metre extent should fit EPSG:26943" );
    geode::OpenGeodeGeosciencesExplicitException::test(
        !fits( metre_infos, "EPSG:2227" ),
        "[Test] Metre extent should not fit EPSG:2227" );
}

void test_fitting_crs_several_areas_of_use()
{
    // KKJ / Finland zone 3 (EPSG:2393) has two areas of use (its zone and
    // the whole of Finland), both containing this extent
    const std::array extents{ extent_around( 3500000, 7000000, 1000 ) };
    const auto infos = geode::GeographicCoordinateSystemInfo::
        fitting_geographic_coordinate_systems( extents );
    geode::OpenGeodeGeosciencesExplicitException::test(
        absl::c_count_if( infos,
            []( const auto& info ) {
                return info.authority_code() == "EPSG:2393";
            } )
            == 1,
        "[Test] A CRS with several areas of use should fit only once" );
}

void test_fitting_crs_other_planets()
{
    // Mars_2000_Equidistant_Cylindrical_sphere covers the whole of Mars
    const std::array extents{ extent_around( 500000, 4500000, 0.5 ) };
    geode::OpenGeodeGeosciencesExplicitException::test(
        !fits( geode::GeographicCoordinateSystemInfo::
                   fitting_geographic_coordinate_systems( extents ),
            "ESRI:103885" ),
        "[Test] A Mars CRS should never fit" );
}

int main()
{
    try
    {
        geode::OpenGeodeGeosciencesExplicitLibrary::initialize();
        geode::ProgressLoggerManager::register_client(
            std::make_unique< RecordingClient >() );
        test_bitsery();
        test_corrupted_info_size();
        test_crs();
        test_axis_order();
        test_invalid_codes();
        test_failed_point_conversion();
        test_failed_mesh_conversion_leaves_no_attribute();
        test_assign_validation();
        test_brep_conversion_atomicity();
        test_brep_conversion();
        test_section_conversion();
        test_wire_conversion< geode::Wire, geode::WireBuilder >( "Wire" );
        test_wire_conversion< geode::Well, geode::WellBuilder >( "Well" );
        test_wire_without_position_3d();
        test_wire_conversion_atomicity();
        test_mesh_clone_keeps_geographic_crs();
        test_info_from_authority_code();
        test_light_regular_grid_crs();
        test_fitting_crs_timing();
        test_fitting_crs_projected();
        test_fitting_crs_several_extents();
        test_fitting_crs_antimeridian();
        test_fitting_crs_compound();
        test_fitting_crs_geographic();
        test_fitting_crs_paris_meridian_in_grads();
        test_fitting_crs_us_feet();
        test_fitting_crs_several_areas_of_use();
        test_fitting_crs_other_planets();

        geode::Logger::info( "TEST SUCCESS" );
        return 0;
    }
    catch( ... )
    {
        return geode::geode_lippincott();
    }
}
