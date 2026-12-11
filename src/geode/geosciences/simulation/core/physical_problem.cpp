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

#include <geode/geosciences/simulation/core/physical_problem.hpp>

#include <array>
#include <bitsery/traits/array.h>
#include <bitsery/traits/string.h>
#include <bitsery/traits/vector.h>
#include <utility>
#include <vector>

#include <bitsery/ext/std_map.h>
#include <bitsery/ext/std_optional.h>
#include <bitsery/ext/std_smart_ptr.h>

#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/growable.hpp>
#include <geode/basic/pimpl_impl.hpp>
#include <geode/basic/uuid.hpp>

#include <geode/geosciences/simulation/builder/physical_problem_builder.hpp>
#include <geode/geosciences/simulation/core/flow_model.hpp>
#include <geode/geosciences/simulation/core/fluid.hpp>
#include <geode/geosciences/simulation/core/heat_source.hpp>
#include <geode/geosciences/simulation/core/initial_condition.hpp>
#include <geode/geosciences/simulation/core/material.hpp>
#include <geode/geosciences/simulation/core/saturation_functions.hpp>
#include <geode/geosciences/simulation/core/schedule.hpp>
#include <geode/geosciences/simulation/core/solver_options.hpp>
#include <geode/geosciences/simulation/core/source_term.hpp>
#include <geode/geosciences/simulation/core/thermal_parameters.hpp>

namespace
{
    template < typename Items >
    const typename Items::mapped_type& find_item(
        const Items& items, const geode::uuid& item_id, std::string_view kind )
    {
        const auto item = items.find( item_id );
        geode::OpenGeodeGeosciencesSimulationException::check_exception(
            item != items.end(), nullptr, geode::OpenGeodeException::TYPE::data,
            "[PhysicalProblem] No ", kind, " with id ", item_id.string() );
        return item->second;
    }

    template < typename Items >
    geode::uuid add_item( Items& items, typename Items::mapped_type item )
    {
        geode::uuid item_id;
        items.emplace( item_id, std::move( item ) );
        return item_id;
    }

    template < typename Items >
    void remove_item(
        Items& items, const geode::uuid& item_id, std::string_view kind )
    {
        geode::OpenGeodeGeosciencesSimulationException::check_exception(
            items.erase( item_id ) == 1, nullptr,
            geode::OpenGeodeException::TYPE::data, "[PhysicalProblem] No ",
            kind, " with id ", item_id.string() );
    }

    // Items of the files written before the items had ids
    struct LegacyItems
    {
        std::vector< geode::Material > materials;
        std::vector< std::shared_ptr< geode::InitialCondition > >
            initial_conditions;
        std::vector< geode::SourceTerm > source_terms;
        std::vector< geode::HeatSource > heat_sources;
    };
} // namespace

namespace geode
{
    class PhysicalProblem::Impl
    {
        friend class bitsery::Access;

    public:
        [[nodiscard]] const std::optional< uuid >& model_id() const
        {
            return model_id_;
        }

        void set_model_id( const uuid& model_id )
        {
            model_id_ = model_id;
        }

        [[nodiscard]] bool has_flow() const
        {
            return static_cast< bool >( flow_ );
        }

        [[nodiscard]] const FlowModel& flow() const
        {
            OpenGeodeGeosciencesSimulationException::check_exception(
                has_flow(), nullptr, OpenGeodeException::TYPE::data,
                "[PhysicalProblem::flow] No flow model is defined" );
            return *flow_;
        }

        [[nodiscard]] std::shared_ptr< const FlowModel > shared_flow() const
        {
            OpenGeodeGeosciencesSimulationException::check_exception(
                has_flow(), nullptr, OpenGeodeException::TYPE::data,
                "[PhysicalProblem::shared_flow] No flow model is defined" );
            return flow_;
        }

        [[nodiscard]] const FluidModel& fluid() const
        {
            return flow().fluid();
        }

        [[nodiscard]] std::shared_ptr< const FluidModel > shared_fluid() const
        {
            return shared_flow()->shared_fluid();
        }

        void set_flow( std::shared_ptr< FlowModel > flow )
        {
            flow_ = std::move( flow );
        }

        [[nodiscard]] const std::optional< ThermalParameters >& thermal() const
        {
            return thermal_;
        }

        void set_thermal( const ThermalParameters& thermal )
        {
            thermal_ = thermal;
        }

        [[nodiscard]] const std::optional< SolidMechanics >&
            solid_mechanics() const
        {
            return solid_mechanics_;
        }

        void set_solid_mechanics( const SolidMechanics& mechanics )
        {
            solid_mechanics_ = mechanics;
        }

        void remove_solid_mechanics()
        {
            solid_mechanics_.reset();
        }

        [[nodiscard]] const absl::linked_hash_map< uuid, Material >&
            materials() const
        {
            return materials_;
        }

        [[nodiscard]] const Material& material( const uuid& material_id ) const
        {
            return find_item( materials_, material_id, "material" );
        }

        [[nodiscard]] uuid add_material( Material material )
        {
            return add_item( materials_, std::move( material ) );
        }

        void set_material( const uuid& material_id, Material material )
        {
            const auto item = materials_.find( material_id );
            OpenGeodeGeosciencesSimulationException::check_exception(
                item != materials_.end(), nullptr,
                OpenGeodeException::TYPE::data,
                "[PhysicalProblem] No material with id ",
                material_id.string() );
            item->second = std::move( material );
        }

        void remove_material( const uuid& material_id )
        {
            remove_item( materials_, material_id, "material" );
        }

        [[nodiscard]] const absl::linked_hash_map< uuid,
            std::shared_ptr< const InitialCondition > >&
            initial_conditions() const
        {
            return initial_conditions_;
        }

        [[nodiscard]] const InitialCondition& initial_condition(
            const uuid& initial_condition_id ) const
        {
            return *find_item( initial_conditions_, initial_condition_id,
                "initial condition" );
        }

        [[nodiscard]] uuid add_initial_condition(
            std::shared_ptr< const InitialCondition > initial_condition )
        {
            return add_item(
                initial_conditions_, std::move( initial_condition ) );
        }

        void remove_initial_condition( const uuid& initial_condition_id )
        {
            remove_item( initial_conditions_, initial_condition_id,
                "initial condition" );
        }

        [[nodiscard]] const absl::linked_hash_map< uuid, SourceTerm >&
            source_terms() const
        {
            return source_terms_;
        }

        [[nodiscard]] const SourceTerm& source_term(
            const uuid& source_term_id ) const
        {
            return find_item( source_terms_, source_term_id, "source term" );
        }

        [[nodiscard]] uuid add_source_term( SourceTerm source_term )
        {
            return add_item( source_terms_, std::move( source_term ) );
        }

        void remove_source_term( const uuid& source_term_id )
        {
            remove_item( source_terms_, source_term_id, "source term" );
        }

        [[nodiscard]] const absl::linked_hash_map< uuid, HeatSource >&
            heat_sources() const
        {
            return heat_sources_;
        }

        [[nodiscard]] const HeatSource& heat_source(
            const uuid& heat_source_id ) const
        {
            return find_item( heat_sources_, heat_source_id, "heat source" );
        }

        [[nodiscard]] uuid add_heat_source( HeatSource heat_source )
        {
            return add_item( heat_sources_, std::move( heat_source ) );
        }

        void remove_heat_source( const uuid& heat_source_id )
        {
            remove_item( heat_sources_, heat_source_id, "heat source" );
        }

        [[nodiscard]] const Schedule& schedule() const
        {
            return schedule_;
        }

        void set_schedule( const Schedule& schedule )
        {
            schedule_ = schedule;
        }

        [[nodiscard]] const OutputSettings& output() const
        {
            return output_;
        }

        void set_output( OutputSettings output )
        {
            output_ = std::move( output );
        }

        [[nodiscard]] const Vector3D& gravity() const
        {
            return gravity_;
        }

        void set_gravity( const Vector3D& gravity )
        {
            gravity_ = gravity;
        }

        [[nodiscard]] const SolverOptions& solver_options() const
        {
            return solver_options_;
        }

        void set_solver_option( std::string_view simulator,
            std::string_view key,
            std::string_view value )
        {
            solver_options_.set( simulator, key, value );
        }

    private:
        template < typename Archive >
        void serialize( Archive& archive )
        {
            archive.ext( *this,
                Growable< Archive, Impl >{
                    { []( Archive& local_archive, Impl& impl ) {
                         LegacyItems legacy;
                         impl.serialize_legacy_members( local_archive, legacy );
                         impl.set_legacy_items( std::move( legacy ) );
                     },
                        []( Archive& local_archive, Impl& impl ) {
                            LegacyItems legacy;
                            impl.serialize_legacy_members(
                                local_archive, legacy );
                            impl.serialize_solid_mechanics( local_archive );
                            impl.set_legacy_items( std::move( legacy ) );
                        },
                        []( Archive& local_archive, Impl& impl ) {
                            LegacyItems legacy;
                            impl.serialize_legacy_members(
                                local_archive, legacy );
                            impl.serialize_solid_mechanics( local_archive );
                            local_archive.container( legacy.heat_sources,
                                legacy.heat_sources.max_size(),
                                []( Archive& source_archive,
                                    HeatSource& heat_source ) {
                                    source_archive.object( heat_source );
                                } );
                            impl.set_legacy_items( std::move( legacy ) );
                        },
                        []( Archive& local_archive, Impl& impl ) {
                            impl.serialize_definition( local_archive );
                            impl.serialize_settings( local_archive );
                            impl.serialize_solid_mechanics( local_archive );
                            impl.serialize_items( local_archive );
                        } } } );
        }

        template < typename Archive >
        void serialize_solid_mechanics( Archive& local_archive )
        {
            local_archive.ext( solid_mechanics_, bitsery::ext::StdOptional{},
                []( Archive& mechanics_archive, SolidMechanics& mechanics ) {
                    mechanics_archive.object( mechanics );
                } );
        }

        template < typename Archive >
        void serialize_definition( Archive& local_archive )
        {
            local_archive.ext( model_id_, bitsery::ext::StdOptional{},
                []( Archive& id_archive, uuid& recorded_model_id ) {
                    id_archive.object( recorded_model_id );
                } );
            local_archive.ext( flow_, bitsery::ext::StdSmartPtr{} );
            local_archive.ext( thermal_, bitsery::ext::StdOptional{},
                []( Archive& thermal_archive,
                    ThermalParameters& thermal_parameters ) {
                    thermal_archive.object( thermal_parameters );
                } );
        }

        template < typename Archive >
        void serialize_settings( Archive& local_archive )
        {
            local_archive.object( schedule_ );
            local_archive.object( output_ );
            std::array< double, 3 > gravity{ gravity_.value( 0 ),
                gravity_.value( 1 ), gravity_.value( 2 ) };
            local_archive.container8b( gravity );
            gravity_ = Vector3D{ gravity };
            local_archive.object( solver_options_ );
        }

        template < typename Archive >
        void serialize_items( Archive& local_archive )
        {
            local_archive.ext( materials_,
                bitsery::ext::StdMap{ materials_.max_size() },
                []( Archive& item_archive, uuid& material_id,
                    Material& material ) {
                    item_archive.object( material_id );
                    item_archive.object( material );
                } );
            local_archive.ext( initial_conditions_,
                bitsery::ext::StdMap{ initial_conditions_.max_size() },
                []( Archive& item_archive, uuid& condition_id,
                    std::shared_ptr< const InitialCondition >& condition ) {
                    item_archive.object( condition_id );
                    // bitsery creates the polymorphic object through a
                    // pointer to non-const
                    auto mutable_condition =
                        std::const_pointer_cast< InitialCondition >(
                            condition );
                    item_archive.ext(
                        mutable_condition, bitsery::ext::StdSmartPtr{} );
                    condition = std::move( mutable_condition );
                } );
            local_archive.ext( source_terms_,
                bitsery::ext::StdMap{ source_terms_.max_size() },
                []( Archive& item_archive, uuid& source_term_id,
                    SourceTerm& source_term ) {
                    item_archive.object( source_term_id );
                    item_archive.object( source_term );
                } );
            local_archive.ext( heat_sources_,
                bitsery::ext::StdMap{ heat_sources_.max_size() },
                []( Archive& item_archive, uuid& heat_source_id,
                    HeatSource& heat_source ) {
                    item_archive.object( heat_source_id );
                    item_archive.object( heat_source );
                } );
        }

        // Layout of the versions 1 to 3, only read
        template < typename Archive >
        void serialize_legacy_members(
            Archive& local_archive, LegacyItems& legacy )
        {
            serialize_definition( local_archive );
            local_archive.container( legacy.materials,
                legacy.materials.max_size(),
                []( Archive& material_archive, Material& material ) {
                    material_archive.object( material );
                } );
            local_archive.container( legacy.initial_conditions,
                legacy.initial_conditions.max_size(),
                []( Archive& condition_archive,
                    std::shared_ptr< InitialCondition >& condition ) {
                    condition_archive.ext(
                        condition, bitsery::ext::StdSmartPtr{} );
                } );
            serialize_settings( local_archive );
            local_archive.container( legacy.source_terms,
                legacy.source_terms.max_size(),
                []( Archive& source_archive, SourceTerm& source_term ) {
                    source_archive.object( source_term );
                } );
        }

        void set_legacy_items( LegacyItems legacy )
        {
            materials_.clear();
            for( auto& material : legacy.materials )
            {
                add_item( materials_, std::move( material ) );
            }
            initial_conditions_.clear();
            for( auto& condition : legacy.initial_conditions )
            {
                add_item( initial_conditions_, std::move( condition ) );
            }
            source_terms_.clear();
            for( auto& source_term : legacy.source_terms )
            {
                add_item( source_terms_, std::move( source_term ) );
            }
            heat_sources_.clear();
            for( auto& heat_source : legacy.heat_sources )
            {
                add_item( heat_sources_, std::move( heat_source ) );
            }
        }

    private:
        std::optional< uuid > model_id_;
        std::shared_ptr< FlowModel > flow_;
        std::optional< ThermalParameters > thermal_;
        std::optional< SolidMechanics > solid_mechanics_;
        absl::linked_hash_map< uuid, Material > materials_;
        absl::linked_hash_map< uuid, std::shared_ptr< const InitialCondition > >
            initial_conditions_;
        absl::linked_hash_map< uuid, SourceTerm > source_terms_;
        absl::linked_hash_map< uuid, HeatSource > heat_sources_;
        Schedule schedule_;
        OutputSettings output_;
        Vector3D gravity_{ { 0., 0., -9.81 } };
        SolverOptions solver_options_;
    };

    PhysicalProblem::PhysicalProblem() = default;
    PhysicalProblem::PhysicalProblem( PhysicalProblem&& ) noexcept = default;
    PhysicalProblem& PhysicalProblem::operator=(
        PhysicalProblem&& ) noexcept = default;
    PhysicalProblem::~PhysicalProblem() = default;

    PhysicalProblem PhysicalProblem::clone() const
    {
        PhysicalProblem problem;
        PhysicalProblemBuilder{ problem }.copy( *this );
        return problem;
    }

    const std::optional< uuid >& PhysicalProblem::model_id() const
    {
        return impl_->model_id();
    }

    bool PhysicalProblem::has_flow() const
    {
        return impl_->has_flow();
    }

    const FlowModel& PhysicalProblem::flow() const
    {
        return impl_->flow();
    }

    std::shared_ptr< const FlowModel > PhysicalProblem::shared_flow() const
    {
        return impl_->shared_flow();
    }

    const FluidModel& PhysicalProblem::fluid() const
    {
        return impl_->fluid();
    }

    std::shared_ptr< const FluidModel > PhysicalProblem::shared_fluid() const
    {
        return impl_->shared_fluid();
    }

    const std::optional< ThermalParameters >& PhysicalProblem::thermal() const
    {
        return impl_->thermal();
    }

    const std::optional< SolidMechanics >&
        PhysicalProblem::solid_mechanics() const
    {
        return impl_->solid_mechanics();
    }

    const absl::linked_hash_map< uuid, Material >&
        PhysicalProblem::materials() const
    {
        return impl_->materials();
    }

    const Material& PhysicalProblem::material( const uuid& material_id ) const
    {
        return impl_->material( material_id );
    }

    const absl::linked_hash_map< uuid,
        std::shared_ptr< const InitialCondition > >&
        PhysicalProblem::initial_conditions() const
    {
        return impl_->initial_conditions();
    }

    const InitialCondition& PhysicalProblem::initial_condition(
        const uuid& initial_condition_id ) const
    {
        return impl_->initial_condition( initial_condition_id );
    }

    const absl::linked_hash_map< uuid, SourceTerm >&
        PhysicalProblem::source_terms() const
    {
        return impl_->source_terms();
    }

    const SourceTerm& PhysicalProblem::source_term(
        const uuid& source_term_id ) const
    {
        return impl_->source_term( source_term_id );
    }

    const absl::linked_hash_map< uuid, HeatSource >&
        PhysicalProblem::heat_sources() const
    {
        return impl_->heat_sources();
    }

    const HeatSource& PhysicalProblem::heat_source(
        const uuid& heat_source_id ) const
    {
        return impl_->heat_source( heat_source_id );
    }

    const Schedule& PhysicalProblem::schedule() const
    {
        return impl_->schedule();
    }

    const OutputSettings& PhysicalProblem::output() const
    {
        return impl_->output();
    }

    const Vector3D& PhysicalProblem::gravity() const
    {
        return impl_->gravity();
    }

    const SolverOptions& PhysicalProblem::solver_options() const
    {
        return impl_->solver_options();
    }

    void PhysicalProblem::set_model_id(
        const uuid& model_id, PhysicalProblemBuilderKey /*unused*/ )
    {
        impl_->set_model_id( model_id );
    }

    void PhysicalProblem::set_flow( std::shared_ptr< FlowModel > flow,
        PhysicalProblemBuilderKey /*unused*/ )
    {
        impl_->set_flow( std::move( flow ) );
    }

    void PhysicalProblem::set_thermal(
        const ThermalParameters& thermal, PhysicalProblemBuilderKey /*unused*/ )
    {
        impl_->set_thermal( thermal );
    }

    void PhysicalProblem::set_solid_mechanics(
        const SolidMechanics& mechanics, PhysicalProblemBuilderKey /*unused*/ )
    {
        impl_->set_solid_mechanics( mechanics );
    }

    void PhysicalProblem::remove_solid_mechanics(
        PhysicalProblemBuilderKey /*unused*/ )
    {
        impl_->remove_solid_mechanics();
    }

    uuid PhysicalProblem::add_material(
        Material material, PhysicalProblemBuilderKey /*unused*/ )
    {
        return impl_->add_material( std::move( material ) );
    }

    void PhysicalProblem::set_material( const uuid& material_id,
        Material material,
        PhysicalProblemBuilderKey /*unused*/ )
    {
        impl_->set_material( material_id, std::move( material ) );
    }

    void PhysicalProblem::remove_material(
        const uuid& material_id, PhysicalProblemBuilderKey /*unused*/ )
    {
        impl_->remove_material( material_id );
    }

    uuid PhysicalProblem::add_initial_condition(
        std::shared_ptr< const InitialCondition > initial_condition,
        PhysicalProblemBuilderKey /*unused*/ )
    {
        return impl_->add_initial_condition( std::move( initial_condition ) );
    }

    void PhysicalProblem::remove_initial_condition(
        const uuid& initial_condition_id, PhysicalProblemBuilderKey /*unused*/ )
    {
        impl_->remove_initial_condition( initial_condition_id );
    }

    uuid PhysicalProblem::add_source_term(
        SourceTerm source_term, PhysicalProblemBuilderKey /*unused*/ )
    {
        return impl_->add_source_term( std::move( source_term ) );
    }

    void PhysicalProblem::remove_source_term(
        const uuid& source_term_id, PhysicalProblemBuilderKey /*unused*/ )
    {
        impl_->remove_source_term( source_term_id );
    }

    uuid PhysicalProblem::add_heat_source(
        HeatSource heat_source, PhysicalProblemBuilderKey /*unused*/ )
    {
        return impl_->add_heat_source( std::move( heat_source ) );
    }

    void PhysicalProblem::remove_heat_source(
        const uuid& heat_source_id, PhysicalProblemBuilderKey /*unused*/ )
    {
        impl_->remove_heat_source( heat_source_id );
    }

    void PhysicalProblem::set_schedule(
        const Schedule& schedule, PhysicalProblemBuilderKey /*unused*/ )
    {
        impl_->set_schedule( schedule );
    }

    void PhysicalProblem::set_output(
        OutputSettings output, PhysicalProblemBuilderKey /*unused*/ )
    {
        impl_->set_output( std::move( output ) );
    }

    void PhysicalProblem::set_gravity(
        const Vector3D& gravity, PhysicalProblemBuilderKey /*unused*/ )
    {
        impl_->set_gravity( gravity );
    }

    void PhysicalProblem::set_solver_option( std::string_view simulator,
        std::string_view key,
        std::string_view value,
        PhysicalProblemBuilderKey /*unused*/ )
    {
        impl_->set_solver_option( simulator, key, value );
    }

    void PhysicalProblem::copy(
        const PhysicalProblem& other, PhysicalProblemBuilderKey /*unused*/ )
    {
        *impl_ = *other.impl_;
    }

    template < typename Archive >
    void PhysicalProblem::serialize( Archive& archive )
    {
        archive.ext( *this,
            Growable< Archive, PhysicalProblem >{
                { []( Archive& local_archive, PhysicalProblem& problem ) {
                    local_archive.ext(
                        problem, bitsery::ext::BaseClass< Identifier >{} );
                    local_archive.object( problem.impl_ );
                } } } );
    }

    SERIALIZE_BITSERY_ARCHIVE(
        opengeode_geosciences_simulation_api, PhysicalProblem );
} // namespace geode
