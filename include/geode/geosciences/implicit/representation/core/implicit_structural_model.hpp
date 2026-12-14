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

#include <geode/geosciences/explicit/representation/core/structural_model.hpp>
#include <geode/geosciences/implicit/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    FORWARD_DECLARATION_DIMENSION_CLASS( HorizonsStack );
    FORWARD_DECLARATION_DIMENSION_CLASS( Horizon );
    ALIAS_3D( Point );
    ALIAS_3D( HorizonsStack );
    ALIAS_3D( Horizon );
    class ImplicitStructuralModelBuilder;
} // namespace geode

namespace geode
{
    /*!
     * An Implicit Model is a Structural model where each block has a specific
     * attribute to store the implicit value on its vertices. Moreover, an
     * ImplicitStructuralModel is associated to a HorizonsStack. If one or
     * several horizons of the HorizonsStack is explicited in the model, they
     * have the same uuid as in the HorizonsStack. Either way, each horizon of
     * the HorizonsStack is associated to a specific value of the Implicit
     * attribute.
     */
    class opengeode_geosciences_implicit_api ImplicitStructuralModel
        : public StructuralModel
    {
    public:
        PASSKEY(
            ImplicitStructuralModelBuilder, ImplicitStructuralModelBuilderKey );
        static constexpr auto IMPLICIT_ATTRIBUTE_NAME =
            "geode_implicit_attribute";
        using implicit_attribute_type = double;
        /*!
         * Implicit value of a vertex that has none (e.g. a vertex of a
         * block with no data to interpolate from). It is the default value and
         * the no_value of the implicit attribute. Use has_implicit_value to
         * test it: NaN never compares equal to itself.
         */
        static constexpr implicit_attribute_type NO_IMPLICIT_VALUE =
            std::numeric_limits< implicit_attribute_type >::quiet_NaN();

        /*!
         * Return false if the given value is NO_IMPLICIT_VALUE.
         */
        [[nodiscard]] static bool has_implicit_value(
            implicit_attribute_type implicit_function_value )
        {
            return !std::isnan( implicit_function_value );
        }

        ImplicitStructuralModel();
        ImplicitStructuralModel( BITSERY );
        ImplicitStructuralModel(
            ImplicitStructuralModel&& implicit_model ) noexcept;
        explicit ImplicitStructuralModel( StructuralModel&& structural_model );
        ImplicitStructuralModel( const ImplicitStructuralModel& initial_model,
            BRep&& brep,
            const ModelGenericMapping& initial_to_brep_mappings );
        virtual ~ImplicitStructuralModel();

        [[nodiscard]] ImplicitStructuralModel clone() const;

        [[nodiscard]] const Component3D& component( const uuid& id ) const;

        [[nodiscard]] static constexpr std::string_view
            native_extension_static()
        {
            return "og_istrm";
        }

        [[nodiscard]] std::string_view native_extension() const
        {
            return native_extension_static();
        }

        [[nodiscard]] const uuid& implicit_attribute_id() const;

        /*!
         * Return the implicit value at the given vertex of the given block.
         * Return NO_IMPLICIT_VALUE if the vertex has no implicit value.
         */
        [[nodiscard]] implicit_attribute_type implicit_value(
            const Block3D& block, index_t vertex_id ) const;

        /*!
         * Return the implicit value on the point, computed in the polyhedron
         * containing the given point in the given block, if there is any.
         */
        [[nodiscard]] std::optional< implicit_attribute_type > implicit_value(
            const Block3D& block, const Point3D& point ) const;

        /*!
         * Return the implicit value on the point, computed in the given
         * polyhedron of the given block.
         */
        [[nodiscard]] implicit_attribute_type implicit_value(
            const Block3D& block,
            const Point3D& point,
            index_t polyhedron_id ) const;

        /*!
         * Returns the block polyhedron containing the given point, if there is
         * any.
         */
        [[nodiscard]] std::optional< index_t > containing_polyhedron(
            const Block3D& block, const Point3D& point ) const;

        [[nodiscard]] const HorizonsStack3D& horizons_stack() const;

        [[nodiscard]] std::optional< implicit_attribute_type >
            horizon_implicit_value( const Horizon3D& horizon ) const;

        /*!
         * Return true if the given implicit value is above the given horizon,
         * or on it.
         * Throws an exception if the value is NO_IMPLICIT_VALUE.
         */
        [[nodiscard]] bool implicit_value_is_above_horizon(
            double implicit_function_value, const Horizon3D& horizon ) const;

        /*!
         * Return the stratigraphic unit containing the given implicit value,
         * if there is any. Return std::nullopt for NO_IMPLICIT_VALUE.
         */
        [[nodiscard]] std::optional< uuid > containing_stratigraphic_unit(
            implicit_attribute_type implicit_function_value ) const;

    public:
        void initialize_implicit_query_trees(
            ImplicitStructuralModelBuilderKey );

        void instantiate_implicit_attribute_on_blocks(
            ImplicitStructuralModelBuilderKey );

        void set_implicit_value( const Block3D& block,
            index_t vertex_id,
            implicit_attribute_type value,
            ImplicitStructuralModelBuilderKey );

        void set_horizons_stack(
            HorizonsStack3D&& stack, ImplicitStructuralModelBuilderKey );

        void set_horizon_implicit_value( const Horizon3D& horizon,
            implicit_attribute_type isovalue,
            ImplicitStructuralModelBuilderKey );

        [[nodiscard]] HorizonsStack3D& modifiable_horizons_stack(
            ImplicitStructuralModelBuilderKey );

    protected:
        virtual void do_set_implicit_value( const Block3D& block,
            index_t vertex_id,
            implicit_attribute_type value );

    private:
        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
} // namespace geode
