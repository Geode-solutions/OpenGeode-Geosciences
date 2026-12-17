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

#include <geode/geosciences/explicit/geometry/internal/geographic_coordinate_system_bounds.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <absl/algorithm/container.h>
#include <absl/container/flat_hash_map.h>
#include <absl/container/inlined_vector.h>

#include <proj.h>

#include <geode/basic/logger.hpp>
#include <geode/basic/range.hpp>

#include <geode/geometry/point.hpp>

namespace
{
    constexpr double DEGREES_PER_RADIAN = 180. / M_PI;
    constexpr geode::index_t GRID_SIZE = 11;
    constexpr int DENSIFY_POINTS = 21;

    struct ContextDeleter
    {
        void operator()( PJ_CONTEXT* context ) const
        {
            proj_context_destroy( context );
        }
    };
    using ProjContext = std::unique_ptr< PJ_CONTEXT, ContextDeleter >;

    struct ObjectDeleter
    {
        void operator()( PJ* object ) const
        {
            proj_destroy( object );
        }
    };
    using ProjObject = std::unique_ptr< PJ, ObjectDeleter >;

    struct InfoListDeleter
    {
        void operator()( PROJ_CRS_INFO** list ) const
        {
            proj_crs_info_list_destroy( list );
        }
    };
    using ProjInfoList = std::unique_ptr< PROJ_CRS_INFO*, InfoListDeleter >;

    struct ParametersDeleter
    {
        void operator()( PROJ_CRS_LIST_PARAMETERS* parameters ) const
        {
            proj_get_crs_list_parameters_destroy( parameters );
        }
    };

    /// Longitude and latitude range, in the unit of the frame it is
    /// expressed in
    struct Range2D
    {
        double west;
        double south;
        double east;
        double north;
    };
    using Ranges = absl::InlinedVector< Range2D, 2 >;

    /// Angular unit and prime meridian of a geodetic CRS, in degrees
    struct AngularFrame
    {
        double unit{ 1 };
        double prime_meridian{ 0 };
    };

    double area_size( const Ranges& ranges )
    {
        double size{ 0 };
        for( const auto& range : ranges )
        {
            size += ( std::sin( range.north / DEGREES_PER_RADIAN )
                        - std::sin( range.south / DEGREES_PER_RADIAN ) )
                    * ( range.east - range.west );
        }
        return size;
    }

    std::optional< AngularFrame > angular_frame(
        PJ_CONTEXT* context, const PJ* geodetic_crs )
    {
        const ProjObject coordinate_system{ proj_crs_get_coordinate_system(
            context, geodetic_crs ) };
        const ProjObject prime_meridian{ proj_get_prime_meridian(
            context, geodetic_crs ) };
        if( !coordinate_system || !prime_meridian )
        {
            return std::nullopt;
        }
        double unit_to_radian{ 0 };
        double prime_meridian_longitude{ 0 };
        double prime_meridian_unit_to_radian{ 0 };
        if( proj_cs_get_axis_info( context, coordinate_system.get(), 0, nullptr,
                nullptr, nullptr, &unit_to_radian, nullptr, nullptr, nullptr )
                == 0
            || proj_prime_meridian_get_parameters( context,
                   prime_meridian.get(), &prime_meridian_longitude,
                   &prime_meridian_unit_to_radian, nullptr )
                   == 0
            || unit_to_radian <= 0 )
        {
            return std::nullopt;
        }
        return AngularFrame{ unit_to_radian * DEGREES_PER_RADIAN,
            prime_meridian_longitude * prime_meridian_unit_to_radian
                * DEGREES_PER_RADIAN };
    }

    /// Longitude in degrees wrapped into [-180, 180)
    double wrap_longitude( double longitude )
    {
        return longitude - 360. * std::floor( ( longitude + 180. ) / 360. );
    }

    /// Area of use expressed in the frame: longitudes from its prime
    /// meridian, in its unit, split at the antimeridian of the frame
    Ranges area_of_use( const PROJ_CRS_INFO& info, const AngularFrame& frame )
    {
        auto width = info.east_lon_degree - info.west_lon_degree;
        if( width < 0 )
        {
            width += 360.;
        }
        const auto west =
            wrap_longitude( info.west_lon_degree - frame.prime_meridian );
        const auto east = west + width;
        const auto south = info.south_lat_degree / frame.unit;
        const auto north = info.north_lat_degree / frame.unit;
        if( east > 180. )
        {
            return { { west / frame.unit, south, 180. / frame.unit, north },
                { -180. / frame.unit, south, ( east - 360. ) / frame.unit,
                    north } };
        }
        return { { west / frame.unit, south, east / frame.unit, north } };
    }

    void add_point( std::optional< geode::BoundingBox2D >& box,
        const geode::Point2D& point )
    {
        if( box )
        {
            box->add_point( point );
        }
        else
        {
            box.emplace( point, point );
        }
    }

    void add_boundary_box( std::optional< geode::BoundingBox2D >& box,
        PJ_CONTEXT* context,
        PJ* conversion,
        const Range2D& range )
    {
        std::array< double, 4 > bounds{};
        if( proj_trans_bounds( context, conversion, PJ_FWD, range.west,
                range.south, range.east, range.north, &bounds[0], &bounds[1],
                &bounds[2], &bounds[3], DENSIFY_POINTS )
                == 0
            || !absl::c_all_of( bounds, []( double value ) {
                   return std::isfinite( value );
               } ) )
        {
            proj_errno_reset( conversion );
            return;
        }
        add_point( box, geode::Point2D{ { bounds[0], bounds[1] } } );
        add_point( box, geode::Point2D{ { bounds[2], bounds[3] } } );
    }

    void add_grid_box( std::optional< geode::BoundingBox2D >& box,
        PJ* conversion,
        const Range2D& range )
    {
        std::array< double, GRID_SIZE * GRID_SIZE > x_values{};
        std::array< double, GRID_SIZE * GRID_SIZE > y_values{};
        const auto last = static_cast< double >( GRID_SIZE - 1 );
        for( const auto column : geode::Range{ GRID_SIZE } )
        {
            for( const auto row : geode::Range{ GRID_SIZE } )
            {
                const auto point_id = column * GRID_SIZE + row;
                x_values[point_id] =
                    range.west + ( range.east - range.west ) * column / last;
                y_values[point_id] =
                    range.south + ( range.north - range.south ) * row / last;
            }
        }
        proj_trans_generic( conversion, PJ_FWD, x_values.data(),
            sizeof( double ), x_values.size(), y_values.data(),
            sizeof( double ), y_values.size(), nullptr, 0, 0, nullptr, 0, 0 );
        proj_errno_reset( conversion );
        for( const auto point_id : geode::Indices{ x_values } )
        {
            if( std::isfinite( x_values[point_id] )
                && std::isfinite( y_values[point_id] ) )
            {
                add_point( box, geode::Point2D{ { x_values[point_id],
                                    y_values[point_id] } } );
            }
        }
    }

    /// Box of the boundary of the range, densified by PROJ, enlarged by a
    /// grid of the range: the image of the interior can stick out of the
    /// image of the boundary (e.g. world azimuthal projections, ESRI:54032)
    std::optional< geode::BoundingBox2D > projected_box(
        PJ_CONTEXT* context, PJ* conversion, const Range2D& range )
    {
        std::optional< geode::BoundingBox2D > box;
        add_boundary_box( box, context, conversion, range );
        add_grid_box( box, conversion, range );
        return box;
    }

    std::vector< geode::BoundingBox2D > projected_boxes(
        PJ_CONTEXT* context, const PJ* crs, const PROJ_CRS_INFO& info )
    {
        const ProjObject geodetic_crs{ proj_crs_get_geodetic_crs(
            context, crs ) };
        const ProjObject operation{ proj_crs_get_coordoperation(
            context, crs ) };
        if( !geodetic_crs || !operation )
        {
            return {};
        }
        const ProjObject conversion{ proj_normalize_for_visualization(
            context, operation.get() ) };
        const auto frame = angular_frame( context, geodetic_crs.get() );
        if( !conversion || !frame )
        {
            return {};
        }
        std::vector< geode::BoundingBox2D > boxes;
        for( const auto& range : area_of_use( info, *frame ) )
        {
            if( auto box = projected_box( context, conversion.get(), range ) )
            {
                boxes.emplace_back( std::move( box ).value() );
            }
        }
        return boxes;
    }

    std::vector< geode::BoundingBox2D > geographic_boxes(
        PJ_CONTEXT* context, const PJ* crs, const PROJ_CRS_INFO& info )
    {
        const auto frame = angular_frame( context, crs );
        if( !frame )
        {
            return {};
        }
        std::vector< geode::BoundingBox2D > boxes;
        for( const auto& range : area_of_use( info, *frame ) )
        {
            boxes.emplace_back( geode::Point2D{ { range.west, range.south } },
                geode::Point2D{ { range.east, range.north } } );
        }
        return boxes;
    }

    ProjObject horizontal_crs( PJ_CONTEXT* context, ProjObject crs )
    {
        if( proj_get_type( crs.get() ) == PJ_TYPE_COMPOUND_CRS )
        {
            return ProjObject{ proj_crs_get_sub_crs( context, crs.get(), 0 ) };
        }
        return crs;
    }

    std::vector< geode::BoundingBox2D > boxes(
        PJ_CONTEXT* context, const PROJ_CRS_INFO& info )
    {
        const auto crs = horizontal_crs( context,
            ProjObject{ proj_create_from_database( context, info.auth_name,
                info.code, PJ_CATEGORY_CRS, 0, nullptr ) } );
        if( !crs )
        {
            return {};
        }
        switch( proj_get_type( crs.get() ) )
        {
            case PJ_TYPE_PROJECTED_CRS:
                return projected_boxes( context, crs.get(), info );
            case PJ_TYPE_GEOGRAPHIC_2D_CRS:
            case PJ_TYPE_GEOGRAPHIC_3D_CRS:
                return geographic_boxes( context, crs.get(), info );
            default:
                return {};
        }
    }

    /// Deprecated and non-Earth systems are filtered by the PROJ query.
    /// The IAU_2015 authority also defines Earth systems (e.g.
    /// IAU_2015:39901): planetary-science variants left out as well
    bool is_candidate( const PROJ_CRS_INFO& info )
    {
        return info.bbox_valid != 0
               && std::string_view{ info.auth_name } != "IAU_2015";
    }

    /// PROJ lists a coordinate system once per area of use: gather them
    void add_bounds(
        std::vector< geode::internal::GeographicCoordinateSystemBounds >&
            bounds,
        absl::flat_hash_map< std::string, geode::index_t >& bounds_ids,
        geode::internal::GeographicCoordinateSystemBounds crs_bounds )
    {
        const auto [it, inserted] = bounds_ids.try_emplace(
            crs_bounds.info.authority_code(), bounds.size() );
        if( inserted )
        {
            bounds.push_back( std::move( crs_bounds ) );
            return;
        }
        auto& existing = bounds[it->second];
        existing.area_size =
            std::max( existing.area_size, crs_bounds.area_size );
        existing.boxes.insert( existing.boxes.end(),
            std::make_move_iterator( crs_bounds.boxes.begin() ),
            std::make_move_iterator( crs_bounds.boxes.end() ) );
    }

    std::vector< geode::internal::GeographicCoordinateSystemBounds >
        compute_bounds()
    {
        const ProjContext context{ proj_context_create() };
        proj_log_level( context.get(), PJ_LOG_NONE );
        const std::unique_ptr< PROJ_CRS_LIST_PARAMETERS, ParametersDeleter >
            parameters{ proj_get_crs_list_parameters_create() };
        static constexpr std::array< PJ_TYPE, 4 > TYPES{ PJ_TYPE_PROJECTED_CRS,
            PJ_TYPE_GEOGRAPHIC_2D_CRS, PJ_TYPE_GEOGRAPHIC_3D_CRS,
            PJ_TYPE_COMPOUND_CRS };
        parameters->types = TYPES.data();
        parameters->typesCount = TYPES.size();
        // Deprecated coordinate systems are left out on purpose: they remain
        // in GeographicCoordinateSystemInfo::geographic_coordinate_systems()
        parameters->allow_deprecated = FALSE;
        // Coordinate systems of other planets never fit. PROJ only reads
        // this string during the query; the parameters destroy function
        // does not free it
        parameters->celestial_body_name = "Earth";
        int nb_infos{ 0 };
        const ProjInfoList infos{ proj_get_crs_info_list_from_database(
            context.get(), nullptr, parameters.get(), &nb_infos ) };
        if( !infos || nb_infos == 0 )
        {
            geode::Logger::warning( "[geographic_coordinate_system_bounds] "
                                    "No coordinate system read from the PROJ "
                                    "database: no coordinate system will fit "
                                    "any extent" );
            return {};
        }
        std::vector< geode::internal::GeographicCoordinateSystemBounds > bounds;
        absl::flat_hash_map< std::string, geode::index_t > bounds_ids;
        geode::index_t nb_skipped{ 0 };
        for( const auto info_id : geode::Range{ nb_infos } )
        {
            const auto& info = *infos.get()[info_id];
            if( !is_candidate( info ) )
            {
                continue;
            }
            auto crs_boxes = boxes( context.get(), info );
            if( crs_boxes.empty() )
            {
                nb_skipped++;
                continue;
            }
            add_bounds( bounds, bounds_ids,
                { { info.auth_name, info.code, info.name },
                    area_size( area_of_use( info, AngularFrame{} ) ),
                    std::move( crs_boxes ) } );
        }
        absl::c_sort( bounds, []( const auto& lhs, const auto& rhs ) {
            return std::make_pair( lhs.area_size, lhs.info.authority_code() )
                   < std::make_pair( rhs.area_size, rhs.info.authority_code() );
        } );
        geode::Logger::debug( "[geographic_coordinate_system_bounds] ",
            bounds.size(), " coordinate systems bounded, ", nb_skipped,
            " without bounds" );
        return bounds;
    }
} // namespace

namespace geode
{
    namespace internal
    {
        const std::vector< GeographicCoordinateSystemBounds >&
            geographic_coordinate_system_bounds()
        {
            static const auto bounds = compute_bounds();
            return bounds;
        }
    } // namespace internal
} // namespace geode
