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

#include <geode/geosciences/explicit/geometry/geographic_coordinate_system_helper.hpp>

#include <absl/container/flat_hash_map.h>
#include <absl/strings/str_cat.h>

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/progress_logger.hpp>

#include <geode/geometry/coordinate_system.hpp>
#include <geode/geometry/vector.hpp>

#include <geode/mesh/builder/coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/coordinate_reference_system_managers_builder.hpp>
#include <geode/mesh/builder/edged_curve_builder.hpp>
#include <geode/mesh/builder/grid_coordinate_reference_system_manager_builder.hpp>
#include <geode/mesh/builder/point_set_builder.hpp>
#include <geode/mesh/builder/solid_mesh_builder.hpp>
#include <geode/mesh/builder/surface_mesh_builder.hpp>
#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/coordinate_reference_system_managers.hpp>
#include <geode/mesh/core/edged_curve.hpp>
#include <geode/mesh/core/grid_coordinate_reference_system_manager.hpp>
#include <geode/mesh/core/light_regular_grid.hpp>
#include <geode/mesh/core/point_set.hpp>
#include <geode/mesh/core/solid_mesh.hpp>
#include <geode/mesh/core/surface_mesh.hpp>

#include <geode/model/mixin/core/block.hpp>
#include <geode/model/mixin/core/corner.hpp>
#include <geode/model/mixin/core/line.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/builder/brep_builder.hpp>
#include <geode/model/representation/builder/section_builder.hpp>
#include <geode/model/representation/builder/wire_builder.hpp>
#include <geode/model/representation/core/brep.hpp>
#include <geode/model/representation/core/section.hpp>
#include <geode/model/representation/core/wire.hpp>

namespace
{
    template < geode::index_t dimension >
    using Coordinates = std::vector< geode::Point< dimension > >;

    /*
     * Transformations toward one CRS, created once per source CRS.
     */
    class TransformationCache
    {
    public:
        explicit TransformationCache(
            const geode::GeographicCoordinateSystemInfo& to )
            : to_( to )
        {
        }

        const geode::internal::GeographicCoordinateTransformation&
            transformation( const geode::GeographicCoordinateSystemInfo& from )
        {
            auto authority_code = from.authority_code();
            const auto it = transformations_.find( authority_code );
            if( it != transformations_.end() )
            {
                return it->second;
            }
            return transformations_
                .emplace( std::move( authority_code ),
                    geode::internal::GeographicCoordinateTransformation{
                        from, to_ } )
                .first->second;
        }

    private:
        const geode::GeographicCoordinateSystemInfo& to_;
        absl::flat_hash_map< std::string,
            geode::internal::GeographicCoordinateTransformation >
            transformations_;
    };

    /*
     * CRS access policy: the main CRS manager of the mesh, in the mesh
     * dimension. The main CRS of a mesh is always active.
     */
    template < typename Mesh >
    struct MainCRS
    {
        static constexpr auto dim = Mesh::dim;

        static const geode::CoordinateReferenceSystemManager< dim >& manager(
            const Mesh& mesh )
        {
            return mesh.main_coordinate_reference_system_manager();
        }

        static geode::CoordinateReferenceSystemManagerBuilder< dim >
            manager_builder( typename Mesh::Builder& builder )
        {
            return builder.main_coordinate_reference_system_manager_builder();
        }

        static bool has_active_crs( const Mesh& /*unused*/ )
        {
            return true;
        }
    };

    /*
     * CRS access policy: the 3D CRS manager of the mesh (e.g. the 3D position
     * of a Wire component mesh), which may have no active CRS.
     */
    template < typename Mesh >
    struct CRS3D
    {
        static constexpr geode::index_t dim{ 3 };

        static const geode::CoordinateReferenceSystemManager3D& manager(
            const Mesh& mesh )
        {
            return mesh.coordinate_reference_system_manager3D();
        }

        static geode::CoordinateReferenceSystemManagerBuilder3D manager_builder(
            typename Mesh::Builder& builder )
        {
            return builder.coordinate_reference_system_manager_builder3D();
        }

        static bool has_active_crs( const Mesh& mesh )
        {
            return !manager( mesh )
                        .active_coordinate_reference_system_name()
                        .empty();
        }
    };

    template < template < typename > class CRS, typename Mesh >
    bool has_active_crs( const Mesh& mesh )
    {
        return CRS< Mesh >::has_active_crs( mesh );
    }

    /*
     * Check that the mesh can be converted and return its coordinates in
     * the new CRS. Does not modify the mesh.
     */
    template < template < typename > class CRS, typename Mesh >
    Coordinates< CRS< Mesh >::dim > converted_coordinates( const Mesh& mesh,
        std::string_view crs_name,
        TransformationCache& transformations )
    {
        using GeoCRS =
            typename geode::GeographicCoordinateSystem< CRS< Mesh >::dim >;
        const auto& crs_manager = CRS< Mesh >::manager( mesh );
        geode::OpenGeodeGeosciencesExplicitException::check_exception(
            !crs_manager.coordinate_reference_system_exists( crs_name ),
            nullptr, geode::OpenGeodeException::TYPE::data,
            "[convert_components_coordinate_reference_system] New CRS name "
            "already exists" );
        if( mesh.nb_vertices() == 0 )
        {
            return {};
        }
        const auto* active_crs = dynamic_cast< const GeoCRS* >(
            &crs_manager.active_coordinate_reference_system() );
        geode::OpenGeodeGeosciencesExplicitException::check_exception(
            active_crs != nullptr, nullptr,
            geode::OpenGeodeException::TYPE::data,
            "[convert_components_coordinate_reference_system] Only "
            "GeographicCoordinateSystem conversion is supported" );
        return transformations.transformation( active_crs->info() )
            .transform( *active_crs );
    }

    template < template < typename > class CRS, typename Mesh >
    void apply_coordinate_reference_system( const Mesh& mesh,
        typename Mesh::Builder& builder,
        std::string_view crs_name,
        geode::GeographicCoordinateSystemInfo info,
        Coordinates< CRS< Mesh >::dim > coordinates )
    {
        auto crs = std::make_shared<
            geode::GeographicCoordinateSystem< CRS< Mesh >::dim > >(
            mesh.vertex_attribute_manager(), std::move( info ) );
        for( const auto p : geode::Indices{ coordinates } )
        {
            crs->set_point( p, std::move( coordinates[p] ) );
        }
        auto crs_builder = CRS< Mesh >::manager_builder( builder );
        crs_builder.register_coordinate_reference_system(
            crs_name, std::move( crs ) );
        crs_builder.set_active_coordinate_reference_system( crs_name );
    }

    template < typename Mesh >
    void convert_coordinate_reference_system( const Mesh& mesh,
        typename Mesh::Builder& builder,
        std::string_view crs_name,
        geode::GeographicCoordinateSystemInfo info )
    {
        TransformationCache transformations{ info };
        auto coordinates =
            converted_coordinates< MainCRS >( mesh, crs_name, transformations );
        apply_coordinate_reference_system< MainCRS >( mesh, builder, crs_name,
            std::move( info ), std::move( coordinates ) );
    }

    template < template < typename > class CRS,
        geode::index_t dimension,
        typename Range >
    std::vector< Coordinates< dimension > > components_converted_coordinates(
        Range range,
        geode::index_t nb_components,
        std::string_view crs_name,
        TransformationCache& transformations )
    {
        using Component = std::decay_t< decltype( *range.begin() ) >;
        geode::ProgressLogger logger{ geode::Logger::LEVEL::debug,
            absl::StrCat( "Converting ",
                Component::component_type_static().get(), " coordinates" ),
            nb_components };
        std::vector< Coordinates< dimension > > coordinates;
        for( const auto& component : range )
        {
            const auto& mesh = component.mesh();
            if( has_active_crs< CRS >( mesh ) )
            {
                coordinates.emplace_back( converted_coordinates< CRS >(
                    mesh, crs_name, transformations ) );
            }
            logger.increment();
        }
        return coordinates;
    }

    template < template < typename > class CRS,
        geode::index_t dimension,
        typename Range,
        typename GetMeshBuilder >
    void apply_components_coordinate_reference_system(
        const geode::GeographicCoordinateSystemInfo& info,
        std::string_view crs_name,
        Range range,
        GetMeshBuilder get_mesh_builder,
        std::vector< Coordinates< dimension > > coordinates )
    {
        geode::index_t count{ 0 };
        for( const auto& component : range )
        {
            const auto& mesh = component.mesh();
            if( !has_active_crs< CRS >( mesh ) )
            {
                continue;
            }
            auto builder = get_mesh_builder( component );
            apply_coordinate_reference_system< CRS >( mesh, *builder, crs_name,
                info, std::move( coordinates[count++] ) );
        }
    }

    /*
     * Check that the active CRS of the mesh can be assigned to the given
     * CRS name and return the attribute CRS. Does not modify the mesh.
     */
    template < template < typename > class CRS, typename Mesh >
    const geode::AttributeCoordinateReferenceSystem< CRS< Mesh >::dim >&
        attribute_crs_to_assign( const Mesh& mesh, std::string_view crs_name )
    {
        const auto& crs_manager = CRS< Mesh >::manager( mesh );
        const auto old_crs_name =
            crs_manager.active_coordinate_reference_system_name();
        const auto* attribute_crs =
            dynamic_cast< const geode::AttributeCoordinateReferenceSystem<
                CRS< Mesh >::dim >* >(
                &crs_manager.find_coordinate_reference_system( old_crs_name ) );
        geode::OpenGeodeGeosciencesExplicitException::check_exception(
            attribute_crs != nullptr, nullptr,
            geode::OpenGeodeException::TYPE::data,
            "[assign_geographic_coordinate_system_info] Active CRS ",
            old_crs_name, " is not based on an attribute" );
        geode::OpenGeodeGeosciencesExplicitException::check_exception(
            crs_name == old_crs_name
                || !crs_manager.coordinate_reference_system_exists( crs_name ),
            nullptr, geode::OpenGeodeException::TYPE::data,
            "[assign_geographic_coordinate_system_info] CRS named ", crs_name,
            " already exists" );
        return *attribute_crs;
    }

    template < template < typename > class CRS, typename Mesh >
    void convert_attribute_to_geographic_coordinate_reference_system(
        const Mesh& mesh,
        typename Mesh::Builder& builder,
        std::string_view crs_name,
        typename geode::GeographicCoordinateSystemInfo info )
    {
        constexpr auto dimension = CRS< Mesh >::dim;
        const auto& attribute_crs =
            attribute_crs_to_assign< CRS >( mesh, crs_name );
        const auto attribute_id = attribute_crs.attribute_id();
        const auto old_crs_name = geode::to_string( CRS< Mesh >::manager( mesh )
                .active_coordinate_reference_system_name() );
        auto& attribute_manager = mesh.vertex_attribute_manager();
        auto attribute =
            attribute_manager.template find_attribute< geode::VariableAttribute,
                geode::Point< dimension > >( attribute_id );
        geode::IdentifierBuilder attribute_identifier_builder{ *attribute };
        attribute_identifier_builder.set_name( info.name );
        auto crs =
            std::make_shared< geode::GeographicCoordinateSystem< dimension > >(
                attribute_manager, attribute_id, std::move( info ) );
        auto crs_builder = CRS< Mesh >::manager_builder( builder );
        if( crs_name == old_crs_name )
        {
            crs_builder.delete_coordinate_reference_system( old_crs_name );
            crs_builder.register_coordinate_reference_system(
                crs_name, std::move( crs ) );
        }
        else
        {
            crs_builder.register_coordinate_reference_system(
                crs_name, std::move( crs ) );
            crs_builder.delete_coordinate_reference_system( old_crs_name );
        }
        crs_builder.set_active_coordinate_reference_system( crs_name );
    }

    template < template < typename > class CRS, typename Range >
    void check_components_attribute_to_geographic_coordinate_reference_system(
        Range range, std::string_view crs_name )
    {
        for( const auto& component : range )
        {
            const auto& mesh = component.mesh();
            if( has_active_crs< CRS >( mesh ) )
            {
                static_cast< void >(
                    attribute_crs_to_assign< CRS >( mesh, crs_name ) );
            }
        }
    }

    template < template < typename > class CRS,
        typename Range,
        typename GetMeshBuilder >
    void convert_components_attribute_to_geographic_coordinate_reference_system(
        const geode::GeographicCoordinateSystemInfo& info,
        std::string_view crs_name,
        Range range,
        GetMeshBuilder get_mesh_builder )
    {
        for( const auto& component : range )
        {
            const auto& mesh = component.mesh();
            if( !has_active_crs< CRS >( mesh ) )
            {
                continue;
            }
            auto builder = get_mesh_builder( component );
            convert_attribute_to_geographic_coordinate_reference_system< CRS >(
                mesh, *builder, crs_name, info );
        }
    }

    template < typename Range >
    bool has_component_with_active_crs3D( Range range )
    {
        for( const auto& component : range )
        {
            if( has_active_crs< CRS3D >( component.mesh() ) )
            {
                return true;
            }
        }
        return false;
    }

    void check_wire_has_active_crs3D(
        const geode::Wire& wire, std::string_view function )
    {
        geode::OpenGeodeGeosciencesExplicitException::check_exception(
            has_component_with_active_crs3D( wire.corners() )
                || has_component_with_active_crs3D( wire.lines() ),
            nullptr, geode::OpenGeodeException::TYPE::data, "[", function,
            "] No Corner or Line of the Wire has an active 3D CRS" );
    }
} // namespace

namespace geode
{
    template < index_t dimension >
    void assign_edged_curve_geographic_coordinate_system_info(
        const EdgedCurve< dimension >& mesh,
        EdgedCurveBuilder< dimension >& builder,
        std::string_view crs_name,
        GeographicCoordinateSystemInfo info )
    {
        convert_attribute_to_geographic_coordinate_reference_system< MainCRS >(
            mesh, builder, crs_name, std::move( info ) );
    }

    template < index_t dimension >
    void assign_point_set_geographic_coordinate_system_info(
        const PointSet< dimension >& mesh,
        PointSetBuilder< dimension >& builder,
        std::string_view crs_name,
        GeographicCoordinateSystemInfo info )
    {
        convert_attribute_to_geographic_coordinate_reference_system< MainCRS >(
            mesh, builder, crs_name, std::move( info ) );
    }

    template < index_t dimension >
    void assign_solid_mesh_geographic_coordinate_system_info(
        const SolidMesh< dimension >& mesh,
        SolidMeshBuilder< dimension >& builder,
        std::string_view crs_name,
        GeographicCoordinateSystemInfo info )
    {
        convert_attribute_to_geographic_coordinate_reference_system< MainCRS >(
            mesh, builder, crs_name, std::move( info ) );
    }

    template < index_t dimension >
    void assign_surface_mesh_geographic_coordinate_system_info(
        const SurfaceMesh< dimension >& mesh,
        SurfaceMeshBuilder< dimension >& builder,
        std::string_view crs_name,
        GeographicCoordinateSystemInfo info )
    {
        convert_attribute_to_geographic_coordinate_reference_system< MainCRS >(
            mesh, builder, crs_name, std::move( info ) );
    }

    void assign_brep_geographic_coordinate_system_info( const BRep& brep,
        BRepBuilder& builder,
        std::string_view crs_name,
        const GeographicCoordinateSystemInfo& info )
    {
        check_components_attribute_to_geographic_coordinate_reference_system<
            MainCRS >( brep.corners(), crs_name );
        check_components_attribute_to_geographic_coordinate_reference_system<
            MainCRS >( brep.lines(), crs_name );
        check_components_attribute_to_geographic_coordinate_reference_system<
            MainCRS >( brep.surfaces(), crs_name );
        check_components_attribute_to_geographic_coordinate_reference_system<
            MainCRS >( brep.blocks(), crs_name );
        convert_components_attribute_to_geographic_coordinate_reference_system<
            MainCRS >( info, crs_name, brep.corners(),
            [&builder]( const Corner3D& corner ) {
                return builder.corner_mesh_builder( corner );
            } );
        convert_components_attribute_to_geographic_coordinate_reference_system<
            MainCRS >(
            info, crs_name, brep.lines(), [&builder]( const Line3D& line ) {
                return builder.line_mesh_builder( line );
            } );
        convert_components_attribute_to_geographic_coordinate_reference_system<
            MainCRS >( info, crs_name, brep.surfaces(),
            [&builder]( const Surface3D& surface ) {
                return builder.surface_mesh_builder( surface );
            } );
        convert_components_attribute_to_geographic_coordinate_reference_system<
            MainCRS >(
            info, crs_name, brep.blocks(), [&builder]( const Block3D& block ) {
                return builder.block_mesh_builder( block );
            } );
    }

    void assign_section_geographic_coordinate_system_info(
        const Section& section,
        SectionBuilder& builder,
        std::string_view crs_name,
        const GeographicCoordinateSystemInfo& info )
    {
        check_components_attribute_to_geographic_coordinate_reference_system<
            MainCRS >( section.corners(), crs_name );
        check_components_attribute_to_geographic_coordinate_reference_system<
            MainCRS >( section.lines(), crs_name );
        check_components_attribute_to_geographic_coordinate_reference_system<
            MainCRS >( section.surfaces(), crs_name );
        convert_components_attribute_to_geographic_coordinate_reference_system<
            MainCRS >( info, crs_name, section.corners(),
            [&builder]( const Corner2D& corner ) {
                return builder.corner_mesh_builder( corner );
            } );
        convert_components_attribute_to_geographic_coordinate_reference_system<
            MainCRS >(
            info, crs_name, section.lines(), [&builder]( const Line2D& line ) {
                return builder.line_mesh_builder( line );
            } );
        convert_components_attribute_to_geographic_coordinate_reference_system<
            MainCRS >( info, crs_name, section.surfaces(),
            [&builder]( const Surface2D& surface ) {
                return builder.surface_mesh_builder( surface );
            } );
    }

    void assign_wire_geographic_coordinate_system_info( const Wire& wire,
        WireBuilder& builder,
        std::string_view crs_name,
        const GeographicCoordinateSystemInfo& info )
    {
        check_wire_has_active_crs3D(
            wire, "assign_wire_geographic_coordinate_system_info" );
        check_components_attribute_to_geographic_coordinate_reference_system<
            CRS3D >( wire.corners(), crs_name );
        check_components_attribute_to_geographic_coordinate_reference_system<
            CRS3D >( wire.lines(), crs_name );
        convert_components_attribute_to_geographic_coordinate_reference_system<
            CRS3D >( info, crs_name, wire.corners(),
            [&builder]( const Corner1D& corner ) {
                return builder.corner_mesh_builder( corner );
            } );
        convert_components_attribute_to_geographic_coordinate_reference_system<
            CRS3D >(
            info, crs_name, wire.lines(), [&builder]( const Line1D& line ) {
                return builder.line_mesh_builder( line );
            } );
    }

    template < index_t dimension >
    void convert_edged_curve_coordinate_reference_system(
        const EdgedCurve< dimension >& mesh,
        EdgedCurveBuilder< dimension >& builder,
        std::string_view crs_name,
        GeographicCoordinateSystemInfo info )
    {
        convert_coordinate_reference_system(
            mesh, builder, crs_name, std::move( info ) );
    }

    template < index_t dimension >
    void convert_point_set_coordinate_reference_system(
        const PointSet< dimension >& mesh,
        PointSetBuilder< dimension >& builder,
        std::string_view crs_name,
        GeographicCoordinateSystemInfo info )
    {
        convert_coordinate_reference_system(
            mesh, builder, crs_name, std::move( info ) );
    }

    template < index_t dimension >
    void convert_solid_mesh_coordinate_reference_system(
        const SolidMesh< dimension >& mesh,
        SolidMeshBuilder< dimension >& builder,
        std::string_view crs_name,
        GeographicCoordinateSystemInfo info )
    {
        convert_coordinate_reference_system(
            mesh, builder, crs_name, std::move( info ) );
    }

    template < index_t dimension >
    void convert_surface_mesh_coordinate_reference_system(
        const SurfaceMesh< dimension >& mesh,
        SurfaceMeshBuilder< dimension >& builder,
        std::string_view crs_name,
        GeographicCoordinateSystemInfo info )
    {
        convert_coordinate_reference_system(
            mesh, builder, crs_name, std::move( info ) );
    }

    void convert_brep_coordinate_reference_system( const BRep& brep,
        BRepBuilder& builder,
        std::string_view crs_name,
        const GeographicCoordinateSystemInfo& info )
    {
        // One step per component type. Applying the coordinates is not a
        // step: the last cancellation point must precede any model change.
        ProgressLogger progress{ ProgressLogger::root, Logger::LEVEL::info,
            "Converting model coordinates", 4 };
        TransformationCache transformations{ info };
        auto corners = components_converted_coordinates< MainCRS, 3 >(
            brep.corners(), brep.nb_corners(), crs_name, transformations );
        progress.increment();
        auto lines = components_converted_coordinates< MainCRS, 3 >(
            brep.lines(), brep.nb_lines(), crs_name, transformations );
        progress.increment();
        auto surfaces = components_converted_coordinates< MainCRS, 3 >(
            brep.surfaces(), brep.nb_surfaces(), crs_name, transformations );
        progress.increment();
        auto blocks = components_converted_coordinates< MainCRS, 3 >(
            brep.blocks(), brep.nb_blocks(), crs_name, transformations );
        progress.increment();
        apply_components_coordinate_reference_system< MainCRS, 3 >(
            info, crs_name, brep.corners(),
            [&builder]( const Corner3D& corner ) {
                return builder.corner_mesh_builder( corner );
            },
            std::move( corners ) );
        apply_components_coordinate_reference_system< MainCRS, 3 >(
            info, crs_name, brep.lines(),
            [&builder]( const Line3D& line ) {
                return builder.line_mesh_builder( line );
            },
            std::move( lines ) );
        apply_components_coordinate_reference_system< MainCRS, 3 >(
            info, crs_name, brep.surfaces(),
            [&builder]( const Surface3D& surface ) {
                return builder.surface_mesh_builder( surface );
            },
            std::move( surfaces ) );
        apply_components_coordinate_reference_system< MainCRS, 3 >(
            info, crs_name, brep.blocks(),
            [&builder]( const Block3D& block ) {
                return builder.block_mesh_builder( block );
            },
            std::move( blocks ) );
    }

    void convert_section_coordinate_reference_system( const Section& section,
        SectionBuilder& builder,
        std::string_view crs_name,
        const GeographicCoordinateSystemInfo& info )
    {
        // One step per component type. Applying the coordinates is not a
        // step: the last cancellation point must precede any model change.
        ProgressLogger progress{ ProgressLogger::root, Logger::LEVEL::info,
            "Converting model coordinates", 3 };
        TransformationCache transformations{ info };
        auto corners =
            components_converted_coordinates< MainCRS, 2 >( section.corners(),
                section.nb_corners(), crs_name, transformations );
        progress.increment();
        auto lines = components_converted_coordinates< MainCRS, 2 >(
            section.lines(), section.nb_lines(), crs_name, transformations );
        progress.increment();
        auto surfaces =
            components_converted_coordinates< MainCRS, 2 >( section.surfaces(),
                section.nb_surfaces(), crs_name, transformations );
        progress.increment();
        apply_components_coordinate_reference_system< MainCRS, 2 >(
            info, crs_name, section.corners(),
            [&builder]( const Corner2D& corner ) {
                return builder.corner_mesh_builder( corner );
            },
            std::move( corners ) );
        apply_components_coordinate_reference_system< MainCRS, 2 >(
            info, crs_name, section.lines(),
            [&builder]( const Line2D& line ) {
                return builder.line_mesh_builder( line );
            },
            std::move( lines ) );
        apply_components_coordinate_reference_system< MainCRS, 2 >(
            info, crs_name, section.surfaces(),
            [&builder]( const Surface2D& surface ) {
                return builder.surface_mesh_builder( surface );
            },
            std::move( surfaces ) );
    }

    void convert_wire_coordinate_reference_system( const Wire& wire,
        WireBuilder& builder,
        std::string_view crs_name,
        const GeographicCoordinateSystemInfo& info )
    {
        check_wire_has_active_crs3D(
            wire, "convert_wire_coordinate_reference_system" );
        // One step per component type. Applying the coordinates is not a
        // step: the last cancellation point must precede any model change.
        ProgressLogger progress{ ProgressLogger::root, Logger::LEVEL::info,
            "Converting model coordinates", 2 };
        TransformationCache transformations{ info };
        auto corners = components_converted_coordinates< CRS3D, 3 >(
            wire.corners(), wire.nb_corners(), crs_name, transformations );
        progress.increment();
        auto lines = components_converted_coordinates< CRS3D, 3 >(
            wire.lines(), wire.nb_lines(), crs_name, transformations );
        progress.increment();
        apply_components_coordinate_reference_system< CRS3D, 3 >(
            info, crs_name, wire.corners(),
            [&builder]( const Corner1D& corner ) {
                return builder.corner_mesh_builder( corner );
            },
            std::move( corners ) );
        apply_components_coordinate_reference_system< CRS3D, 3 >(
            info, crs_name, wire.lines(),
            [&builder]( const Line1D& line ) {
                return builder.line_mesh_builder( line );
            },
            std::move( lines ) );
    }

    template void opengeode_geosciences_explicit_api
        assign_edged_curve_geographic_coordinate_system_info(
            const EdgedCurve< 2 >&,
            EdgedCurveBuilder< 2 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );
    template void opengeode_geosciences_explicit_api
        assign_point_set_geographic_coordinate_system_info(
            const PointSet< 2 >&,
            PointSetBuilder< 2 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );
    template void opengeode_geosciences_explicit_api
        assign_surface_mesh_geographic_coordinate_system_info(
            const SurfaceMesh< 2 >&,
            SurfaceMeshBuilder< 2 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );
    template void opengeode_geosciences_explicit_api
        convert_edged_curve_coordinate_reference_system( const EdgedCurve< 2 >&,
            EdgedCurveBuilder< 2 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );
    template void opengeode_geosciences_explicit_api
        convert_point_set_coordinate_reference_system( const PointSet< 2 >&,
            PointSetBuilder< 2 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );
    template void opengeode_geosciences_explicit_api
        convert_surface_mesh_coordinate_reference_system(
            const SurfaceMesh< 2 >&,
            SurfaceMeshBuilder< 2 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );

    template void opengeode_geosciences_explicit_api
        assign_edged_curve_geographic_coordinate_system_info(
            const EdgedCurve< 3 >&,
            EdgedCurveBuilder< 3 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );
    template void opengeode_geosciences_explicit_api
        assign_point_set_geographic_coordinate_system_info(
            const PointSet< 3 >&,
            PointSetBuilder< 3 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );
    template void opengeode_geosciences_explicit_api
        assign_solid_mesh_geographic_coordinate_system_info(
            const SolidMesh< 3 >&,
            SolidMeshBuilder< 3 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );
    template void opengeode_geosciences_explicit_api
        assign_surface_mesh_geographic_coordinate_system_info(
            const SurfaceMesh< 3 >&,
            SurfaceMeshBuilder< 3 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );
    template void opengeode_geosciences_explicit_api
        convert_edged_curve_coordinate_reference_system( const EdgedCurve< 3 >&,
            EdgedCurveBuilder< 3 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );
    template void opengeode_geosciences_explicit_api
        convert_point_set_coordinate_reference_system( const PointSet< 3 >&,
            PointSetBuilder< 3 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );
    template void opengeode_geosciences_explicit_api
        convert_solid_mesh_coordinate_reference_system( const SolidMesh< 3 >&,
            SolidMeshBuilder< 3 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );
    template void opengeode_geosciences_explicit_api
        convert_surface_mesh_coordinate_reference_system(
            const SurfaceMesh< 3 >&,
            SurfaceMeshBuilder< 3 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );

    template < index_t dimension >
    void assign_light_regular_grid_geographic_coordinate_system_info(
        LightRegularGrid< dimension >& grid,
        std::string_view crs_name,
        GeographicCoordinateSystemInfo info )
    {
        const auto& crs_manager =
            grid.grid_coordinate_reference_system_manager();
        const auto old_crs_name =
            to_string( crs_manager.active_coordinate_reference_system_name() );
        OpenGeodeGeosciencesExplicitException::check_exception(
            crs_name == old_crs_name
                || !crs_manager.coordinate_reference_system_exists( crs_name ),
            nullptr, OpenGeodeException::TYPE::data,
            "[assign_light_regular_grid_geographic_coordinate_system_info] "
            "CRS named ",
            crs_name, " already exists" );
        auto crs =
            std::make_shared< GeographicGridCoordinateSystem< dimension > >(
                grid.grid_coordinate_system(), std::move( info ) );
        GridCoordinateReferenceSystemManagerBuilder< dimension > crs_builder{
            grid
        };
        crs_builder.delete_coordinate_reference_system( old_crs_name );
        crs_builder.register_coordinate_reference_system(
            crs_name, std::move( crs ) );
        crs_builder.set_active_coordinate_reference_system( crs_name );
    }

    template < index_t dimension >
    void convert_light_regular_grid_coordinate_reference_system(
        LightRegularGrid< dimension >& grid,
        std::string_view crs_name,
        GeographicCoordinateSystemInfo info )
    {
        const auto& crs_manager =
            grid.grid_coordinate_reference_system_manager();
        OpenGeodeGeosciencesExplicitException::check_exception(
            !crs_manager.coordinate_reference_system_exists( crs_name ),
            nullptr, OpenGeodeException::TYPE::data,
            "[convert_light_regular_grid_coordinate_reference_system] New CRS "
            "name already exists" );
        const auto* active_crs =
            dynamic_cast< const GeographicGridCoordinateSystem< dimension >* >(
                &crs_manager.active_coordinate_reference_system() );
        OpenGeodeGeosciencesExplicitException::check_exception(
            active_crs != nullptr, nullptr, OpenGeodeException::TYPE::data,
            "[convert_light_regular_grid_coordinate_reference_system] Only "
            "GeographicGridCoordinateSystem conversion is supported" );
        const auto& coordinate_system = grid.grid_coordinate_system();
        std::array< Point< dimension >, dimension + 1 > points;
        points[0] = coordinate_system.origin();
        for( const auto d : LRange{ dimension } )
        {
            points[d + 1] = coordinate_system.origin()
                            + coordinate_system.direction( d )
                                  * grid.nb_cells_in_direction( d );
        }
        const internal::GeographicCoordinateTransformation transformation{
            active_crs->info(), info
        };
        const auto converted = transformation.transform(
            absl::Span< const Point< dimension > >{ points } );
        std::array< Vector< dimension >, dimension > directions;
        for( const auto d : LRange{ dimension } )
        {
            directions[d] =
                Vector< dimension >{ converted[0], converted[d + 1] }
                / grid.nb_cells_in_direction( d );
        }
        GridCoordinateReferenceSystemManagerBuilder< dimension > crs_builder{
            grid
        };
        crs_builder.register_coordinate_reference_system( crs_name,
            std::make_shared< GeographicGridCoordinateSystem< dimension > >(
                CoordinateSystem< dimension >{ directions, converted[0] },
                std::move( info ) ) );
        crs_builder.set_active_coordinate_reference_system( crs_name );
    }

    template void opengeode_geosciences_explicit_api
        assign_light_regular_grid_geographic_coordinate_system_info(
            LightRegularGrid< 2 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );
    template void opengeode_geosciences_explicit_api
        assign_light_regular_grid_geographic_coordinate_system_info(
            LightRegularGrid< 3 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );
    template void opengeode_geosciences_explicit_api
        convert_light_regular_grid_coordinate_reference_system(
            LightRegularGrid< 2 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );
    template void opengeode_geosciences_explicit_api
        convert_light_regular_grid_coordinate_reference_system(
            LightRegularGrid< 3 >&,
            std::string_view,
            GeographicCoordinateSystemInfo );
} // namespace geode
