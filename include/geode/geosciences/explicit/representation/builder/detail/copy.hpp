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

#include <absl/container/flat_hash_map.h>

#include <geode/basic/mapping.hpp>
#include <geode/basic/range.hpp>
#include <geode/basic/uuid.hpp>

namespace geode
{
    namespace detail
    {
        using Mapping = BijectiveMapping< uuid >;
        template < typename ModelFrom, typename ModelTo >
        void copy_faults( const ModelFrom& from,
            const ModelTo& model_to,
            typename ModelTo::Builder& builder_to,
            Mapping& mapping )
        {
            for( const auto& fault : from.faults() )
            {
                if( mapping.has_mapping_input( fault.id() ) )
                {
                    const auto& fault_id = mapping.in2out( fault.id() );
                    builder_to.add_fault( fault_id );
                    if( const auto name = fault.name() )
                    {
                        builder_to.set_fault_name(
                            model_to.fault( fault_id ), name.value() );
                    }
                    builder_to.set_fault_active(
                        model_to.fault( fault_id ), fault.is_active() );
                    builder_to.set_fault_type(
                        model_to.fault( fault_id ), fault.type() );
                }
                else
                {
                    const auto& fault_id = builder_to.add_fault();
                    if( const auto name = fault.name() )
                    {
                        builder_to.set_fault_name(
                            model_to.fault( fault_id ), name.value() );
                    }
                    builder_to.set_fault_active(
                        model_to.fault( fault_id ), fault.is_active() );
                    builder_to.set_fault_type(
                        model_to.fault( fault_id ), fault.type() );
                    mapping.map( fault.id(), fault_id );
                }
            }
        }

        template < typename ModelFrom, typename ModelTo >
        void copy_horizons( const ModelFrom& from,
            const ModelTo& model_to,
            typename ModelTo::Builder& builder_to,
            Mapping& mapping )
        {
            for( const auto& horizon : from.horizons() )
            {
                if( mapping.has_mapping_input( horizon.id() ) )
                {
                    const auto& horizon_id = mapping.in2out( horizon.id() );
                    builder_to.add_horizon( horizon_id );
                    if( const auto name = horizon.name() )
                    {
                        builder_to.set_horizon_name(
                            model_to.horizon( horizon_id ), name.value() );
                    }
                    builder_to.set_horizon_active(
                        model_to.horizon( horizon_id ), horizon.is_active() );
                    builder_to.set_horizon_contact_type(
                        model_to.horizon( horizon_id ),
                        horizon.contact_type() );
                }
                else
                {
                    const auto& horizon_id = builder_to.add_horizon();
                    mapping.map( horizon.id(), horizon_id );
                    if( const auto name = horizon.name() )
                    {
                        builder_to.set_horizon_name(
                            model_to.horizon( horizon_id ), name.value() );
                    }
                    builder_to.set_horizon_active(
                        model_to.horizon( horizon_id ), horizon.is_active() );
                    builder_to.set_horizon_contact_type(
                        model_to.horizon( horizon_id ),
                        horizon.contact_type() );
                }
            }
        }

        template < typename ModelFrom, typename ModelTo >
        void copy_fault_blocks( const ModelFrom& from,
            const ModelTo& model_to,
            typename ModelTo::Builder& builder_to,
            Mapping& mapping )
        {
            for( const auto& fault_block : from.fault_blocks() )
            {
                if( mapping.has_mapping_input( fault_block.id() ) )
                {
                    const auto& fault_block_id =
                        mapping.in2out( fault_block.id() );
                    builder_to.add_fault_block( fault_block_id );
                    if( const auto name = fault_block.name() )
                    {
                        builder_to.set_fault_block_name(
                            model_to.fault_block( fault_block_id ),
                            name.value() );
                    }
                    builder_to.set_fault_block_active(
                        model_to.fault_block( fault_block_id ),
                        fault_block.is_active() );
                }
                else
                {
                    const auto& fault_block_id = builder_to.add_fault_block();
                    if( const auto name = fault_block.name() )
                    {
                        builder_to.set_fault_block_name(
                            model_to.fault_block( fault_block_id ),
                            name.value() );
                    }
                    builder_to.set_fault_block_active(
                        model_to.fault_block( fault_block_id ),
                        fault_block.is_active() );
                    mapping.map( fault_block.id(), fault_block_id );
                }
            }
        }

        template < typename ModelFrom, typename ModelTo >
        void copy_stratigraphic_units( const ModelFrom& from,
            const ModelTo& model_to,
            typename ModelTo::Builder& builder_to,
            Mapping& mapping )
        {
            for( const auto& stratigraphic_unit : from.stratigraphic_units() )
            {
                if( mapping.has_mapping_input( stratigraphic_unit.id() ) )
                {
                    const auto& stratigraphic_unit_id =
                        mapping.in2out( stratigraphic_unit.id() );
                    builder_to.add_stratigraphic_unit( stratigraphic_unit_id );
                    if( const auto name = stratigraphic_unit.name() )
                    {
                        builder_to.set_stratigraphic_unit_name(
                            model_to.stratigraphic_unit(
                                stratigraphic_unit_id ),
                            name.value() );
                    }
                    builder_to.set_stratigraphic_unit_active(
                        model_to.stratigraphic_unit( stratigraphic_unit_id ),
                        stratigraphic_unit.is_active() );
                }
                else
                {
                    const auto& stratigraphic_unit_id =
                        builder_to.add_stratigraphic_unit();
                    mapping.map(
                        stratigraphic_unit.id(), stratigraphic_unit_id );
                    if( const auto name = stratigraphic_unit.name() )
                    {
                        builder_to.set_stratigraphic_unit_name(
                            model_to.stratigraphic_unit(
                                stratigraphic_unit_id ),
                            name.value() );
                    }
                    builder_to.set_stratigraphic_unit_active(
                        model_to.stratigraphic_unit( stratigraphic_unit_id ),
                        stratigraphic_unit.is_active() );
                }
            }
        }

        template < typename ModelFrom, typename ModelTo >
        void copy_embedded_wells( const ModelFrom& from,
            const ModelTo& model_to,
            typename ModelTo::Builder& builder_to,
            Mapping& mapping )
        {
            for( const auto& embedded_well : from.embedded_wells() )
            {
                if( mapping.has_mapping_input( embedded_well.id() ) )
                {
                    const auto& embedded_well_id =
                        mapping.in2out( embedded_well.id() );
                    builder_to.add_embedded_well( embedded_well_id );
                    if( const auto name = embedded_well.name() )
                    {
                        builder_to.set_embedded_well_name(
                            model_to.embedded_well( embedded_well_id ),
                            name.value() );
                    }
                    builder_to.set_embedded_well_active(
                        model_to.embedded_well( embedded_well_id ),
                        embedded_well.is_active() );
                }
                else
                {
                    const auto& embedded_well_id =
                        builder_to.add_embedded_well();
                    if( const auto name = embedded_well.name() )
                    {
                        builder_to.set_embedded_well_name(
                            model_to.embedded_well( embedded_well_id ),
                            name.value() );
                    }
                    builder_to.set_embedded_well_active(
                        model_to.embedded_well( embedded_well_id ),
                        embedded_well.is_active() );
                    mapping.map( embedded_well.id(), embedded_well_id );
                }
            }
        }

        template < typename ModelFrom,
            typename CollectionRangeFrom,
            typename BuilderTo >
        void copy_collection_item_relationships( const ModelFrom& from,
            const CollectionRangeFrom& collection_range_from,
            const Mapping& collection_mapping,
            const Mapping& item_mapping,
            BuilderTo& builder_to )
        {
            for( const auto& collection_from : collection_range_from )
            {
                const auto& collection_to_id =
                    collection_mapping.in2out( collection_from.id() );
                for( const auto& item_from :
                    from.items( collection_from.id() ) )
                {
                    builder_to.add_item_in_collection(
                        item_mapping.in2out( item_from.id() ),
                        collection_to_id );
                }
            }
        }

    } // namespace detail
} // namespace geode
