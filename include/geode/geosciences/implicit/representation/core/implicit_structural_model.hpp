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
     * StructuralModel whose Blocks store an implicit value on their vertices,
     * associated with a HorizonsStack: each Horizon of the stack has an
     * implicit value (the Horizons present in the model have the uuid of the
     * stack). It is modified through ImplicitStructuralModelBuilder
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
         * Return false if the value is NO_IMPLICIT_VALUE (NaN), the implicit
         * value of a vertex that has none
         */
        [[nodiscard]] static bool has_implicit_value(
            implicit_attribute_type implicit_function_value )
        {
            return !std::isnan( implicit_function_value );
        }

        /*!
         * Build an empty ImplicitStructuralModel
         */
        ImplicitStructuralModel();
        ImplicitStructuralModel( BITSERY );
        ImplicitStructuralModel(
            ImplicitStructuralModel&& implicit_model ) noexcept;
        explicit ImplicitStructuralModel( StructuralModel&& structural_model );
        ImplicitStructuralModel( const ImplicitStructuralModel& initial_model,
            BRep&& brep,
            const ModelGenericMapping& initial_to_brep_mappings );
        virtual ~ImplicitStructuralModel();

        /*!
         * Return a deep copy of the model
         */
        [[nodiscard]] ImplicitStructuralModel clone() const;

        /*!
         * Return the component of the ImplicitStructuralModel with the given
         * uuid, whatever its type (mesh component, collection or geological
         * component)
         * @exception OpenGeodeException if the ImplicitStructuralModel has no
         * component with this uuid (data error)
         */
        [[nodiscard]] const Component3D& component( const uuid& id ) const;

        [[nodiscard]] static constexpr std::string_view
            native_extension_static()
        {
            return "og_istrm";
        }

        /*!
         * Return the extension of the native file format of the model
         * (og_istrm)
         */
        [[nodiscard]] std::string_view native_extension() const
        {
            return native_extension_static();
        }

        /*!
         * Return the uuid of the implicit attribute stored in the vertex
         * attribute manager of the meshes of the Blocks
         */
        [[nodiscard]] const uuid& implicit_attribute_id() const;

        /*!
         * Return the implicit value of the vertex of the Block, or
         * NO_IMPLICIT_VALUE if it has none; the vertex must be in its mesh
         */
        [[nodiscard]] implicit_attribute_type implicit_value(
            const Block3D& block, index_t vertex_id ) const;

        /*!
         * Return the implicit value at the point, computed in the polyhedron of
         * the Block containing it, or std::nullopt if there is none
         */
        [[nodiscard]] std::optional< implicit_attribute_type > implicit_value(
            const Block3D& block, const Point3D& point ) const;

        /*!
         * Return the implicit value at the point, computed in the given
         * polyhedron of the Block; the polyhedron must be in its mesh
         */
        [[nodiscard]] implicit_attribute_type implicit_value(
            const Block3D& block,
            const Point3D& point,
            index_t polyhedron_id ) const;

        /*!
         * Return the index of the polyhedron of the Block containing the point,
         * or std::nullopt if there is none
         */
        [[nodiscard]] std::optional< index_t > containing_polyhedron(
            const Block3D& block, const Point3D& point ) const;

        /*!
         * Return the HorizonsStack3D associated with the model. It refers to
         * the stack of the model: after set_horizons_stack, it and the objects
         * obtained from it refer to freed memory and must not be used: call
         * horizons_stack() again
         */
        [[nodiscard]] const HorizonsStack3D& horizons_stack() const;

        /*!
         * Return the implicit value (isovalue) of the Horizon, or std::nullopt
         * if none was set
         * @exception OpenGeodeException if the Horizon is not in the
         * HorizonsStack (data error)
         */
        [[nodiscard]] std::optional< implicit_attribute_type >
            horizon_implicit_value( const Horizon3D& horizon ) const;

        /*!
         * Return true if the implicit value is on the side of the isovalue of
         * the Horizon where the stack is above it (the isovalues of the stack
         * increase or decrease from the bottom to the top)
         * @exception OpenGeodeException if that order cannot be found, if the
         * Horizon has no isovalue or if the value is NO_IMPLICIT_VALUE (data
         * error)
         */
        [[nodiscard]] bool implicit_value_is_above_horizon(
            double implicit_function_value, const Horizon3D& horizon ) const;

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
