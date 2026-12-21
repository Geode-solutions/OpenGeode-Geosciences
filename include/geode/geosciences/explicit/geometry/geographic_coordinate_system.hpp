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

#include <memory>
#include <vector>

#include <absl/types/span.h>

#include <geode/basic/pimpl.hpp>

#include <geode/mesh/core/attribute_coordinate_reference_system.hpp>
#include <geode/mesh/core/grid_coordinate_reference_system.hpp>

#include <geode/geosciences/explicit/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( BoundingBox );
    ALIAS_2D( BoundingBox );
    class AttributeManager;
} // namespace geode

namespace geode
{
    /*!
     * Identification of a geographic coordinate system: the authority and code
     * (as EPSG:4326) and its name
     */
    struct opengeode_geosciences_explicit_api GeographicCoordinateSystemInfo
    {
        /*!
         * Build an info from its authority (e.g. EPSG), code (e.g. 4326) and
         * name, without checking that the system exists
         */
        GeographicCoordinateSystemInfo( std::string authority_in,
            std::string code_in,
            std::string name_in );
        /*!
         * Build an info with empty fields
         */
        GeographicCoordinateSystemInfo();
        ~GeographicCoordinateSystemInfo();

        /*!
         * Build the info from an authority code like EPSG:4326, whose name is
         * read from the PROJ database; a code without authority (e.g. 4326) is
         * an EPSG code
         * @exception OpenGeodeException if the code is unknown (data error)
         */
        [[nodiscard]] static GeographicCoordinateSystemInfo from_authority_code(
            std::string_view authority_code );

        /*!
         * Return the GeographicCoordinateSystemInfo of every coordinate system
         * known by the PROJ database
         */
        [[nodiscard]] static absl::FixedArray< GeographicCoordinateSystemInfo >
            geographic_coordinate_systems();

        /*!
         * Return the coordinate systems whose area of use fits all the given
         * extents, smallest area of use first. Each extent is expressed in
         * the coordinates and unit of each candidate system: easting and
         * northing in the system's own linear unit (metres, US survey
         * feet...) for a projected system, longitude and latitude in the
         * system's own angular unit (usually degrees) and from its own prime
         * meridian for a geographic one, longitudes being expected in
         * [-180, 180) degrees.
         * A system fits when each extent overlaps, even partially, its area
         * of use expressed in its own coordinates. These areas ignore datum
         * shifts (a few hundred meters at most). Deprecated coordinate
         * systems are left out (they remain in
         * geographic_coordinate_systems()). Vertical, geocentric and other
         * planet coordinate systems never fit. An empty list of extents gives
         * an empty result.
         * The areas of use are computed once per process, by the first call
         * (a few seconds).
         */
        [[nodiscard]] static std::vector< GeographicCoordinateSystemInfo >
            fitting_geographic_coordinate_systems(
                absl::Span< const BoundingBox2D > extents );

        /*!
         * Return the authority and the code joined by a colon, e.g. EPSG:4326
         */
        [[nodiscard]] std::string authority_code() const
        {
            return absl::StrCat( authority, ":", code );
        }

        /*!
         * Return a readable description of the info
         */
        [[nodiscard]] std::string string() const
        {
            return absl::StrCat( "(", authority_code(), " -> ", name, ")" );
        }

        template < typename Archive >
        void serialize( Archive& archive )
        {
            archive.ext( *this,
                Growable< Archive, GeographicCoordinateSystemInfo >{
                    { []( Archive& a, GeographicCoordinateSystemInfo& info ) {
                        a.text1b( info.authority, MAX_SERIALIZED_NAME_SIZE );
                        a.text1b( info.code, MAX_SERIALIZED_NAME_SIZE );
                        a.text1b( info.name, MAX_SERIALIZED_NAME_SIZE );
                    } } } );
        }

        /*!
         * Authority of the system, e.g. EPSG
         */
        std::string authority;
        /*!
         * Code of the system for its authority, e.g. 4326
         */
        std::string code;
        /*!
         * Name of the system, e.g. WGS 84
         */
        std::string name;
    };

    /*!
     * Coordinate reference system of a mesh whose points are geographic
     * coordinates, stored in an attribute of the vertices and described by a
     * GeographicCoordinateSystemInfo
     */
    template < index_t dimension >
    class GeographicCoordinateSystem
        : public AttributeCoordinateReferenceSystem< dimension >
    {
        friend class bitsery::Access;

    public:
        /*!
         * Build a coordinate reference system whose points are stored in an
         * attribute of the AttributeManager (the vertex attribute manager of
         * the mesh)
         */
        GeographicCoordinateSystem(
            AttributeManager& manager, GeographicCoordinateSystemInfo info );

        GeographicCoordinateSystem( AttributeManager& manager,
            const uuid& uuid,
            GeographicCoordinateSystemInfo info );

        ~GeographicCoordinateSystem();

        /*!
         * Return the CRSType of the geographic coordinate systems
         */
        [[nodiscard]] static CRSType type_name_static()
        {
            return CRSType{ "GeographicCoordinateSystem" };
        }

        [[nodiscard]] CRSType type_name() const override
        {
            return type_name_static();
        }

        /*!
         * Return the GeographicCoordinateSystemInfo of the system
         */
        [[nodiscard]] const GeographicCoordinateSystemInfo& info() const;

        [[nodiscard]] std::unique_ptr<
            AttributeCoordinateReferenceSystem< dimension > >
            clone( AttributeManager& manager,
                const uuid& attribute_id ) const override;

        /*!
         * @deprecated Use
         * GeographicCoordinateSystemInfo::geographic_coordinate_systems
         */
        [[deprecated(
            "Use GeographicCoordinateSystemInfo::"
            "geographic_coordinate_systems" )]] [[nodiscard]] static absl::
            FixedArray< GeographicCoordinateSystemInfo >
            geographic_coordinate_systems();

        /*!
         * Set the first points of the system to the coordinates of the points
         * of the given system, transformed from its geographic coordinate
         * system to the one of this system. The given system must not have more
         * points than this one.
         * @exception OpenGeodeException if a point cannot be transformed (data
         * error)
         */
        void import_coordinates(
            const GeographicCoordinateSystem< dimension >& crs );

    private:
        GeographicCoordinateSystem();

        template < typename Archive >
        void serialize( Archive& archive );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_2D_AND_3D( GeographicCoordinateSystem );

    /*!
     * Coordinate reference system of a light regular grid whose coordinate
     * system (origin and directions) is expressed in a geographic coordinate
     * system
     */
    template < index_t dimension >
    class GeographicGridCoordinateSystem
        : public GridCoordinateReferenceSystem< dimension >
    {
        friend class bitsery::Access;

    public:
        /*!
         * Build a system from the coordinate system (origin and directions) of
         * the grid and the geographic coordinate system it is expressed in
         */
        GeographicGridCoordinateSystem(
            CoordinateSystem< dimension > coordinate_system,
            GeographicCoordinateSystemInfo info );
        ~GeographicGridCoordinateSystem();

        /*!
         * Return the CRSType of the geographic grid coordinate systems
         */
        [[nodiscard]] static CRSType type_name_static()
        {
            return CRSType{ "GeographicGridCoordinateSystem" };
        }

        [[nodiscard]] CRSType type_name() const override
        {
            return type_name_static();
        }

        [[nodiscard]] std::unique_ptr<
            GridCoordinateReferenceSystem< dimension > >
            clone() const override;

        /*!
         * Return the GeographicCoordinateSystemInfo of the system
         */
        [[nodiscard]] const GeographicCoordinateSystemInfo& info() const;

    private:
        GeographicGridCoordinateSystem();

        template < typename Archive >
        void serialize( Archive& archive );

    private:
        GeographicCoordinateSystemInfo info_;
    };
    ALIAS_2D_AND_3D( GeographicGridCoordinateSystem );

    namespace internal
    {
        /*!
         * Coordinate transformation between two geographic coordinate
         * systems. Construction throws if the transformation cannot be
         * created (e.g. unknown authority code).
         */
        class
            opengeode_geosciences_explicit_api GeographicCoordinateTransformation
        {
        public:
            GeographicCoordinateTransformation(
                const GeographicCoordinateSystemInfo& from,
                const GeographicCoordinateSystemInfo& to );
            GeographicCoordinateTransformation(
                GeographicCoordinateTransformation&& other ) noexcept;
            ~GeographicCoordinateTransformation();

            /*!
             * Return the transformed coordinates of all the points of the
             * given coordinate system.
             * @exception OpenGeodeException if a point cannot be transformed
             * (data error).
             */
            template < index_t dimension >
            [[nodiscard]] std::vector< Point< dimension > > transform(
                const GeographicCoordinateSystem< dimension >& from ) const;

            /*!
             * Return the transformed coordinates of the given points.
             * @exception OpenGeodeException if a point cannot be transformed
             * (data error).
             */
            template < index_t dimension >
            [[nodiscard]] std::vector< Point< dimension > > transform(
                absl::Span< const Point< dimension > > points ) const;

        private:
            IMPLEMENTATION_MEMBER( impl_ );
        };
    } // namespace internal
} // namespace geode