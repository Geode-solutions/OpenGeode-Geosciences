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

#include <geode/geosciences/explicit/representation/builder/cross_section_builder.hpp>
#include <geode/geosciences/implicit/common.hpp>

#include <geode/basic/uuid.hpp>

namespace geode
{
    class ImplicitCrossSection;
    FORWARD_DECLARATION_DIMENSION_CLASS( HorizonsStack );
    ALIAS_2D( HorizonsStack );
    FORWARD_DECLARATION_DIMENSION_CLASS( HorizonsStackBuilder );
    ALIAS_2D( HorizonsStackBuilder );
} // namespace geode

namespace geode
{
    /*!
     * Builder of an ImplicitCrossSection: the only way to modify it. It also
     * inherits the methods of CrossSectionBuilder
     */
    class opengeode_geosciences_implicit_api ImplicitCrossSectionBuilder
        : public CrossSectionBuilder
    {
    public:
        /*!
         * Build a builder of the cross section
         */
        explicit ImplicitCrossSectionBuilder(
            ImplicitCrossSection& implicit_section );

        /*!
         * Copy the components, relationships, unique vertices, geometry and
         * geological components of the given ImplicitCrossSection, its implicit
         * information and values into the empty ImplicitCrossSection, and
         * return the ModelCopyMapping from its uuids to the new ones. Its name
         * is copied too if it has one
         * @exception OpenGeodeException if the ImplicitCrossSection is not
         * empty (data error)
         */
        ModelCopyMapping copy( const ImplicitCrossSection& implicit_model );

        /*!
         * In each Surface having the implicit attribute, copy the values of the
         * first attribute whose name matches into the implicit attribute, then
         * delete the old attribute
         */
        void import_old_implicit_attribute_values_from_attribute_name(
            std::string_view old_implicit_attribute_name );

        /*!
         * In each Surface having the implicit attribute and the old one, copy
         * the values of the attribute with this uuid into the implicit
         * attribute, then delete the old attribute
         */
        void import_old_implicit_attribute_values_from_attribute_id(
            const uuid& old_implicit_attribute_id );

        void copy_implicit_information( ModelCopyMapping& mapping,
            const ImplicitCrossSection& other_model );

        void copy_implicit_attribute_values( ModelCopyMapping& mapping,
            const ImplicitCrossSection& other_model );

        /*!
         * Rebuild the query trees on the implicit values
         */
        void reinitialize_implicit_query_trees();

        /*!
         * Create the implicit attribute, if it does not exist, on the vertices
         * of the meshes of the triangulated Surfaces; the other Surfaces are
         * ignored
         */
        void instantiate_implicit_attribute_on_surfaces();

        /*!
         * Set the implicit value of the vertex of the Surface; the vertex must
         * be in its mesh
         */
        void set_implicit_value(
            const Surface2D& surface, index_t vertex_id, double value );

        void set_horizons_stack( HorizonsStack2D&& stack );

        /*!
         * Set the implicit value (isovalue) of the Horizon
         * @exception OpenGeodeException if the Horizon is not in the
         * HorizonsStack (data error)
         */
        void set_horizon_implicit_value(
            const Horizon2D& horizon, double isovalue );

        /*!
         * Return the builder of the HorizonsStack of the cross section
         */
        [[nodiscard]] HorizonsStackBuilder2D horizons_stack_builder();

    private:
        ImplicitCrossSection& implicit_section_;
    };
} // namespace geode
