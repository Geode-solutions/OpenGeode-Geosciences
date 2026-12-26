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

#include <geode/geosciences/explicit/representation/core/detail/helpers.hpp>

#include <absl/container/flat_hash_set.h>

#include <geode/geosciences/explicit/mixin/core/embedded_well.hpp>
#include <geode/geosciences/explicit/mixin/core/fault.hpp>
#include <geode/geosciences/explicit/mixin/core/fault_block.hpp>
#include <geode/geosciences/explicit/mixin/core/horizon.hpp>
#include <geode/geosciences/explicit/mixin/core/stratigraphic_unit.hpp>
#include <geode/geosciences/explicit/representation/builder/cross_section_builder.hpp>
#include <geode/geosciences/explicit/representation/builder/structural_model_builder.hpp>
#include <geode/geosciences/explicit/representation/builder/well_builder.hpp>
#include <geode/geosciences/explicit/representation/core/cross_section.hpp>
#include <geode/geosciences/explicit/representation/core/structural_model.hpp>
#include <geode/geosciences/explicit/representation/core/well.hpp>

namespace
{
    template < typename CollectionRange, typename ItemsOf, typename AddItem >
    void copy_item_relations( const CollectionRange& initial_collections,
        const geode::BijectiveMapping< geode::uuid >& collection_mapping,
        const geode::GenericMapping< geode::uuid >& items_mapping,
        const ItemsOf& items_of,
        const AddItem& add_item )
    {
        for( const auto& initial_collection : initial_collections )
        {
            const auto& collection_id =
                collection_mapping.in2out( initial_collection.id() );
            absl::flat_hash_set< geode::uuid > added_items;
            for( const auto& initial_item : items_of( initial_collection ) )
            {
                if( !items_mapping.has_mapping_input( initial_item.id() ) )
                {
                    continue;
                }
                for( const auto& item_id :
                    items_mapping.in2out( initial_item.id() ) )
                {
                    if( added_items.emplace( item_id ).second )
                    {
                        add_item( item_id, collection_id );
                    }
                }
            }
        }
    }

    void copy_horizon_item_relations( const geode::CrossSection& initial_model,
        const geode::CrossSection& modified_model,
        geode::CrossSectionBuilder& builder,
        const geode::BijectiveMapping< geode::uuid >& horizon_mapping,
        const geode::GenericMapping< geode::uuid >& items_mapping )
    {
        copy_item_relations(
            initial_model.horizons(), horizon_mapping, items_mapping,
            [&initial_model]( const auto& collection ) {
                return initial_model.horizon_items( collection );
            },
            [&modified_model, &builder](
                const geode::uuid& item_id, const geode::uuid& collection_id ) {
                builder.add_line_in_horizon( modified_model.line( item_id ),
                    modified_model.horizon( collection_id ) );
            } );
    }
    void copy_horizon_item_relations(
        const geode::StructuralModel& initial_model,
        const geode::StructuralModel& modified_model,
        geode::StructuralModelBuilder& builder,
        const geode::BijectiveMapping< geode::uuid >& horizon_mapping,
        const geode::GenericMapping< geode::uuid >& items_mapping )
    {
        copy_item_relations(
            initial_model.horizons(), horizon_mapping, items_mapping,
            [&initial_model]( const auto& collection ) {
                return initial_model.horizon_items( collection );
            },
            [&modified_model, &builder](
                const geode::uuid& item_id, const geode::uuid& collection_id ) {
                builder.add_surface_in_horizon(
                    modified_model.surface( item_id ),
                    modified_model.horizon( collection_id ) );
            } );
    }

    void copy_fault_item_relations( const geode::CrossSection& initial_model,
        const geode::CrossSection& modified_model,
        geode::CrossSectionBuilder& builder,
        const geode::BijectiveMapping< geode::uuid >& fault_mapping,
        const geode::GenericMapping< geode::uuid >& items_mapping )
    {
        copy_item_relations(
            initial_model.faults(), fault_mapping, items_mapping,
            [&initial_model]( const auto& collection ) {
                return initial_model.fault_items( collection );
            },
            [&modified_model, &builder](
                const geode::uuid& item_id, const geode::uuid& collection_id ) {
                builder.add_line_in_fault( modified_model.line( item_id ),
                    modified_model.fault( collection_id ) );
            } );
    }

    void copy_fault_item_relations( const geode::StructuralModel& initial_model,
        const geode::StructuralModel& modified_model,
        geode::StructuralModelBuilder& builder,
        const geode::BijectiveMapping< geode::uuid >& fault_mapping,
        const geode::GenericMapping< geode::uuid >& items_mapping )
    {
        copy_item_relations(
            initial_model.faults(), fault_mapping, items_mapping,
            [&initial_model]( const auto& collection ) {
                return initial_model.fault_items( collection );
            },
            [&modified_model, &builder](
                const geode::uuid& item_id, const geode::uuid& collection_id ) {
                builder.add_surface_in_fault( modified_model.surface( item_id ),
                    modified_model.fault( collection_id ) );
            } );
    }

    void copy_stratigraphic_unit_item_relations(
        const geode::CrossSection& initial_model,
        const geode::CrossSection& modified_model,
        geode::CrossSectionBuilder& builder,
        const geode::BijectiveMapping< geode::uuid >&
            stratigraphic_unit_mapping,
        const geode::GenericMapping< geode::uuid >& items_mapping )
    {
        copy_item_relations(
            initial_model.stratigraphic_units(), stratigraphic_unit_mapping,
            items_mapping,
            [&initial_model]( const auto& collection ) {
                return initial_model.stratigraphic_unit_items( collection );
            },
            [&modified_model, &builder](
                const geode::uuid& item_id, const geode::uuid& collection_id ) {
                builder.add_surface_in_stratigraphic_unit(
                    modified_model.surface( item_id ),
                    modified_model.stratigraphic_unit( collection_id ) );
            } );
    }

    void copy_stratigraphic_unit_item_relations(
        const geode::StructuralModel& initial_model,
        const geode::StructuralModel& modified_model,
        geode::StructuralModelBuilder& builder,
        const geode::BijectiveMapping< geode::uuid >&
            stratigraphic_unit_mapping,
        const geode::GenericMapping< geode::uuid >& items_mapping )
    {
        copy_item_relations(
            initial_model.stratigraphic_units(), stratigraphic_unit_mapping,
            items_mapping,
            [&initial_model]( const auto& collection ) {
                return initial_model.stratigraphic_unit_items( collection );
            },
            [&modified_model, &builder](
                const geode::uuid& item_id, const geode::uuid& collection_id ) {
                builder.add_block_in_stratigraphic_unit(
                    modified_model.block( item_id ),
                    modified_model.stratigraphic_unit( collection_id ) );
            } );
    }

    void copy_fault_block_item_relations(
        const geode::CrossSection& initial_model,
        const geode::CrossSection& modified_model,
        geode::CrossSectionBuilder& builder,
        const geode::BijectiveMapping< geode::uuid >& fault_block_mapping,
        const geode::GenericMapping< geode::uuid >& items_mapping )
    {
        copy_item_relations(
            initial_model.fault_blocks(), fault_block_mapping, items_mapping,
            [&initial_model]( const auto& collection ) {
                return initial_model.fault_block_items( collection );
            },
            [&modified_model, &builder](
                const geode::uuid& item_id, const geode::uuid& collection_id ) {
                builder.add_surface_in_fault_block(
                    modified_model.surface( item_id ),
                    modified_model.fault_block( collection_id ) );
            } );
    }

    void copy_fault_block_item_relations(
        const geode::StructuralModel& initial_model,
        const geode::StructuralModel& modified_model,
        geode::StructuralModelBuilder& builder,
        const geode::BijectiveMapping< geode::uuid >& fault_block_mapping,
        const geode::GenericMapping< geode::uuid >& items_mapping )
    {
        copy_item_relations(
            initial_model.fault_blocks(), fault_block_mapping, items_mapping,
            [&initial_model]( const auto& collection ) {
                return initial_model.fault_block_items( collection );
            },
            [&modified_model, &builder](
                const geode::uuid& item_id, const geode::uuid& collection_id ) {
                builder.add_block_in_fault_block(
                    modified_model.block( item_id ),
                    modified_model.fault_block( collection_id ) );
            } );
    }

    void copy_embedded_well_item_relations(
        const geode::CrossSection& initial_model,
        const geode::CrossSection& modified_model,
        geode::CrossSectionBuilder& builder,
        const geode::BijectiveMapping< geode::uuid >& embedded_well_mapping,
        const geode::GenericMapping< geode::uuid >& items_mapping )
    {
        copy_item_relations(
            initial_model.embedded_wells(), embedded_well_mapping,
            items_mapping,
            [&initial_model]( const auto& collection ) {
                return initial_model.embedded_well_items( collection );
            },
            [&modified_model, &builder](
                const geode::uuid& item_id, const geode::uuid& collection_id ) {
                builder.add_line_in_embedded_well(
                    modified_model.line( item_id ),
                    modified_model.embedded_well( collection_id ) );
            } );
    }

    void copy_embedded_well_item_relations(
        const geode::StructuralModel& initial_model,
        const geode::StructuralModel& modified_model,
        geode::StructuralModelBuilder& builder,
        const geode::BijectiveMapping< geode::uuid >& embedded_well_mapping,
        const geode::GenericMapping< geode::uuid >& items_mapping )
    {
        copy_item_relations(
            initial_model.embedded_wells(), embedded_well_mapping,
            items_mapping,
            [&initial_model]( const auto& collection ) {
                return initial_model.embedded_well_items( collection );
            },
            [&modified_model, &builder](
                const geode::uuid& item_id, const geode::uuid& collection_id ) {
                builder.add_line_in_embedded_well(
                    modified_model.line( item_id ),
                    modified_model.embedded_well( collection_id ) );
            } );
    }

    void copy_horizon_item_relations( const geode::Well& initial_model,
        const geode::Well& modified_model,
        geode::WellBuilder& builder,
        const geode::BijectiveMapping< geode::uuid >& horizon_mapping,
        const geode::GenericMapping< geode::uuid >& items_mapping )
    {
        copy_item_relations(
            initial_model.horizons(), horizon_mapping, items_mapping,
            [&initial_model]( const auto& collection ) {
                return initial_model.horizon_items( collection );
            },
            [&modified_model, &builder](
                const geode::uuid& item_id, const geode::uuid& collection_id ) {
                builder.add_corner_in_horizon( modified_model.corner( item_id ),
                    modified_model.horizon( collection_id ) );
            } );
    }

    void copy_stratigraphic_unit_item_relations(
        const geode::Well& initial_model,
        const geode::Well& modified_model,
        geode::WellBuilder& builder,
        const geode::BijectiveMapping< geode::uuid >&
            stratigraphic_unit_mapping,
        const geode::GenericMapping< geode::uuid >& items_mapping )
    {
        copy_item_relations(
            initial_model.stratigraphic_units(), stratigraphic_unit_mapping,
            items_mapping,
            [&initial_model]( const auto& collection ) {
                return initial_model.stratigraphic_unit_items( collection );
            },
            [&modified_model, &builder](
                const geode::uuid& item_id, const geode::uuid& collection_id ) {
                builder.add_line_in_stratigraphic_unit(
                    modified_model.line( item_id ),
                    modified_model.stratigraphic_unit( collection_id ) );
            } );
    }

    template < typename Model >
    void copy_geological_relationships( const Model& initial_model,
        const Model& modified_model,
        typename Model::Builder& builder,
        const geode::ModelGenericMapping& component_mappings,
        const geode::ModelCopyMapping& geological_mappings );

    void copy_geological_relationships(
        const geode::CrossSection& initial_model,
        const geode::CrossSection& modified_model,
        geode::CrossSectionBuilder& builder,
        const geode::ModelGenericMapping& component_mappings,
        const geode::ModelCopyMapping& geological_mappings )
    {
        if( component_mappings.has_mapping_type(
                geode::Line2D::component_type_static() ) )
        {
            const auto& lines_mapping =
                component_mappings.at( geode::Line2D::component_type_static() );
            copy_horizon_item_relations( initial_model, modified_model, builder,
                geological_mappings.at(
                    geode::Horizon2D::component_type_static() ),
                lines_mapping );
            copy_fault_item_relations( initial_model, modified_model, builder,
                geological_mappings.at(
                    geode::Fault2D::component_type_static() ),
                lines_mapping );
            copy_embedded_well_item_relations( initial_model, modified_model,
                builder,
                geological_mappings.at(
                    geode::EmbeddedWell2D::component_type_static() ),
                lines_mapping );
        }
        if( component_mappings.has_mapping_type(
                geode::Surface2D::component_type_static() ) )
        {
            const auto& surfaces_mapping = component_mappings.at(
                geode::Surface2D::component_type_static() );
            copy_stratigraphic_unit_item_relations( initial_model,
                modified_model, builder,
                geological_mappings.at(
                    geode::StratigraphicUnit2D::component_type_static() ),
                surfaces_mapping );
            copy_fault_block_item_relations( initial_model, modified_model,
                builder,
                geological_mappings.at(
                    geode::FaultBlock2D::component_type_static() ),
                surfaces_mapping );
        }
    }

    void copy_geological_relationships(
        const geode::StructuralModel& initial_model,
        const geode::StructuralModel& modified_model,
        geode::StructuralModelBuilder& builder,
        const geode::ModelGenericMapping& component_mappings,
        const geode::ModelCopyMapping& geological_mappings )
    {
        if( component_mappings.has_mapping_type(
                geode::Line3D::component_type_static() ) )
        {
            copy_embedded_well_item_relations( initial_model, modified_model,
                builder,
                geological_mappings.at(
                    geode::EmbeddedWell3D::component_type_static() ),
                component_mappings.at(
                    geode::Line3D::component_type_static() ) );
        }
        if( component_mappings.has_mapping_type(
                geode::Surface3D::component_type_static() ) )
        {
            const auto& surfaces_mapping = component_mappings.at(
                geode::Surface3D::component_type_static() );
            copy_horizon_item_relations( initial_model, modified_model, builder,
                geological_mappings.at(
                    geode::Horizon3D::component_type_static() ),
                surfaces_mapping );
            copy_fault_item_relations( initial_model, modified_model, builder,
                geological_mappings.at(
                    geode::Fault3D::component_type_static() ),
                surfaces_mapping );
        }
        if( component_mappings.has_mapping_type(
                geode::Block3D::component_type_static() ) )
        {
            const auto& blocks_mapping = component_mappings.at(
                geode::Block3D::component_type_static() );
            copy_stratigraphic_unit_item_relations( initial_model,
                modified_model, builder,
                geological_mappings.at(
                    geode::StratigraphicUnit3D::component_type_static() ),
                blocks_mapping );
            copy_fault_block_item_relations( initial_model, modified_model,
                builder,
                geological_mappings.at(
                    geode::FaultBlock3D::component_type_static() ),
                blocks_mapping );
        }
    }

    void copy_geological_relationships( const geode::Well& initial_model,
        const geode::Well& modified_model,
        geode::WellBuilder& builder,
        const geode::ModelGenericMapping& component_mappings,
        const geode::ModelCopyMapping& geological_mappings )
    {
        if( component_mappings.has_mapping_type(
                geode::Corner1D::component_type_static() ) )
        {
            copy_horizon_item_relations( initial_model, modified_model, builder,
                geological_mappings.at(
                    geode::Horizon1D::component_type_static() ),
                component_mappings.at(
                    geode::Corner1D::component_type_static() ) );
        }
        if( component_mappings.has_mapping_type(
                geode::Line1D::component_type_static() ) )
        {
            copy_stratigraphic_unit_item_relations( initial_model,
                modified_model, builder,
                geological_mappings.at(
                    geode::StratigraphicUnit1D::component_type_static() ),
                component_mappings.at(
                    geode::Line1D::component_type_static() ) );
        }
    }

    void add_geological_component_mapping(
        const geode::ModelCopyMapping& geological_mappings,
        geode::ModelGenericMapping& component_mappings,
        const geode::ComponentType& type )
    {
        if( !geological_mappings.has_mapping_type( type ) )
        {
            return;
        }
        auto& component_mapping = component_mappings[type];
        for( const auto& in2out : geological_mappings.at( type ).in2out_map() )
        {
            component_mapping.map( in2out.first, in2out.second );
        }
    }
} // namespace

namespace geode
{
    namespace detail
    {
        template < typename Model >
        ModelCopyMapping transfer_geological_information(
            const Model& initial_model,
            const Model& modified_model,
            typename Model::Builder& model_builder,
            const ModelGenericMapping& components_mappings )
        {
            ModelCopyMapping geological_mappings;
            detail::add_geology_clone_mapping< Model >(
                geological_mappings, initial_model );
            model_builder.copy_geological_components(
                geological_mappings, initial_model );
            copy_geological_relationships( initial_model, modified_model,
                model_builder, components_mappings, geological_mappings );
            return geological_mappings;
        }

        template < index_t dimension >
        void add_geological_components_mappings(
            const ModelCopyMapping& geological_mappings,
            ModelGenericMapping& component_mappings )
        {
            add_geological_component_mapping( geological_mappings,
                component_mappings,
                Horizon< dimension >::component_type_static() );
            if constexpr( dimension > 1 )
            {
                add_geological_component_mapping( geological_mappings,
                    component_mappings,
                    Fault< dimension >::component_type_static() );
                add_geological_component_mapping( geological_mappings,
                    component_mappings,
                    FaultBlock< dimension >::component_type_static() );
                add_geological_component_mapping( geological_mappings,
                    component_mappings,
                    EmbeddedWell< dimension >::component_type_static() );
            }
            add_geological_component_mapping( geological_mappings,
                component_mappings,
                StratigraphicUnit< dimension >::component_type_static() );
        }

        template ModelCopyMapping opengeode_geosciences_explicit_api
            transfer_geological_information( const CrossSection&,
                const CrossSection&,
                CrossSectionBuilder&,
                const ModelGenericMapping& );
        template ModelCopyMapping opengeode_geosciences_explicit_api
            transfer_geological_information( const StructuralModel&,
                const StructuralModel&,
                StructuralModelBuilder&,
                const ModelGenericMapping& );

        template ModelCopyMapping opengeode_geosciences_explicit_api
            transfer_geological_information( const Well&,
                const Well&,
                WellBuilder&,
                const ModelGenericMapping& );

        template void opengeode_geosciences_explicit_api
            add_geological_components_mappings< 1 >(
                const ModelCopyMapping&, ModelGenericMapping& );
        template void opengeode_geosciences_explicit_api
            add_geological_components_mappings< 2 >(
                const ModelCopyMapping&, ModelGenericMapping& );
        template void opengeode_geosciences_explicit_api
            add_geological_components_mappings< 3 >(
                const ModelCopyMapping&, ModelGenericMapping& );
    } // namespace detail
} // namespace geode
