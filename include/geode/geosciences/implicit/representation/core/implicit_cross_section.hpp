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

#include <cmath>
#include <limits>
#include <optional>

#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/pimpl.hpp>
#include <geode/basic/uuid.hpp>

#include <geode/geosciences/explicit/representation/core/cross_section.hpp>
#include <geode/geosciences/implicit/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    FORWARD_DECLARATION_DIMENSION_CLASS( HorizonsStack );
    ALIAS_2D( Point );
    ALIAS_2D( HorizonsStack );
    class ImplicitCrossSectionBuilder;
} // namespace geode

namespace geode
{
    /*!
     * CrossSection whose Surfaces store an implicit value on their vertices,
     * associated with a HorizonsStack: each Horizon of the stack has an
     * implicit value (the Horizons present in the cross section have the uuid
     * of the stack). It is modified through ImplicitCrossSectionBuilder
     */
    class opengeode_geosciences_implicit_api ImplicitCrossSection
        : public CrossSection
    {
    public:
        PASSKEY( ImplicitCrossSectionBuilder, ImplicitCrossSectionBuilderKey );
        static constexpr auto IMPLICIT_ATTRIBUTE_NAME =
            "geode_implicit_attribute";
        using implicit_attribute_type = double;
        /*!
         * Implicit value of a vertex that has none (e.g. a vertex of a
         * surface with no data to interpolate from). It is the default value
         * and the no_value of the implicit attribute. Use has_implicit_value to
         * test it: NaN never compares equal to itself.
         */
        static constexpr implicit_attribute_type NO_IMPLICIT_VALUE =
            std::numeric_limits< implicit_attribute_type >::quiet_NaN();

        /*!
         * Return false if the value is NO_IMPLICIT_VALUE (NaN), the implicit
         * value of a vertex that has none
         */
        [[nodiscard]] static bool has_implicit_value(
            implicit_attribute_type implicit_function_value )
        {
            return !std::isnan( implicit_function_value );
        }

        /*!
         * Build an empty ImplicitCrossSection
         */
        ImplicitCrossSection();
        ImplicitCrossSection( BITSERY );
        ImplicitCrossSection( ImplicitCrossSection&& implicit_model ) noexcept;
        explicit ImplicitCrossSection( CrossSection&& cross_section );
        ImplicitCrossSection( const ImplicitCrossSection& initial_model,
            Section&& section,
            const ModelGenericMapping& initial_to_section_mappings );
        virtual ~ImplicitCrossSection();

        /*!
         * Return a deep copy of the cross section
         */
        [[nodiscard]] ImplicitCrossSection clone() const;

        /*!
         * Return the component of the ImplicitCrossSection with the given uuid,
         * whatever its type (mesh component, collection or geological
         * component)
         * @exception OpenGeodeException if the ImplicitCrossSection has no
         * component with this uuid (data error)
         */
        [[nodiscard]] const Component2D& component( const uuid& id ) const;

        [[nodiscard]] static constexpr std::string_view
            native_extension_static()
        {
            return "og_ixsctn";
        }

        /*!
         * Return the extension of the native file format of the cross section
         * (og_ixsctn)
         */
        [[nodiscard]] std::string_view native_extension() const
        {
            return native_extension_static();
        }

        /*!
         * Return the implicit value of the vertex of the Surface, or
         * NO_IMPLICIT_VALUE if it has none; the vertex must be in its mesh
         */
        [[nodiscard]] double implicit_value(
            const Surface2D& surface, index_t vertex_id ) const;

        /*!
         * Return the uuid of the implicit attribute stored in the vertex
         * attribute manager of the meshes of the Surfaces
         */
        [[nodiscard]] const uuid& implicit_attribute_id() const;

        /*!
         * Return the implicit value at the point, computed in the polygon of
         * the Surface containing it, or std::nullopt if there is none
         */
        [[nodiscard]] std::optional< double > implicit_value(
            const Surface2D& surface, const Point2D& point ) const;

        /*!
         * Return the implicit value at the point, computed in the given polygon
         * of the Surface; the polygon must be in its mesh
         */
        [[nodiscard]] double implicit_value( const Surface2D& surface,
            const Point2D& point,
            index_t polygon_id ) const;

        /*!
         * Return the index of the polygon of the Surface containing the point,
         * or std::nullopt if there is none
         */
        [[nodiscard]] std::optional< index_t > containing_polygon(
            const Surface2D& surface, const Point2D& point ) const;

        /*!
         * Return the HorizonsStack2D associated with the cross section. It
         * refers to the stack of the model: after set_horizons_stack, it and
         * the objects obtained from it refer to freed memory and must not be
         * used: call horizons_stack() again
         */
        [[nodiscard]] const HorizonsStack2D& horizons_stack() const;

        /*!
         * Return the implicit value (isovalue) of the Horizon, or std::nullopt
         * if none was set
         * @exception OpenGeodeException if the Horizon is not in the
         * HorizonsStack (data error)
         */
        [[nodiscard]] std::optional< implicit_attribute_type >
            horizon_implicit_value( const Horizon2D& horizon ) const;

        /*!
         * Return true if the implicit value is on the side of the isovalue of
         * the Horizon where the stack is above it (the isovalues of the stack
         * increase or decrease from the bottom to the top)
         * @exception OpenGeodeException if that order cannot be found, if the
         * Horizon has no isovalue or if the value is NO_IMPLICIT_VALUE (data
         * error)
         */
        [[nodiscard]] bool implicit_value_is_above_horizon(
            double implicit_function_value, const Horizon2D& horizon ) const;

        /*!
         * Return the uuid of the StratigraphicUnit of the HorizonsStack
         * containing the implicit value, or std::nullopt if there is none:
         * the value is NO_IMPLICIT_VALUE, the order of the isovalues of the
         * stack cannot be found, no Horizon of the stack has an isovalue, or
         * the stack has no StratigraphicUnit above or under the chosen Horizon
         */
        [[nodiscard]] std::optional< uuid > containing_stratigraphic_unit(
            implicit_attribute_type implicit_function_value ) const;

    public:
        void initialize_implicit_query_trees( ImplicitCrossSectionBuilderKey );

        void instantiate_implicit_attribute_on_surfaces(
            ImplicitCrossSectionBuilderKey );

        void set_implicit_value( const Surface2D& surface,
            index_t vertex_id,
            double value,
            ImplicitCrossSectionBuilderKey );

        void set_horizons_stack(
            HorizonsStack2D&& stack, ImplicitCrossSectionBuilderKey );

        void set_horizon_implicit_value( const Horizon2D& horizon,
            implicit_attribute_type isovalue,
            ImplicitCrossSectionBuilderKey );

        [[nodiscard]] HorizonsStack2D& modifiable_horizons_stack(
            ImplicitCrossSectionBuilderKey );

    protected:
        virtual void do_set_implicit_value(
            const Surface2D& surface, index_t vertex_id, double value );

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
} // namespace geode
