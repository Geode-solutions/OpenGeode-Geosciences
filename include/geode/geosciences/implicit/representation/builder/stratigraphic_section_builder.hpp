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

#include <geode/geosciences/implicit/common.hpp>
#include <geode/geosciences/implicit/representation/builder/implicit_cross_section_builder.hpp>

namespace geode
{
    class StratigraphicSection;
    FORWARD_DECLARATION_DIMENSION_CLASS( StratigraphicPoint );
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    ALIAS_2D( StratigraphicPoint );
    ALIAS_1D( Point );
} // namespace geode

namespace geode
{
    /*!
     * Builder of a StratigraphicSection: the only way to modify it. It also
     * inherits the methods of ImplicitCrossSectionBuilder
     */
    class opengeode_geosciences_implicit_api StratigraphicSectionBuilder
        : public ImplicitCrossSectionBuilder
    {
    public:
        /*!
         * Build a builder of the cross section
         */
        explicit StratigraphicSectionBuilder(
            StratigraphicSection& stratigraphic_section );

        /*!
         * Copy the components, relationships, unique vertices, geometry and
         * geological components of the given StratigraphicSection, its implicit
         * information and values and its stratigraphic locations into the empty
         * StratigraphicSection, and return the ModelCopyMapping from its uuids
         * to the new ones. Its name is copied too if it has one
         * @exception OpenGeodeException if the StratigraphicSection is not
         * empty (data error)
         */
        ModelCopyMapping copy(
            const StratigraphicSection& stratigraphic_section );

        /*!
         * Rebuild the query trees on the implicit values and the stratigraphic
         * locations
         */
        void reinitialize_stratigraphic_query_trees();

        /*!
         * Create the implicit and the stratigraphic location attributes, if
         * they do not exist, on the vertices of the meshes of the triangulated
         * Surfaces; the other Surfaces are ignored
         */
        void instantiate_stratigraphic_attribute_on_surfaces();

        /*!
         * Set the stratigraphic location of the vertex of the Surface; the
         * vertex must be in its mesh
         */
        void set_stratigraphic_location(
            const Surface2D& surface, index_t vertex_id, Point1D value );

        /*!
         * Set the stratigraphic location and the implicit value of the vertex
         * of the Surface from the StratigraphicPoint2D; the vertex must be in
         * its mesh
         */
        void set_stratigraphic_coordinates( const Surface2D& surface,
            index_t vertex_id,
            const StratigraphicPoint2D& value );

        /*!
         * In each Surface having the stratigraphic location attribute, copy the
         * values of the first attribute whose name matches into it, then delete
         * the old attribute
         */
        void import_old_stratigraphic_attribute_values_from_attribute_name(
            std::string_view old_stratigraphic_attribute_name );

        /*!
         * In each Surface having the stratigraphic location attribute and the
         * old one, copy the values of the attribute with this uuid into it,
         * then delete the old attribute
         */
        void import_old_stratigraphic_attribute_values_from_attribute_id(
            const uuid& old_stratigraphic_attribute_id );

        /*!
         * Copy the stratigraphic location values of the vertices of the meshes
         * of the Surfaces of the other cross section into the copied Surfaces
         * of this one, given by the ModelCopyMapping
         */
        void copy_stratigraphic_attribute_values( ModelCopyMapping& mapping,
            const StratigraphicSection& other_section );

    private:
        void import_old_stratigraphic_attribute_values(
            const Surface2D& surface, const uuid& old_attribute_id );

    private:
        StratigraphicSection& stratigraphic_section_;
    };
} // namespace geode
