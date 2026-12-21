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
#include <geode/geosciences/implicit/representation/builder/implicit_structural_model_builder.hpp>

namespace geode
{
    class StratigraphicModel;
    FORWARD_DECLARATION_DIMENSION_CLASS( StratigraphicPoint );
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    ALIAS_3D( StratigraphicPoint );
    ALIAS_2D( Point );
} // namespace geode

namespace geode
{
    /*!
     * Builder of a StratigraphicModel: the only way to modify it. It also
     * inherits the methods of ImplicitStructuralModelBuilder
     */
    class opengeode_geosciences_implicit_api StratigraphicModelBuilder
        : public ImplicitStructuralModelBuilder
    {
    public:
        /*!
         * Build a builder of the model
         */
        explicit StratigraphicModelBuilder(
            StratigraphicModel& stratigraphic_model_ );

        /*!
         * Copy the components, relationships, unique vertices, geometry,
         * geological components and physical properties of the given
         * StratigraphicModel, its implicit information and values and its
         * stratigraphic locations into the empty StratigraphicModel, and return
         * the ModelCopyMapping from its uuids to the new ones. Its name is
         * copied too if it has one
         * @exception OpenGeodeException if the StratigraphicModel is not empty
         * (data error)
         */
        ModelCopyMapping copy( const StratigraphicModel& implicit_model );

        /*!
         * Rebuild the query trees on the implicit values and the stratigraphic
         * locations
         */
        void reinitialize_stratigraphic_query_trees();

        /*!
         * Create the implicit and the stratigraphic location attributes, if
         * they do not exist, on the vertices of the meshes of the tetrahedral
         * Blocks; the other Blocks are ignored
         */
        void instantiate_stratigraphic_attribute_on_blocks();

        /*!
         * Set the stratigraphic location of the vertex of the Block; the vertex
         * must be in its mesh
         */
        void set_stratigraphic_location(
            const Block3D& block, index_t vertex_id, Point2D value );

        /*!
         * Set the stratigraphic location and the implicit value of the vertex
         * of the Block from the StratigraphicPoint3D; the vertex must be in its
         * mesh
         */
        void set_stratigraphic_coordinates( const Block3D& block,
            index_t vertex_id,
            const StratigraphicPoint3D& value );

        /*!
         * In each Block having the stratigraphic location attribute, copy the
         * values of the first attribute whose name matches into it, then delete
         * the old attribute
         */
        void import_old_stratigraphic_attribute_values_from_attribute_name(
            std::string_view attribute_name );

        /*!
         * Copy the stratigraphic location values of the vertices of the meshes
         * of the Blocks of the other model into the copied Blocks of this one,
         * given by the ModelCopyMapping
         */
        void copy_stratigraphic_attribute_values(
            ModelCopyMapping& mapping, const StratigraphicModel& other_model );

    private:
        StratigraphicModel& stratigraphic_model_;
    };
} // namespace geode
