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

#include <geode/model/representation/builder/brep_builder.hpp>

#include <geode/geosciences/explicit/mixin/builder/embedded_wells_builder.hpp>
#include <geode/geosciences/explicit/mixin/builder/fault_blocks_builder.hpp>
#include <geode/geosciences/explicit/mixin/builder/faults_builder.hpp>
#include <geode/geosciences/explicit/mixin/builder/horizons_builder.hpp>
#include <geode/geosciences/explicit/mixin/builder/stratigraphic_units_builder.hpp>
#include <geode/geosciences/explicit/mixin/core/embedded_well.hpp>
#include <geode/geosciences/explicit/mixin/core/embedded_wells.hpp>
#include <geode/geosciences/explicit/mixin/core/fault.hpp>
#include <geode/geosciences/explicit/mixin/core/fault_block.hpp>
#include <geode/geosciences/explicit/mixin/core/fault_blocks.hpp>
#include <geode/geosciences/explicit/mixin/core/faults.hpp>
#include <geode/geosciences/explicit/mixin/core/horizon.hpp>
#include <geode/geosciences/explicit/mixin/core/horizons.hpp>
#include <geode/geosciences/explicit/mixin/core/stratigraphic_unit.hpp>
#include <geode/geosciences/explicit/mixin/core/stratigraphic_units.hpp>

namespace geode
{
    class StructuralModel;
} // namespace geode

namespace geode
{
    /*!
     * Builder of a StructuralModel: the only way to modify it. It also inherits
     * the methods of BRepBuilder and of the builders of the geological
     * components
     */
    class opengeode_geosciences_explicit_api StructuralModelBuilder
        : public BRepBuilder,
          public FaultsBuilder3D,
          public HorizonsBuilder3D,
          public FaultBlocksBuilder3D,
          public StratigraphicUnitsBuilder3D,
          public EmbeddedWellsBuilder3D
    {
        OPENGEODE_DISABLE_COPY_AND_MOVE( StructuralModelBuilder );

    public:
        /*!
         * Build a builder of the model
         */
        explicit StructuralModelBuilder( StructuralModel& structural_model );

        /*!
         * Copy the components, relationships, unique vertices, geometry,
         * geological components and physical properties of the given
         * StructuralModel into the empty StructuralModel, and return the
         * ModelCopyMapping from its uuids to the new ones. Its name is copied
         * too if it has one
         * @exception OpenGeodeException if the StructuralModel is not empty
         * (data error): use ModelConcatener to add to a non-empty
         * StructuralModel
         */
        ModelCopyMapping copy( const StructuralModel& structural_model );

        void copy_geological_components( ModelCopyMapping& mapping,
            const StructuralModel& structural_model );

        /*!
         * Create a Fault without type (no_type), add it to the model and return
         * its uuid
         */
        [[nodiscard]] const uuid& add_fault();

        /*!
         * Create a Fault of the given FAULT_TYPE, add it to the model and
         * return its uuid
         */
        [[nodiscard]] const uuid& add_fault(
            typename Fault3D::FAULT_TYPE type );

        /*!
         * Create a Fault without type (no_type) with the given uuid and add it
         * to the model
         */
        void add_fault( const uuid& fault_id );

        /*!
         * Create a Fault of the given FAULT_TYPE with the given uuid and add it
         * to the model
         */
        void add_fault(
            const uuid& fault_id, typename Fault3D::FAULT_TYPE type );

        /*!
         * Add the Surface to the Fault: item-collection relation. Return the
         * index of the relation; if the two components are already related, log
         * a warning and return the index of the existing relation, left
         * unchanged
         */
        index_t add_surface_in_fault(
            const Surface3D& surface, const Fault3D& fault );

        /*!
         * Remove the Fault and its relationships; its items are kept
         */
        void remove_fault( const Fault3D& fault );

        /*!
         * Create a conformal Horizon, add it to the model and return its uuid
         */
        [[nodiscard]] const uuid& add_horizon();

        /*!
         * Create a Horizon of the given CONTACT_TYPE, add it to the model and
         * return its uuid
         */
        [[nodiscard]] const uuid& add_horizon(
            typename Horizon3D::CONTACT_TYPE contact_type );

        /*!
         * Create a conformal Horizon with the given uuid and add it to the
         * model
         */
        void add_horizon( const uuid& horizon_id );

        /*!
         * Create a Horizon of the given CONTACT_TYPE with the given uuid and
         * add it to the model
         */
        void add_horizon( const uuid& horizon_id,
            typename Horizon3D::CONTACT_TYPE contact_type );

        /*!
         * Add the Surface to the Horizon: item-collection relation. Return the
         * index of the relation; if the two components are already related, log
         * a warning and return the index of the existing relation, left
         * unchanged
         */
        index_t add_surface_in_horizon(
            const Surface3D& surface, const Horizon3D& horizon );

        /*!
         * Remove the Horizon and its relationships; its items are kept
         */
        void remove_horizon( const Horizon3D& horizon );

        /*!
         * Create a FaultBlock, add it to the model and return its uuid
         */
        [[nodiscard]] const uuid& add_fault_block();

        /*!
         * Create a FaultBlock with the given uuid and add it to the model
         */
        void add_fault_block( const uuid& fault_block_id );

        /*!
         * Add the Block to the FaultBlock: item-collection relation. Return the
         * index of the relation; if the two components are already related, log
         * a warning and return the index of the existing relation, left
         * unchanged
         */
        index_t add_block_in_fault_block(
            const Block3D& block, const FaultBlock3D& fault_block );

        /*!
         * Remove the FaultBlock and its relationships; its items are kept
         */
        void remove_fault_block( const FaultBlock3D& fault_block );

        /*!
         * Create a StratigraphicUnit, add it to the model and return its uuid
         */
        [[nodiscard]] const uuid& add_stratigraphic_unit();

        /*!
         * Create a StratigraphicUnit with the given uuid and add it to the
         * model
         */
        void add_stratigraphic_unit( const uuid& stratigraphic_unit_id );

        /*!
         * Add the Block to the StratigraphicUnit: item-collection relation.
         * Return the index of the relation; if the two components are already
         * related, log a warning and return the index of the existing relation,
         * left unchanged
         */
        index_t add_block_in_stratigraphic_unit( const Block3D& block,
            const StratigraphicUnit3D& stratigraphic_unit );

        /*!
         * Remove the StratigraphicUnit and its relationships; its items are
         * kept
         */
        void remove_stratigraphic_unit(
            const StratigraphicUnit3D& stratigraphic_unit );

        /*!
         * Create an EmbeddedWell, add it to the model and return its uuid
         */
        [[nodiscard]] const uuid& add_embedded_well();

        /*!
         * Create an EmbeddedWell with the given uuid and add it to the model
         */
        void add_embedded_well( const uuid& embedded_well_id );

        /*!
         * Add the Line to the EmbeddedWell: item-collection relation. Return
         * the index of the relation; if the two components are already related,
         * log a warning and return the index of the existing relation, left
         * unchanged
         */
        index_t add_line_in_embedded_well(
            const Line3D& line, const EmbeddedWell3D& embedded_well );

        /*!
         * Remove the EmbeddedWell and its relationships; its items are kept
         */
        void remove_embedded_well( const EmbeddedWell3D& embedded_well );

    private:
        StructuralModel& structural_model_;
    };
} // namespace geode
