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

#pragma once

#include "../../docstrings.hpp"
#include <geode/bindings/python/doc.hpp>

#include <geode/basic/attribute_manager.hpp>

#include <geode/geometry/bounding_box.hpp>
#include <geode/geometry/coordinate_system.hpp>

#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>

#include <geode/geosciences/explicit/geometry/geographic_coordinate_system.hpp>

#define PYTHON_CRS( dimension )                                                \
    const auto name##dimension =                                               \
        "GeographicCoordinateSystem" + std::to_string( dimension ) + "D";      \
    pybind11::class_< GeographicCoordinateSystem##dimension##D,                \
        CoordinateReferenceSystem##dimension##D >(                             \
        module, name##dimension.c_str(), DOC( GeographicCoordinateSystem ) )   \
        .def( pybind11::init< AttributeManager&,                               \
                  GeographicCoordinateSystemInfo >(),                          \
            pybind11::arg( "manager" ), pybind11::arg( "info" ),               \
            pybind11::keep_alive< 1, 2 >(),                                    \
            DOC( GeographicCoordinateSystem,                                   \
                GeographicCoordinateSystem ) ", which is kept alive by the "   \
                                             "system" )                        \
        .def_static( "type_name_static",                                       \
            &GeographicCoordinateSystem##dimension##D::type_name_static,       \
            DOC( GeographicCoordinateSystem, type_name_static ) )              \
        .def( "info", &GeographicCoordinateSystem##dimension##D::info,         \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( GeographicCoordinateSystem, info ) )                          \
        .def_static(                                                           \
            "geographic_coordinate_systems",                                   \
            [] {                                                               \
                return GeographicCoordinateSystemInfo::                        \
                    geographic_coordinate_systems();                           \
            },                                                                 \
            pybind11::call_guard< pybind11::gil_scoped_release >(),            \
            "Deprecated: use "                                                 \
            "GeographicCoordinateSystemInfo.geographic_coordinate_systems. "   \
            "Return the GeographicCoordinateSystemInfo of every geographic "   \
            "coordinate system known by the PROJ database" )                   \
        .def(                                                                  \
            "import_coordinates",                                              \
            []( GeographicCoordinateSystem##dimension##D& self,                \
                const GeographicCoordinateSystem##dimension##D& crs ) {        \
                if( crs.nb_points() > self.nb_points() )                       \
                {                                                              \
                    throw pybind11::index_error( absl::StrCat(                 \
                        "[import_coordinates] the other system has ",          \
                        crs.nb_points(), " points, this one only ",            \
                        self.nb_points() ) );                                  \
                }                                                              \
                const pybind11::gil_scoped_release release;                    \
                self.import_coordinates( crs );                                \
            },                                                                 \
            pybind11::arg( "crs" ),                                            \
            DOC( GeographicCoordinateSystem,                                   \
                import_coordinates ) "\n\nRaise IndexError if crs has more "   \
                                     "points than this system" )

#define PYTHON_GRID_CRS( dimension )                                           \
    const auto grid_name##dimension =                                          \
        "GeographicGridCoordinateSystem" + std::to_string( dimension ) + "D";  \
    pybind11::class_< GeographicGridCoordinateSystem##dimension##D,            \
        GridCoordinateReferenceSystem##dimension##D, pybind11::smart_holder >( \
        module, grid_name##dimension.c_str(),                                  \
        DOC( GeographicGridCoordinateSystem ) )                                \
        .def( pybind11::init< CoordinateSystem< dimension >,                   \
                  GeographicCoordinateSystemInfo >(),                          \
            pybind11::arg( "coordinate_system" ), pybind11::arg( "info" ),     \
            DOC( GeographicGridCoordinateSystem,                               \
                GeographicGridCoordinateSystem ) )                             \
        .def_static( "type_name_static",                                       \
            &GeographicGridCoordinateSystem##dimension##D::type_name_static,   \
            DOC( GeographicGridCoordinateSystem, type_name_static ) )          \
        .def( "info", &GeographicGridCoordinateSystem##dimension##D::info,     \
            pybind11::return_value_policy::reference_internal,                 \
            DOC( GeographicGridCoordinateSystem, info ) )

namespace geode
{
    void define_crs( pybind11::module& module )
    {
        pybind11::class_< GeographicCoordinateSystemInfo > info_class( module,
            "GeographicCoordinateSystemInfo",
            DOC( GeographicCoordinateSystemInfo ) );
        info_class
            .def( pybind11::init<>(), DOC( GeographicCoordinateSystemInfo,
                                          GeographicCoordinateSystemInfo__ ) )
            .def( pybind11::init< std::string, std::string, std::string >(),
                pybind11::arg( "authority" ), pybind11::arg( "code" ),
                pybind11::arg( "name" ),
                DOC( GeographicCoordinateSystemInfo,
                    GeographicCoordinateSystemInfo__authority_in_code_in_name_in ) )
            .def( "authority_code",
                &GeographicCoordinateSystemInfo::authority_code,
                DOC( GeographicCoordinateSystemInfo, authority_code ) )
            .def( "string", &GeographicCoordinateSystemInfo::string,
                DOC( GeographicCoordinateSystemInfo, string ) )
            .def( "__str__", &GeographicCoordinateSystemInfo::string,
                "Return a readable description of the info" )
            .def(
                "__repr__",
                []( const GeographicCoordinateSystemInfo& info ) {
                    return python_call_repr( "GeographicCoordinateSystemInfo",
                        { python_repr( info.authority ),
                            python_repr( info.code ),
                            python_repr( info.name ) } );
                },
                "Return an unambiguous description of the info, which can be "
                "evaluated" )
            .def(
                "__eq__",
                []( const GeographicCoordinateSystemInfo& info,
                    const GeographicCoordinateSystemInfo& other ) {
                    return info.authority == other.authority
                           && info.code == other.code
                           && info.name == other.name;
                },
                pybind11::arg( "other" ),
                "Return True if the other info has the same authority, code "
                "and name" )
            .def(
                "__hash__",
                []( const GeographicCoordinateSystemInfo& info ) {
                    return pybind11::hash( pybind11::make_tuple(
                        info.authority, info.code, info.name ) );
                },
                "Return a hash of the authority, code and name" )
            .def_static( "from_authority_code",
                &GeographicCoordinateSystemInfo::from_authority_code,
                pybind11::arg( "authority_code" ),
                pybind11::call_guard< pybind11::gil_scoped_release >(),
                DOC( GeographicCoordinateSystemInfo, from_authority_code ) )
            .def_static( "geographic_coordinate_systems",
                &GeographicCoordinateSystemInfo::geographic_coordinate_systems,
                pybind11::call_guard< pybind11::gil_scoped_release >(),
                DOC( GeographicCoordinateSystemInfo,
                    geographic_coordinate_systems ) )
            .def_static(
                "fitting_geographic_coordinate_systems",
                []( const std::vector< BoundingBox2D >& extents ) {
                    return GeographicCoordinateSystemInfo::
                        fitting_geographic_coordinate_systems( extents );
                },
                pybind11::arg( "extents" ),
                pybind11::call_guard< pybind11::gil_scoped_release >(),
                "Return the GeographicCoordinateSystemInfo of the projected, "
                "geographic and compound coordinate systems of the PROJ "
                "database whose area of use overlaps (even partially) every "
                "given extent, smallest area of use first. The extents "
                "(BoundingBox2D) are expressed in the coordinates and unit of "
                "each candidate system: easting and northing in the system's "
                "own linear unit (metres, US survey feet...) for a projected "
                "system, longitude and latitude in the system's own angular "
                "unit (usually degrees) and from its own prime meridian for "
                "a geographic one, longitudes being expected in [-180, 180) "
                "degrees. The areas of use ignore datum "
                "shifts (a few hundred meters at most). Deprecated coordinate "
                "systems are left out (they remain in "
                "geographic_coordinate_systems). Vertical, geocentric and "
                "other planet coordinate systems never fit. No extent fits no "
                "system. The areas of use are computed once per process, by "
                "the first call (a few seconds)" );
        def_readwrite_named( info_class, "authority",
            &GeographicCoordinateSystemInfo::authority,
            DOC( GeographicCoordinateSystemInfo, authority ) );
        def_readwrite_named( info_class, "code",
            &GeographicCoordinateSystemInfo::code,
            DOC( GeographicCoordinateSystemInfo, code ) );
        def_readwrite_named( info_class, "name",
            &GeographicCoordinateSystemInfo::name,
            DOC( GeographicCoordinateSystemInfo, name ) );
        PYTHON_CRS( 2 );
        PYTHON_CRS( 3 );
        PYTHON_GRID_CRS( 2 );
        PYTHON_GRID_CRS( 3 );
    }
} // namespace geode
