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

#include <geode/geosciences/implicit/representation/core/implicit_cross_section.hpp>

#include <async++.h>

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

#include <geode/mesh/core/triangulated_surface.hpp>
#include <geode/mesh/helpers/aabb_surface_helpers.hpp>
#include <geode/mesh/helpers/triangulated_surface_scalar_function.hpp>

#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/core/detail/model_component.hpp>

#include <geode/geosciences/explicit/representation/core/detail/clone.hpp>
#include <geode/geosciences/implicit/representation/builder/implicit_cross_section_builder.hpp>
#include <geode/geosciences/implicit/representation/core/horizons_stack.hpp>

namespace
{
    geode::AttributeValues< double > surface_implicit_attribute_values()
    {
        geode::AttributeValues< double > values;
        values.default_value = geode::ImplicitCrossSection::NO_IMPLICIT_VALUE;
        values.no_value = geode::ImplicitCrossSection::NO_IMPLICIT_VALUE;
        return values;
    }

    geode::AttributeProperties surface_implicit_attribute_properties()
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
    class ImplicitCrossSection::Impl
    {
    public:
        Impl() = default;

        Impl( BITSERY bitsery ) : horizons_stack_{ bitsery } {}

        void initialize_implicit_query_trees(
            const ImplicitCrossSection& model )
        {
            instantiate_implicit_attribute_on_surfaces( model );
            surface_mesh_aabb_trees_.clear();
            surface_mesh_aabb_trees_.reserve( model.nb_surfaces() );
            for( const auto& surface : model.surfaces() )
            {
                surface_mesh_aabb_trees_.try_emplace( surface.id() );
            }
        }

        const uuid& implicit_attribute_id() const
        {
            return implicit_attribute_id_;
        }

        double implicit_value(
            const Surface2D& surface, index_t vertex_id ) const
        {
            return implicit_attributes_.at( surface.id() ).value( vertex_id );
        }

        std::optional< double > implicit_value(
            const Surface2D& surface, const Point2D& point ) const
        {
            if( const auto containing_triangle =
                    containing_polygon( surface, point ) )
            {
                return implicit_value(
                    surface, point, containing_triangle.value() );
            }
            return std::nullopt;
        }

        double implicit_value( const Surface2D& surface,
            const Point2D& point,
            index_t triangle_id ) const
        {
            return implicit_attributes_.at( surface.id() )
                .value( point, triangle_id );
        }

        std::optional< index_t > containing_polygon(
            const Surface2D& surface, const Point2D& point ) const
        {
            DistanceToTriangle2D distance_action{
                surface.mesh< TriangulatedSurface2D >()
            };
            const auto [closest_triangle, distance] =
                surface_mesh_aabb_trees_
                    .at( surface.id() )( create_aabb_tree, surface.mesh() )
                    .closest_element_box( point, distance_action );
            if( closest_triangle == NO_ID || distance >= GLOBAL_EPSILON )
            {
                return std::nullopt;
            }
            return closest_triangle;
        }

        absl::flat_hash_map< uuid, TriangulatedSurfaceScalarFunction2D >&
            implicit_attributes()
        {
            return implicit_attributes_;
        }

        const HorizonsStack2D& horizons_stack() const
        {
            return horizons_stack_;
        }

        HorizonsStack2D& modifiable_horizons_stack()
        {
            return horizons_stack_;
        }

        std::optional< double > horizon_implicit_value(
            const Horizon2D& horizon ) const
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
            double implicit_function_value, const Horizon2D& horizon ) const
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

        void instantiate_implicit_attribute_on_surfaces(
            const ImplicitCrossSection& model )
        {
            implicit_attributes_.clear();
            implicit_attributes_.reserve( model.nb_surfaces() );
            for( const auto& surface : model.surfaces() )
            {
                if( surface.mesh().type_name()
                    != TriangulatedSurface2D::type_name_static() )
                {
                    continue;
                }
                auto& manager = surface.mesh().vertex_attribute_manager();
                if( !manager.attribute_exists( implicit_attribute_id_ ) )
                {
                    manager.create_attribute< VariableAttribute, double >(
                        IMPLICIT_ATTRIBUTE_NAME, implicit_attribute_id_,
                        surface_implicit_attribute_values(),
                        surface_implicit_attribute_properties() );
                }
                implicit_attributes_.try_emplace(
                    surface.id(), TriangulatedSurfaceScalarFunction2D::find(
                                      surface.mesh< TriangulatedSurface2D >(),
                                      implicit_attribute_id_ ) );
            }
        }

        void set_implicit_value(
            const Surface2D& surface, index_t vertex_id, double value )
        {
            OpenGeodeGeosciencesImplicitException::check_exception(
                implicit_attributes_.find( surface.id() )
                    != implicit_attributes_.end(),
                nullptr, OpenGeodeException::TYPE::data,
                "[ImplicitCrossSection::set_implicit_value] Couldn't find "
                "surface uuid in the attributes registered - Try instantiating "
                "your attribute first." );
            implicit_attributes_.at( surface.id() )
                .set_value( vertex_id, value );
        }

        void set_horizons_stack( HorizonsStack2D&& stack )
        {
            horizons_stack_ = std::move( stack );
        }

        void set_horizon_implicit_value(
            const Horizon2D& horizon, double isovalue )
        {
            OpenGeodeGeosciencesImplicitException::check_exception(
                horizons_stack_.has_horizon( horizon.id() ), nullptr,
                OpenGeodeException::TYPE::data,
                "[horizon_implicit_value] You cannot change the isovalue of "
                "Horizon ",
                horizon.id().string(),
                " because the horizon is not defined in the "
                "HorizonsStack." );
            horizon_isovalues_[horizon.id()] = isovalue;
        }

        void adopt_implicit_attribute_id_if_present(
            const ImplicitCrossSection& model, const uuid& attribute_id )
        {
            for( const auto& surface : model.surfaces() )
            {
                if( surface.mesh().vertex_attribute_manager().attribute_exists(
                        attribute_id ) )
                {
                    implicit_attribute_id_ = attribute_id;
                    return;
                }
            }
        }

        void check_horizons_consistency( const ImplicitCrossSection& model )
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
                    "[ImplicitCrossSection] Removing isovalue of Horizon ",
                    it->first.string(),
                    " which is not defined in the HorizonsStack." );
                horizon_isovalues_.erase( it++ );
            }
            for( const auto& horizon : model.horizons() )
            {
                if( !horizons_stack_.has_horizon( horizon.id() ) )
                {
                    Logger::warning( "[ImplicitCrossSection] Horizon ",
                        horizon.name().value_or( horizon.id().string() ),
                        " is not defined in the HorizonsStack." );
                }
            }
        }

        void remove_duplicated_implicit_attributes(
            const ImplicitCrossSection& model )
        {
            for( const auto& surface : model.surfaces() )
            {
                auto& manager = surface.mesh().vertex_attribute_manager();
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
                    Logger::warning(
                        "[ImplicitCrossSection] Removing duplicated implicit "
                        "attribute ",
                        attribute_id.string(), " on Surface ",
                        surface.id().string() );
                    manager.delete_attribute( attribute_id );
                }
            }
        }

    private:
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
                        []( Archive& local_archive, Impl& impl ) {
                            local_archive.ext( impl.horizon_isovalues_,
                                bitsery::ext::StdMap{
                                    impl.horizon_isovalues_.max_size() },
                                []( Archive& map_archive, uuid& id,
                                    double& item ) {
                                    map_archive.object( id );
                                    map_archive.value8b( item );
                                } );
                            local_archive.object( impl.implicit_attribute_id_ );
                        } } } );
        }

    private:
        absl::flat_hash_map< uuid, TriangulatedSurfaceScalarFunction2D >
            implicit_attributes_;
        HorizonsStack2D horizons_stack_;
        absl::flat_hash_map< uuid, double > horizon_isovalues_;
        absl::flat_hash_map< uuid, CachedValue< AABBTree2D > >
            surface_mesh_aabb_trees_;
        geode::uuid implicit_attribute_id_{};
    };

    ImplicitCrossSection::ImplicitCrossSection()
    {
        impl_->initialize_implicit_query_trees( *this );
    }

    ImplicitCrossSection::ImplicitCrossSection( BITSERY bitsery )
        : CrossSection{ bitsery }, impl_{ bitsery }
    {
    }

    ImplicitCrossSection::ImplicitCrossSection(
        ImplicitCrossSection&& other ) noexcept
        : CrossSection{ std::move( other ) }, impl_{ std::move( other.impl_ ) }
    {
    }

    ImplicitCrossSection::ImplicitCrossSection( CrossSection&& cross_section )
        : CrossSection{ std::move( cross_section ) }
    {
        impl_->initialize_implicit_query_trees( *this );
    }

    ImplicitCrossSection::ImplicitCrossSection(
        const ImplicitCrossSection& initial_model,
        Section&& section,
        const ModelGenericMapping& initial_to_section_mappings )
        : CrossSection{ initial_model, std::move( section ),
              initial_to_section_mappings }
    {
        impl_->adopt_implicit_attribute_id_if_present(
            *this, initial_model.implicit_attribute_id() );
        impl_->initialize_implicit_query_trees( *this );
        ModelCopyMapping mappings;
        detail::add_geology_clone_mapping< CrossSection >(
            mappings, initial_model );
        ImplicitCrossSectionBuilder builder{ *this };
        builder.copy_implicit_information( mappings, initial_model );
    }

    ImplicitCrossSection::~ImplicitCrossSection() = default;

    ImplicitCrossSection ImplicitCrossSection::clone() const
    {
        ImplicitCrossSection model_clone{ CrossSection::clone() };
        ImplicitCrossSectionBuilder clone_builder{ model_clone };
        ModelCopyMapping clone_mappings;
        detail::add_geology_clone_mapping< CrossSection >(
            clone_mappings, *this );
        detail::add_horizons_clone_mapping( this->horizons_stack(),
            clone_mappings[Horizon2D::component_type_static()] );
        detail::add_stratigraphic_units_clone_mapping( this->horizons_stack(),
            clone_mappings[StratigraphicUnit2D::component_type_static()] );
        clone_builder.copy_implicit_information( clone_mappings, *this );
        auto& surfaces_mapping =
            clone_mappings[Surface2D::component_type_static()];
        for( const auto& surface : this->surfaces() )
        {
            surfaces_mapping.map( surface.id(), surface.id() );
        }
        clone_builder.copy_implicit_attribute_values( clone_mappings, *this );
        return model_clone;
    }

    const Component2D& ImplicitCrossSection::component( const uuid& id ) const
    {
        return detail::model_component( *this, id );
    }

    const uuid& ImplicitCrossSection::implicit_attribute_id() const
    {
        return impl_->implicit_attribute_id();
    }

    double ImplicitCrossSection::implicit_value(
        const Surface2D& surface, index_t vertex_id ) const
    {
        return impl_->implicit_value( surface, vertex_id );
    }

    std::optional< double > ImplicitCrossSection::implicit_value(
        const Surface2D& surface, const Point2D& point ) const
    {
        return impl_->implicit_value( surface, point );
    }

    double ImplicitCrossSection::implicit_value( const Surface2D& surface,
        const Point2D& point,
        index_t polygon_id ) const
    {
        return impl_->implicit_value( surface, point, polygon_id );
    }

    std::optional< index_t > ImplicitCrossSection::containing_polygon(
        const Surface2D& surface, const Point2D& point ) const
    {
        return impl_->containing_polygon( surface, point );
    }

    const HorizonsStack2D& ImplicitCrossSection::horizons_stack() const
    {
        return impl_->horizons_stack();
    }

    std::optional< double > ImplicitCrossSection::horizon_implicit_value(
        const Horizon2D& horizon ) const
    {
        return impl_->horizon_implicit_value( horizon );
    }

    bool ImplicitCrossSection::implicit_value_is_above_horizon(
        double implicit_function_value, const Horizon2D& horizon ) const
    {
        return impl_->implicit_value_is_above_horizon(
            implicit_function_value, horizon );
    }

    std::optional< uuid > ImplicitCrossSection::containing_stratigraphic_unit(
        double implicit_function_value ) const
    {
        return impl_->containing_stratigraphic_unit( implicit_function_value );
    }

    void ImplicitCrossSection::initialize_implicit_query_trees(
        ImplicitCrossSectionBuilderKey )
    {
        impl_->initialize_implicit_query_trees( *this );
    }

    void ImplicitCrossSection::instantiate_implicit_attribute_on_surfaces(
        ImplicitCrossSectionBuilderKey )
    {
        impl_->instantiate_implicit_attribute_on_surfaces( *this );
    }

    void ImplicitCrossSection::set_implicit_value( const Surface2D& surface,
        index_t vertex_id,
        double value,
        ImplicitCrossSectionBuilderKey )
    {
        do_set_implicit_value( surface, vertex_id, value );
    }

    void ImplicitCrossSection::set_horizons_stack(
        HorizonsStack2D&& stack, ImplicitCrossSectionBuilderKey )
    {
        impl_->set_horizons_stack( std::move( stack ) );
    }

    void ImplicitCrossSection::set_horizon_implicit_value(
        const Horizon2D& horizon,
        double isovalue,
        ImplicitCrossSectionBuilderKey )
    {
        impl_->set_horizon_implicit_value( horizon, isovalue );
    }

    HorizonsStack2D& ImplicitCrossSection::modifiable_horizons_stack(
        ImplicitCrossSectionBuilderKey )
    {
        return impl_->modifiable_horizons_stack();
    }

    void ImplicitCrossSection::do_set_implicit_value(
        const Surface2D& surface, index_t vertex_id, double value )
    {
        impl_->set_implicit_value( surface, vertex_id, value );
    }

    template < typename Archive >
    void ImplicitCrossSection::serialize( Archive& archive )
    {
        archive.ext( *this,
            Growable< Archive, ImplicitCrossSection >{
                { []( Archive& a, ImplicitCrossSection& model ) {
                     a.object( model.impl_ );
                     model.impl_->check_horizons_consistency( model );
                     for( const auto& surface : model.surfaces() )
                     {
                         const auto& surface_mesh = surface.mesh();
                         if( surface_mesh.type_name()
                             != TriangulatedSurface2D::type_name_static() )
                         {
                             continue;
                         }
                         const auto implicit_attribute_default_values =
                             surface_implicit_attribute_values();
                         const auto implicit_attribute_default_properties =
                             surface_implicit_attribute_properties();
                         if( const auto old_implicit_attribute_id =
                                 surface_mesh.vertex_attribute_manager()
                                     .attribute_ids_matching_name(
                                         IMPLICIT_ATTRIBUTE_NAME ) )
                         {
                             const auto old_implicit_attribute =
                                 surface_mesh.vertex_attribute_manager()
                                     .find_read_only_attribute< double >(
                                         old_implicit_attribute_id.value()
                                             .front() );
                             surface_mesh.vertex_attribute_manager()
                                 .create_attribute< VariableAttribute, double >(
                                     IMPLICIT_ATTRIBUTE_NAME,
                                     model.impl_->implicit_attribute_id(),
                                     implicit_attribute_default_values,
                                     implicit_attribute_default_properties );
                             auto new_implicit_attribute =
                                 surface_mesh.vertex_attribute_manager()
                                     .find_attribute< VariableAttribute,
                                         double >(
                                         model.impl_->implicit_attribute_id() );
                             for( const auto vertex_id :
                                 geode::Range{ surface_mesh.nb_vertices() } )
                             {
                                 new_implicit_attribute->set_value(
                                     vertex_id, old_implicit_attribute->value(
                                                    vertex_id ) );
                             }
                             surface_mesh.vertex_attribute_manager()
                                 .delete_attribute(
                                     old_implicit_attribute_id.value()
                                         .front() );
                         }
                         else
                         {
                             surface_mesh.vertex_attribute_manager()
                                 .create_attribute< VariableAttribute, double >(
                                     IMPLICIT_ATTRIBUTE_NAME,
                                     model.impl_->implicit_attribute_id(),
                                     implicit_attribute_default_values,
                                     implicit_attribute_default_properties );
                         }
                     }
                     model.impl_->initialize_implicit_query_trees( model );
                 },
                    []( Archive& a, ImplicitCrossSection& model ) {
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
        opengeode_geosciences_implicit_api, ImplicitCrossSection );
} // namespace geode