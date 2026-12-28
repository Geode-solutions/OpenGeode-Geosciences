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

#include <geode/geosciences/explicit/representation/core/detail/clone.hpp>

#include <geode/geosciences/explicit/mixin/core/embedded_well.hpp>
#include <geode/geosciences/explicit/mixin/core/fault.hpp>
#include <geode/geosciences/explicit/mixin/core/fault_block.hpp>
#include <geode/geosciences/explicit/mixin/core/horizon.hpp>
#include <geode/geosciences/explicit/mixin/core/stratigraphic_unit.hpp>
#include <geode/geosciences/explicit/representation/core/cross_section.hpp>
#include <geode/geosciences/explicit/representation/core/structural_model.hpp>
#include <geode/geosciences/explicit/representation/core/well.hpp>

namespace
{
    template < typename Model >
    void add_faults_clone_mapping(
        const Model& model, geode::BijectiveMapping< geode::uuid >& mapping )
    {
        for( const auto& fault : model.faults() )
        {
            if( !mapping.has_mapping_input( fault.id() ) )
            {
                mapping.map( fault.id(), fault.id() );
            }
        }
    }

    template < typename Model >
    void add_fault_blocks_clone_mapping(
        const Model& model, geode::BijectiveMapping< geode::uuid >& mapping )
    {
        for( const auto& fault_block : model.fault_blocks() )
        {
            if( !mapping.has_mapping_input( fault_block.id() ) )
            {
                mapping.map( fault_block.id(), fault_block.id() );
            }
        }
    }

    template < typename Model >
    void add_embedded_wells_clone_mapping(
        const Model& model, geode::BijectiveMapping< geode::uuid >& mapping )
    {
        for( const auto& embedded_well : model.embedded_wells() )
        {
            if( !mapping.has_mapping_input( embedded_well.id() ) )
            {
                mapping.map( embedded_well.id(), embedded_well.id() );
            }
        }
    }

    template < typename Model >
    void add_stack_geology_clone_mapping(
        geode::ModelCopyMapping& clone_mapping, const Model& model )
    {
        geode::detail::add_horizons_clone_mapping( model,
            clone_mapping
                [geode::Horizon< Model::dim >::component_type_static()] );
        geode::detail::add_stratigraphic_units_clone_mapping(
            model, clone_mapping[geode::StratigraphicUnit<
                       Model::dim >::component_type_static()] );
    }

    template < typename Model >
    void add_faults_geology_clone_mapping(
        geode::ModelCopyMapping& clone_mapping, const Model& model )
    {
        add_faults_clone_mapping( model,
            clone_mapping
                [geode::Fault< Model::dim >::component_type_static()] );
        add_fault_blocks_clone_mapping( model,
            clone_mapping
                [geode::FaultBlock< Model::dim >::component_type_static()] );
    }
} // namespace

namespace geode
{
    namespace detail
    {
        template < typename Model >
        void add_geology_clone_mapping(
            ModelCopyMapping& clone_mapping, const Model& model )
        {
            add_stack_geology_clone_mapping( clone_mapping, model );
            if constexpr( Model::dim > 1 )
            {
                add_faults_geology_clone_mapping( clone_mapping, model );
                add_embedded_wells_clone_mapping( model,
                    clone_mapping
                        [EmbeddedWell< Model::dim >::component_type_static()] );
            }
        }

        template void opengeode_geosciences_explicit_api
            add_geology_clone_mapping( ModelCopyMapping&, const CrossSection& );

        template void opengeode_geosciences_explicit_api
            add_geology_clone_mapping(
                ModelCopyMapping&, const StructuralModel& );

        template void opengeode_geosciences_explicit_api
            add_geology_clone_mapping( ModelCopyMapping&, const Well& );
    } // namespace detail
} // namespace geode
