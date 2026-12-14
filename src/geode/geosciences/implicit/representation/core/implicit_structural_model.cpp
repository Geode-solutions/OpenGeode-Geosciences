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

#include <geode/geosciences/implicit/representation/core/implicit_structural_model.hpp>

#include <cmath>

#include <bitsery/ext/std_map.h>

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/bitsery_archive.hpp>
#include <geode/basic/cached_value.hpp>
#include <geode/basic/logger.hpp>
#include <geode/basic/pimpl_impl.hpp>
#include <geode/basic/uuid.hpp>
#include <geode/basic/variable_attribute.hpp>

#include <geode/geometry/aabb.hpp>
#include <geode/geometry/distance.hpp>
#include <geode/geometry/point.hpp>

#include <geode/mesh/core/tetrahedral_solid.hpp>
#include <geode/mesh/helpers/aabb_solid_helpers.hpp>
#include <geode/mesh/helpers/tetrahedral_solid_scalar_function.hpp>

#include <geode/model/mixin/core/block.hpp>
#include <geode/model/representation/core/detail/model_component.hpp>

#include <geode/geosciences/explicit/representation/core/detail/clone.hpp>
#include <geode/geosciences/implicit/representation/builder/implicit_structural_model_builder.hpp>
#include <geode/geosciences/implicit/representation/core/horizons_stack.hpp>

namespace
{
    geode::AttributeValues< double > block_implicit_attribute_values()
    {
        geode::AttributeValues< double > values;
        values.default_value =
            geode::ImplicitStructuralModel::NO_IMPLICIT_VALUE;
        values.no_value = geode::ImplicitStructuralModel::NO_IMPLICIT_VALUE;
        return values;
    }

    geode::AttributeProperties block_implicit_attribute_properties()
    {
        geode::AttributeProperties properties;
        properties.assignable = false;
        properties.interpolable = true;
        properties.transferable = true;
        return properties;
    }
} // namespace

namespace geode
{
    class ImplicitStructuralModel::Impl
    {
    public:
        Impl() = default;

        Impl( BITSERY bitsery ) : horizons_stack_{ bitsery } {}

        void initialize_implicit_query_trees(
            const ImplicitStructuralModel& model )
        {
            instantiate_implicit_attribute_on_blocks( model );
            block_mesh_aabb_trees_.clear();
            block_mesh_aabb_trees_.reserve( model.nb_blocks() );
            for( const auto& block : model.blocks() )
            {
                block_mesh_aabb_trees_.try_emplace( block.id() );
            }
        }

        const uuid& implicit_attribute_id() const
        {
            return implicit_attribute_id_;
        }

        double implicit_value( const Block3D& block, index_t vertex_id ) const
        {
            return implicit_attributes_.at( block.id() ).value( vertex_id );
        }

        std::optional< double > implicit_value(
            const Block3D& block, const Point3D& point ) const
        {
            if( const auto containing_tetra =
                    containing_polyhedron( block, point ) )
            {
                return implicit_value( block, point, containing_tetra.value() );
            }
            return std::nullopt;
        }

        double implicit_value( const Block3D& block,
            const Point3D& point,
            index_t tetrahedron_id ) const
        {
            return implicit_attributes_.at( block.id() )
                .value( point, tetrahedron_id );
        }

        std::optional< index_t > containing_polyhedron(
            const Block3D& block, const Point3D& point ) const
        {
            DistanceToTetrahedron3D distance_action{
                block.mesh< TetrahedralSolid3D >()
            };
            const auto [closest_tetrahedron, distance] =
                block_mesh_aabb_trees_
                    .at( block.id() )( create_aabb_tree, block.mesh() )
                    .closest_element_box( point, distance_action );
            if( closest_tetrahedron == NO_ID || distance >= GLOBAL_EPSILON )
            {
                return std::nullopt;
            }
            return closest_tetrahedron;
        }

        const HorizonsStack3D& horizons_stack() const
        {
            return horizons_stack_;
        }

        HorizonsStack3D& modifiable_horizons_stack()
        {
            return horizons_stack_;
        }

        std::optional< double > horizon_implicit_value(
            const Horizon3D& horizon ) const
        {
            OpenGeodeGeosciencesImplicitException::check_exception(
                horizons_stack_.has_horizon( horizon.id() ), nullptr,
                OpenGeodeException::TYPE::data,
                "[horizon_implicit_value] You cannot access the isovalue of "
                "Horizon ",
                horizon.id().string(),
                " because the horizon is not defined in the HorizonsStack." );
            const auto value = horizon_isovalues_.find( horizon.id() );
            if( value == horizon_isovalues_.end() )
            {
                return std::nullopt;
            }
            return value->second;
        }

        bool implicit_value_is_above_horizon(
            double implicit_function_value, const Horizon3D& horizon ) const
        {
            const auto increasing = increasing_stack_isovalues();
            OpenGeodeGeosciencesImplicitException::check_exception(
                increasing.has_value(), nullptr, OpenGeodeException::TYPE::data,
                "[implicit_value_is_above_horizon] Could not find if "
                "implicit values were increasing or decreasing in the horizon "
                "stack." );
            OpenGeodeGeosciencesImplicitException::check_exception(
                has_implicit_value( implicit_function_value ), nullptr,
                OpenGeodeException::TYPE::data,
                "[implicit_value_is_above_horizon] Given implicit value is "
                "NO_IMPLICIT_VALUE." );
            const auto it = horizon_isovalues_.find( horizon.id() );
            OpenGeodeGeosciencesImplicitException::check_exception(
                it != horizon_isovalues_.end(), nullptr,
                OpenGeodeException::TYPE::data,
                "[implicit_value_is_above_horizon] Cannot find horizon "
                "implicit value in the horizon stack." );
            return increasing.value()
                   == ( implicit_function_value >= it->second );
        }

        std::optional< uuid > containing_stratigraphic_unit(
            double implicit_function_value ) const
        {
            if( !has_implicit_value( implicit_function_value ) )
            {
                return std::nullopt;
            }
            const auto increasing = increasing_stack_isovalues();
            if( !increasing.has_value() )
            {
                return std::nullopt;
            }
            /* Find the highest horizon the value is above (see
             * implicit_value_is_above_horizon) and the lowest horizon of
             * the stack. Horizons without isovalue are ignored. */
            const auto is_lower = [&increasing]( double lhs, double rhs ) {
                return increasing.value() ? lhs < rhs : lhs > rhs;
            };
            const uuid* horizon_under_value{ nullptr };
            double horizon_under_value_isovalue{ 0 };
            const uuid* lowest{ nullptr };
            double lowest_value{ 0 };
            for( const auto& [horizon_id, isovalue] : horizon_isovalues_ )
            {
                if( !horizons_stack_.has_horizon( horizon_id ) )
                {
                    continue;
                }
                if( !lowest || is_lower( isovalue, lowest_value ) )
                {
                    lowest = &horizon_id;
                    lowest_value = isovalue;
                }
                const auto value_is_above =
                    increasing.value()
                    == ( implicit_function_value >= isovalue );
                if( value_is_above
                    && ( !horizon_under_value
                         || is_lower(
                             horizon_under_value_isovalue, isovalue ) ) )
                {
                    horizon_under_value = &horizon_id;
                    horizon_under_value_isovalue = isovalue;
                }
            }
            if( horizon_under_value )
            {
                return horizons_stack_.above( *horizon_under_value );
            }
            if( lowest )
            {
                return horizons_stack_.under( *lowest );
            }
            return std::nullopt;
        }

        void instantiate_implicit_attribute_on_blocks(
            const ImplicitStructuralModel& model )
        {
            implicit_attributes_.clear();
            implicit_attributes_.reserve( model.nb_blocks() );
            for( const auto& block : model.blocks() )
            {
                if( block.mesh().type_name()
                    != TetrahedralSolid3D::type_name_static() )
                {
                    continue;
                }
                auto& manager = block.mesh().vertex_attribute_manager();
                if( !manager.attribute_exists( implicit_attribute_id_ ) )
                {
                    manager.create_attribute< VariableAttribute, double >(
                        IMPLICIT_ATTRIBUTE_NAME, implicit_attribute_id_,
                        block_implicit_attribute_values(),
                        block_implicit_attribute_properties() );
                }
                implicit_attributes_.try_emplace(
                    block.id(), TetrahedralSolidScalarFunction3D::find(
                                    block.mesh< TetrahedralSolid3D >(),
                                    implicit_attribute_id_ ) );
            }
        }

        absl::flat_hash_map< uuid, TetrahedralSolidScalarFunction3D >&
            implicit_attributes()
        {
            return implicit_attributes_;
        }

        void set_implicit_value(
            const Block3D& block, index_t vertex_id, double value )
        {
            OpenGeodeGeosciencesImplicitException::check_exception(
                implicit_attributes_.find( block.id() )
                    != implicit_attributes_.end(),
                nullptr, OpenGeodeException::TYPE::data,
                "[ImplicitStructuralModel::set_implicit_value] Couldn't find "
                "block uuid in the attributes registered - Try instantiating "
                "your attribute first." );
            implicit_attributes_.at( block.id() ).set_value( vertex_id, value );
        }

        void set_horizons_stack( HorizonsStack3D&& stack )
        {
            horizons_stack_ = std::move( stack );
        }

        void set_horizon_implicit_value(
            const Horizon3D& horizon, double isovalue )
        {
            OpenGeodeGeosciencesImplicitException::check_exception(
                horizons_stack_.has_horizon( horizon.id() ), nullptr,
                OpenGeodeException::TYPE::data,
                "[horizon_implicit_value] You cannot access the isovalue of "
                "Horizon '",
                horizon.name().value_or( horizon.id().string() ), "' with uuid",
                horizon.id().string(),
                " because the horizon is not defined in the HorizonsStack." );
            horizon_isovalues_[horizon.id()] = isovalue;
        }

        void adopt_implicit_attribute_id_if_present(
            const ImplicitStructuralModel& model, const uuid& attribute_id )
        {
            for( const auto& block : model.blocks() )
            {
                if( block.mesh().vertex_attribute_manager().attribute_exists(
                        attribute_id ) )
                {
                    implicit_attribute_id_ = attribute_id;
                    return;
                }
            }
        }

        void check_horizons_consistency( const ImplicitStructuralModel& model )
        {
            for( auto it = horizon_isovalues_.begin();
                it != horizon_isovalues_.end(); )
            {
                if( horizons_stack_.has_horizon( it->first ) )
                {
                    ++it;
                    continue;
                }
                Logger::warning(
                    "[ImplicitStructuralModel] Removing isovalue of Horizon ",
                    it->first.string(),
                    " which is not defined in the HorizonsStack." );
                horizon_isovalues_.erase( it++ );
            }
            for( const auto& horizon : model.horizons() )
            {
                if( !horizons_stack_.has_horizon( horizon.id() ) )
                {
                    Logger::warning( "[ImplicitStructuralModel] Horizon ",
                        horizon.name().value_or( horizon.id().string() ),
                        " is not defined in the HorizonsStack." );
                }
            }
        }

        void remove_duplicated_implicit_attributes(
            const ImplicitStructuralModel& model )
        {
            for( const auto& block : model.blocks() )
            {
                auto& manager = block.mesh().vertex_attribute_manager();
                const auto attribute_ids = manager.attribute_ids_matching_name(
                    IMPLICIT_ATTRIBUTE_NAME );
                if( !attribute_ids )
                {
                    continue;
                }
                for( const auto& attribute_id : attribute_ids.value() )
                {
                    if( attribute_id == implicit_attribute_id_ )
                    {
                        continue;
                    }
                    Logger::warning( "[ImplicitStructuralModel] Removing "
                                     "duplicated implicit "
                                     "attribute ",
                        attribute_id.string(), " on Block ",
                        block.id().string() );
                    manager.delete_attribute( attribute_id );
                }
            }
        }

    private:
        bool block_is_meshed( const Block3D& block )
        {
            return block.mesh().nb_polyhedra() != 0;
        }

        std::optional< bool > increasing_stack_isovalues() const
        {
            for( const auto& unit : horizons_stack_.stratigraphic_units() )
            {
                const auto above = horizons_stack_.above( unit.id() );
                const auto under = horizons_stack_.under( unit.id() );
                if( above && under )
                {
                    const auto it0 = horizon_isovalues_.find( above.value() );
                    const auto it1 = horizon_isovalues_.find( under.value() );
                    if( it0 == horizon_isovalues_.end()
                        || it1 == horizon_isovalues_.end()
                        || it0->second == it1->second )
                    {
                        continue;
                    }
                    return it0->second > it1->second;
                }
            }
            return std::nullopt;
        }

        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive )
        {
            archive.ext( *this,
                Growable< Archive, Impl >{
                    { []( Archive& local_archive, Impl& impl ) {
                         local_archive.ext( impl.horizon_isovalues_,
                             bitsery::ext::StdMap{
                                 impl.horizon_isovalues_.max_size() },
                             []( Archive& map_archive, uuid& id,
                                 double& item ) {
                                 map_archive.object( id );
                                 map_archive.value8b( item );
                             } );
                     },
                        { []( Archive& local_archive, Impl& impl ) {
                            local_archive.ext( impl.horizon_isovalues_,
                                bitsery::ext::StdMap{
                                    impl.horizon_isovalues_.max_size() },
                                []( Archive& map_archive, uuid& id,
                                    double& item ) {
                                    map_archive.object( id );
                                    map_archive.value8b( item );
                                } );
                            local_archive.object( impl.implicit_attribute_id_ );
                        } } } } );
        }

    private:
        absl::flat_hash_map< uuid, TetrahedralSolidScalarFunction3D >
            implicit_attributes_;
        HorizonsStack3D horizons_stack_;
        absl::flat_hash_map< uuid, double > horizon_isovalues_;
        absl::flat_hash_map< uuid, CachedValue< AABBTree3D > >
            block_mesh_aabb_trees_;
        geode::uuid implicit_attribute_id_{};
    };

    ImplicitStructuralModel::ImplicitStructuralModel()
    {
        impl_->initialize_implicit_query_trees( *this );
    }

    ImplicitStructuralModel::ImplicitStructuralModel( BITSERY bitsery )
        : StructuralModel{ bitsery }, impl_{ bitsery }
    {
    }

    ImplicitStructuralModel::ImplicitStructuralModel(
        ImplicitStructuralModel&& other ) noexcept
        : StructuralModel{ std::move( other ) },
          impl_{ std::move( other.impl_ ) }
    {
    }

    ImplicitStructuralModel::ImplicitStructuralModel(
        StructuralModel&& structural_model )
        : StructuralModel{ std::move( structural_model ) }
    {
        impl_->initialize_implicit_query_trees( *this );
    }

    ImplicitStructuralModel::ImplicitStructuralModel(
        const ImplicitStructuralModel& initial_model,
        BRep&& brep,
        const ModelGenericMapping& initial_to_brep_mappings )
        : StructuralModel{ initial_model, std::move( brep ),
              initial_to_brep_mappings }
    {
        impl_->adopt_implicit_attribute_id_if_present(
            *this, initial_model.implicit_attribute_id() );
        impl_->initialize_implicit_query_trees( *this );
        ModelCopyMapping mappings;
        detail::add_geology_clone_mapping< StructuralModel >(
            mappings, initial_model );
        ImplicitStructuralModelBuilder builder{ *this };
        builder.copy_implicit_information( mappings, initial_model );
    }

    ImplicitStructuralModel::~ImplicitStructuralModel() = default;

    ImplicitStructuralModel ImplicitStructuralModel::clone() const
    {
        ImplicitStructuralModel model_clone{ StructuralModel::clone() };
        ImplicitStructuralModelBuilder clone_builder{ model_clone };
        ModelCopyMapping clone_mappings;
        detail::add_geology_clone_mapping< StructuralModel >(
            clone_mappings, *this );
        detail::add_horizons_clone_mapping( this->horizons_stack(),
            clone_mappings[Horizon3D::component_type_static()] );
        detail::add_stratigraphic_units_clone_mapping( this->horizons_stack(),
            clone_mappings[StratigraphicUnit3D::component_type_static()] );
        clone_builder.copy_implicit_information( clone_mappings, *this );
        auto& blocks_mapping = clone_mappings[Block3D::component_type_static()];
        for( const auto& block : this->blocks() )
        {
            blocks_mapping.map( block.id(), block.id() );
        }
        clone_builder.copy_implicit_attribute_values( clone_mappings, *this );
        return model_clone;
    }

    const Component3D& ImplicitStructuralModel::component(
        const uuid& id ) const
    {
        return detail::model_component( *this, id );
    }

    const uuid& ImplicitStructuralModel::implicit_attribute_id() const
    {
        return impl_->implicit_attribute_id();
    }

    double ImplicitStructuralModel::implicit_value(
        const Block3D& block, index_t vertex_id ) const
    {
        return impl_->implicit_value( block, vertex_id );
    }

    std::optional< double > ImplicitStructuralModel::implicit_value(
        const Block3D& block, const Point3D& point ) const
    {
        return impl_->implicit_value( block, point );
    }

    double ImplicitStructuralModel::implicit_value( const Block3D& block,
        const Point3D& point,
        index_t polyhedron_id ) const
    {
        return impl_->implicit_value( block, point, polyhedron_id );
    }
    std::optional< index_t > ImplicitStructuralModel::containing_polyhedron(
        const Block3D& block, const Point3D& point ) const
    {
        return impl_->containing_polyhedron( block, point );
    }

    const HorizonsStack3D& ImplicitStructuralModel::horizons_stack() const
    {
        return impl_->horizons_stack();
    }

    std::optional< double > ImplicitStructuralModel::horizon_implicit_value(
        const Horizon3D& horizon ) const
    {
        return impl_->horizon_implicit_value( horizon );
    }

    bool ImplicitStructuralModel::implicit_value_is_above_horizon(
        double implicit_function_value, const Horizon3D& horizon ) const
    {
        return impl_->implicit_value_is_above_horizon(
            implicit_function_value, horizon );
    }

    std::optional< uuid >
        ImplicitStructuralModel::containing_stratigraphic_unit(
            double implicit_function_value ) const
    {
        return impl_->containing_stratigraphic_unit( implicit_function_value );
    }

    void ImplicitStructuralModel::initialize_implicit_query_trees(
        ImplicitStructuralModelBuilderKey )
    {
        impl_->initialize_implicit_query_trees( *this );
    }

    void ImplicitStructuralModel::instantiate_implicit_attribute_on_blocks(
        ImplicitStructuralModelBuilderKey )
    {
        impl_->instantiate_implicit_attribute_on_blocks( *this );
    }

    void ImplicitStructuralModel::set_implicit_value( const Block3D& block,
        index_t vertex_id,
        double value,
        ImplicitStructuralModelBuilderKey )
    {
        do_set_implicit_value( block, vertex_id, value );
    }

    void ImplicitStructuralModel::set_horizons_stack(
        HorizonsStack3D&& stack, ImplicitStructuralModelBuilderKey )
    {
        impl_->set_horizons_stack( std::move( stack ) );
    }

    void ImplicitStructuralModel::set_horizon_implicit_value(
        const Horizon3D& horizon,
        double isovalue,
        ImplicitStructuralModelBuilderKey )
    {
        impl_->set_horizon_implicit_value( horizon, isovalue );
    }

    HorizonsStack3D& ImplicitStructuralModel::modifiable_horizons_stack(
        ImplicitStructuralModelBuilderKey )
    {
        return impl_->modifiable_horizons_stack();
    }

    void ImplicitStructuralModel::do_set_implicit_value(
        const Block3D& block, index_t vertex_id, double value )
    {
        impl_->set_implicit_value( block, vertex_id, value );
    }

    template < typename Archive >
    void ImplicitStructuralModel::serialize( Archive& archive )
    {
        archive.ext( *this,
            Growable< Archive, ImplicitStructuralModel >{
                { []( Archive& a, ImplicitStructuralModel& model ) {
                     a.object( model.impl_ );
                     model.impl_->check_horizons_consistency( model );
                     for( const auto& block : model.blocks() )
                     {
                         const auto& block_mesh = block.mesh();
                         if( block_mesh.type_name()
                             != TetrahedralSolid3D::type_name_static() )
                         {
                             continue;
                         }
                         const auto implicit_attribute_default_values =
                             block_implicit_attribute_values();
                         const auto implicit_attribute_default_properties =
                             block_implicit_attribute_properties();
                         if( const auto old_implicit_attribute_id =
                                 block_mesh.vertex_attribute_manager()
                                     .attribute_ids_matching_name(
                                         IMPLICIT_ATTRIBUTE_NAME ) )
                         {
                             const auto old_implicit_attribute =
                                 block_mesh.vertex_attribute_manager()
                                     .find_read_only_attribute< double >(
                                         old_implicit_attribute_id.value()
                                             .front() );

                             block_mesh.vertex_attribute_manager()
                                 .create_attribute< VariableAttribute, double >(
                                     IMPLICIT_ATTRIBUTE_NAME,
                                     model.impl_->implicit_attribute_id(),
                                     implicit_attribute_default_values,
                                     implicit_attribute_default_properties );
                             auto new_implicit_attribute =
                                 block_mesh.vertex_attribute_manager()
                                     .find_attribute< VariableAttribute,
                                         double >(
                                         model.impl_->implicit_attribute_id() );
                             for( const auto vertex_id :
                                 geode::Range{ block_mesh.nb_vertices() } )
                             {
                                 new_implicit_attribute->set_value(
                                     vertex_id, old_implicit_attribute->value(
                                                    vertex_id ) );
                             }
                             block_mesh.vertex_attribute_manager()
                                 .delete_attribute(
                                     old_implicit_attribute_id.value()
                                         .front() );
                         }
                         else
                         {
                             block_mesh.vertex_attribute_manager()
                                 .create_attribute< VariableAttribute, double >(
                                     IMPLICIT_ATTRIBUTE_NAME,
                                     model.impl_->implicit_attribute_id(),
                                     implicit_attribute_default_values,
                                     implicit_attribute_default_properties );
                         }
                     }
                     model.impl_->initialize_implicit_query_trees( model );
                 },
                    []( Archive& a, ImplicitStructuralModel& model ) {
                        a.object( model.impl_ );
                        if constexpr( std::is_same_v< Archive, Deserializer > )
                        {
                            model.impl_->check_horizons_consistency( model );
                            model.impl_->remove_duplicated_implicit_attributes(
                                model );
                            model.impl_->initialize_implicit_query_trees(
                                model );
                        }
                    } } } );
    }

    SERIALIZE_BITSERY_ARCHIVE(
        opengeode_geosciences_implicit_api, ImplicitStructuralModel );
} // namespace geode