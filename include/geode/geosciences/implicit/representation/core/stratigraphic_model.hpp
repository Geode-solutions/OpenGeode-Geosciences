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

#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/pimpl.hpp>

#include <geode/geosciences/implicit/common.hpp>
#include <geode/geosciences/implicit/representation/core/implicit_structural_model.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Point );
    FORWARD_DECLARATION_DIMENSION_CLASS( StratigraphicPoint );
    FORWARD_DECLARATION_DIMENSION_CLASS( TriangulatedSurface );
    ALIAS_2D_AND_3D( Point );
    ALIAS_2D_AND_3D( StratigraphicPoint );
    ALIAS_3D( TriangulatedSurface );
    class StratigraphicModelBuilder;
} // namespace geode

namespace geode
{
    /*!
     * ImplicitStructuralModel whose tetrahedral Blocks also store the
     * stratigraphic location of their vertices: a point of the stratigraphic
     * space is the stratigraphic location (2 coordinates) and the implicit
     * value. It is modified through StratigraphicModelBuilder
     */
    class opengeode_geosciences_implicit_api StratigraphicModel
        : public ImplicitStructuralModel
    {
    public:
        PASSKEY( StratigraphicModelBuilder, StratigraphicModelBuilderKey );
        static constexpr auto STRATIGRAPHIC_LOCATION_ATTRIBUTE_NAME =
            "geode_stratigraphic_location";
        static constexpr auto
            STRATIGRAPHIC_SURFACE_POLYHEDRON_FACET_ATTRIBUTE_NAME =
                "geode_associated_block_polyhedron_facet";
        using stratigraphic_location_type = Point2D;
        /*!
         * Build an empty StratigraphicModel
         */
        StratigraphicModel();
        StratigraphicModel( BITSERY );
        StratigraphicModel( StratigraphicModel&& implicit_model ) noexcept;
        explicit StratigraphicModel(
            ImplicitStructuralModel&& structural_model );
        explicit StratigraphicModel( StructuralModel&& structural_model );
        StratigraphicModel( const StratigraphicModel& initial_model,
            BRep&& brep,
            const ModelGenericMapping& initial_to_brep_mappings );
        ~StratigraphicModel();

        /*!
         * Return a deep copy of the model
         */
        [[nodiscard]] StratigraphicModel clone() const;

        /*!
         * Return the component of the StratigraphicModel with the given uuid,
         * whatever its type (mesh component, collection or geological
         * component)
         * @exception OpenGeodeException if the StratigraphicModel has no
         * component with this uuid (data error)
         */
        [[nodiscard]] const Component3D& component( const uuid& id ) const;

        [[nodiscard]] static constexpr std::string_view
            native_extension_static()
        {
            return "og_stgm";
        }

        /*!
         * Return the extension of the native file format of the model
         * (og_stgm); OpenGeode-Geosciences registers no reader nor writer for
         * it
         */
        [[nodiscard]] std::string_view native_extension() const
        {
            return native_extension_static();
        }

        /*!
         * Return the StratigraphicPoint3D of the vertex of the Block; the
         * vertex must be in its mesh
         */
        [[nodiscard]] StratigraphicPoint3D stratigraphic_coordinates(
            const Block3D& block, index_t vertex_id ) const;

        /*!
         * Return the StratigraphicPoint3D of the point, computed in the
         * polyhedron of the Block containing it, or std::nullopt if there is
         * none
         */
        [[nodiscard]] std::optional< StratigraphicPoint3D >
            stratigraphic_coordinates(
                const Block3D& block, const Point3D& geometric_point ) const;

        /*!
         * Return the StratigraphicPoint3D of the point, computed in the given
         * polyhedron of the Block; the polyhedron must be in its mesh
         */
        [[nodiscard]] StratigraphicPoint3D stratigraphic_coordinates(
            const Block3D& block,
            const Point3D& geometric_point,
            index_t polyhedron_id ) const;

        /*!
         * Return the geometric point of the StratigraphicPoint3D, computed in
         * the polyhedron of the Block containing it in the stratigraphic space,
         * or std::nullopt if there is none
         */
        [[nodiscard]] std::optional< Point3D > geometric_coordinates(
            const Block3D& block,
            const StratigraphicPoint3D& stratigraphic_point ) const;

        /*!
         * Return the geometric point of the StratigraphicPoint3D, computed in
         * the given polyhedron of the Block; the polyhedron must be in its mesh
         */
        [[nodiscard]] Point3D geometric_coordinates( const Block3D& block,
            const StratigraphicPoint3D& stratigraphic_point,
            index_t polyhedron_id ) const;

        /*!
         * Return the index of a polyhedron of the Block containing the
         * StratigraphicPoint3D in the stratigraphic space, or std::nullopt if
         * there is none
         */
        [[nodiscard]] std::optional< index_t >
            stratigraphic_containing_polyhedron( const Block3D& block,
                const StratigraphicPoint3D& stratigraphic_point ) const;

        /*!
         * Return the TriangulatedSurface3D of the Surface in the stratigraphic
         * space of the Block, whose polygons store the associated polyhedron
         * facet: one surface for a boundary of the Block, two (one per side)
         * for an internal Surface
         * @exception OpenGeodeException if the Surface is neither a boundary
         * nor an internal of the Block (data error)
         */
        [[nodiscard]] absl::
            InlinedVector< std::unique_ptr< TriangulatedSurface3D >, 2 >
            stratigraphic_surface(
                const Block3D& block, const Surface3D& surface ) const;

        /*!
         * Return the BoundingBox3D of the vertices of the tetrahedral Blocks in
         * the stratigraphic space
         */
        [[nodiscard]] BoundingBox3D stratigraphic_bounding_box() const;

        /*!
         * Return the uuid of the stratigraphic location attribute stored in the
         * vertex attribute manager of the meshes of the Blocks
         */
        [[nodiscard]] const uuid& stratigraphic_location_attribute_id() const;

    public:
        void initialize_stratigraphic_query_trees(
            StratigraphicModelBuilderKey );

        void instantiate_stratigraphic_location_on_blocks(
            StratigraphicModelBuilderKey );

        void set_stratigraphic_location( const Block3D& block,
            index_t vertex_id,
            stratigraphic_location_type value,
            StratigraphicModelBuilderKey );

    private:
        void do_set_implicit_value( const Block3D& block,
            index_t vertex_id,
            implicit_attribute_type value ) override;

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
} // namespace geode
