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

#include <optional>

#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/pimpl.hpp>

#include <geode/geosciences/implicit/common.hpp>
#include <geode/geosciences/implicit/representation/core/implicit_cross_section.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    FORWARD_DECLARATION_DIMENSION_CLASS( StratigraphicPoint );
    FORWARD_DECLARATION_DIMENSION_CLASS( EdgedCurve );
    ALIAS_1D( Point );
    ALIAS_2D( Point );
    ALIAS_2D( StratigraphicPoint );
    ALIAS_2D( EdgedCurve );
    class StratigraphicSectionBuilder;
} // namespace geode

namespace geode
{
    /*!
     * ImplicitCrossSection whose Surfaces also store the stratigraphic location
     * of their vertices: a point of the stratigraphic space is the
     * stratigraphic location (1 coordinate) and the implicit value. It is
     * modified through StratigraphicSectionBuilder
     */
    class opengeode_geosciences_implicit_api StratigraphicSection
        : public ImplicitCrossSection
    {
    public:
        PASSKEY( StratigraphicSectionBuilder, StratigraphicSectionBuilderKey );
        static constexpr auto STRATIGRAPHIC_LOCATION_ATTRIBUTE_NAME =
            "geode_stratigraphic_location";
        static constexpr auto STRATIGRAPHIC_LINE_POLYGON_EDGE_ATTRIBUTE_NAME =
            "geode_associated_surface_polygon_edge";

        using stratigraphic_location_type = Point1D;
        /*!
         * Build an empty StratigraphicSection
         */
        StratigraphicSection();
        StratigraphicSection( BITSERY );
        StratigraphicSection(
            StratigraphicSection&& stratigraphic_section ) noexcept;
        explicit StratigraphicSection(
            ImplicitCrossSection&& implicit_section );
        explicit StratigraphicSection( CrossSection&& cross_section );
        StratigraphicSection( const StratigraphicSection& initial_model,
            Section&& section,
            const ModelGenericMapping& initial_to_section_mappings );
        ~StratigraphicSection();

        /*!
         * Return a deep copy of the section
         */
        [[nodiscard]] StratigraphicSection clone() const;

        /*!
         * Return the component of the StratigraphicSection with the given uuid,
         * whatever its type (mesh component, collection or geological
         * component)
         * @exception OpenGeodeException if the StratigraphicSection has no
         * component with this uuid (data error)
         */
        [[nodiscard]] const Component2D& component( const uuid& id ) const;

        [[nodiscard]] static constexpr std::string_view
            native_extension_static()
        {
            return "og_stgs";
        }

        /*!
         * Return the extension of the native file format of the section
         * (og_stgs); OpenGeode-Geosciences registers no reader nor writer for
         * it
         */
        [[nodiscard]] std::string_view native_extension() const
        {
            return native_extension_static();
        }

        /*!
         * Return the StratigraphicPoint2D of the vertex of the Surface; the
         * vertex must be in its mesh
         */
        [[nodiscard]] StratigraphicPoint2D stratigraphic_coordinates(
            const Surface2D& surface, index_t vertex_id ) const;

        /*!
         * Return the StratigraphicPoint2D of the point, computed in the polygon
         * of the Surface containing it, or std::nullopt if there is none
         */
        [[nodiscard]] std::optional< StratigraphicPoint2D >
            stratigraphic_coordinates( const Surface2D& surface,
                const Point2D& geometric_point ) const;

        /*!
         * Return the StratigraphicPoint2D of the point, computed in the given
         * polygon of the Surface; the polygon must be in its mesh
         */
        [[nodiscard]] StratigraphicPoint2D stratigraphic_coordinates(
            const Surface2D& surface,
            const Point2D& geometric_point,
            index_t polygon_id ) const;

        /*!
         * Return the geometric point of the StratigraphicPoint2D, computed in
         * the polygon of the Surface containing it in the stratigraphic space,
         * or std::nullopt if there is none
         */
        [[nodiscard]] std::optional< Point2D > geometric_coordinates(
            const Surface2D& surface,
            const StratigraphicPoint2D& stratigraphic_point ) const;

        /*!
         * Return the geometric point of the StratigraphicPoint2D, computed in
         * the given polygon of the Surface; the polygon must be in its mesh
         */
        [[nodiscard]] Point2D geometric_coordinates( const Surface2D& surface,
            const StratigraphicPoint2D& stratigraphic_point,
            index_t polygon_id ) const;

        /*!
         * Return the index of a polygon of the Surface containing the
         * StratigraphicPoint2D in the stratigraphic space, or std::nullopt if
         * there is none
         */
        [[nodiscard]] std::optional< index_t > stratigraphic_containing_polygon(
            const Surface2D& surface,
            const StratigraphicPoint2D& stratigraphic_point ) const;

        /*!
         * Return the EdgedCurve2D of the Line in the stratigraphic space of the
         * Surface, whose edges store the associated polygon edge: one curve for
         * a boundary of the Surface, two (one per side) for an internal Line
         * @exception OpenGeodeException if the Line is neither a boundary nor
         * an internal of the Surface (data error)
         */
        [[nodiscard]] absl::InlinedVector< std::unique_ptr< EdgedCurve2D >, 2 >
            stratigraphic_line(
                const Surface2D& surface, const Line2D& line ) const;

        /*!
         * Return the BoundingBox2D of the vertices of the Surfaces in the
         * stratigraphic space
         */
        [[nodiscard]] BoundingBox2D stratigraphic_bounding_box() const;

        /*!
         * Return the uuid of the stratigraphic location attribute stored in the
         * vertex attribute manager of the meshes of the Surfaces
         */
        [[nodiscard]] const uuid& stratigraphic_location_attribute_id() const;

    public:
        void initialize_stratigraphic_query_trees(
            StratigraphicSectionBuilderKey );

        void instantiate_stratigraphic_location_on_surfaces(
            StratigraphicSectionBuilderKey );

        void set_stratigraphic_location( const Surface2D& surface,
            index_t vertex_id,
            Point1D value,
            StratigraphicSectionBuilderKey );

    private:
        void do_set_implicit_value( const Surface2D& surface,
            index_t vertex_id,
            double value ) override;

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
} // namespace geode
