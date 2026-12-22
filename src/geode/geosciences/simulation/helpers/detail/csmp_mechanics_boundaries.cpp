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

#include <geode/geosciences/simulation/helpers/detail/csmp_mechanics_boundaries.hpp>

#include <cmath>
#include <optional>
#include <typeinfo>

#include <absl/algorithm/container.h>
#include <absl/strings/str_cat.h>

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/range.hpp>

#include <geode/mesh/core/surface_mesh.hpp>

#include <geode/model/mixin/core/component.hpp>
#include <geode/model/mixin/core/physical_properties.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/core/brep.hpp>

#include <geode/geosciences/simulation/helpers/detail/csmp_mesh.hpp>

namespace
{
    using geode::PHYSICAL_PROPERTY_NAME;

    constexpr std::array< const char*, 3 > DISPLACEMENT_AXES{ "x", "y", "z" };

    bool same_displacement_component( double lhs, double rhs )
    {
        if( std::isnan( lhs ) || std::isnan( rhs ) )
        {
            return std::isnan( lhs ) && std::isnan( rhs );
        }
        return lhs == rhs;
    }

    bool same_displacement_components(
        const std::array< double, 3 >& lhs, const std::array< double, 3 >& rhs )
    {
        for( const auto axis : geode::LRange{ 3 } )
        {
            if( !same_displacement_component( lhs[axis], rhs[axis] ) )
            {
                return false;
            }
        }
        return true;
    }

    bool is_finite_load( double value )
    {
        return std::isfinite( value );
    }

    bool is_finite_load( const std::array< double, 3 >& value )
    {
        return std::isfinite( value[0] ) && std::isfinite( value[1] )
               && std::isfinite( value[2] );
    }

    std::string csmp_component_description(
        const geode::Component3D& component )
    {
        if( component.name() && !component.name()->empty() )
        {
            return absl::StrCat( component.component_type().get(), " \"",
                component.name().value(), "\" (", component.id().string(),
                ")" );
        }
        return absl::StrCat(
            component.component_type().get(), " ", component.id().string() );
    }

    // Reads a Surface physical property, skipping the invalid data reported
    // by the simulation checks
    class SurfacePropertyReader
    {
    public:
        SurfacePropertyReader(
            const geode::BRep& model, PHYSICAL_PROPERTY_NAME property )
        {
            if( !model.has_physical_property( property ) )
            {
                return;
            }
            const auto& info = model.physical_property_info( property );
            if( info.component_type
                == geode::Surface3D::component_type_static() )
            {
                attribute_id_ = info.attribute_id;
            }
        }

        // Value on each polygon, std::nullopt if the Surface has no value or
        // invalid ones
        template < typename Type >
        [[nodiscard]] std::optional< std::vector< Type > > values(
            const geode::Surface3D& surface ) const
        {
            if( !attribute_id_ )
            {
                return std::nullopt;
            }
            const auto& mesh = surface.mesh();
            const auto& manager = mesh.polygon_attribute_manager();
            if( !manager.attribute_exists( attribute_id_.value() )
                || manager.attribute_type( attribute_id_.value() )
                       != typeid( Type ).name() )
            {
                return std::nullopt;
            }
            const auto attribute = manager.find_read_only_attribute< Type >(
                attribute_id_.value() );
            std::vector< Type > values;
            values.reserve( mesh.nb_polygons() );
            for( const auto polygon : geode::Range{ mesh.nb_polygons() } )
            {
                if( !attribute->has_value( polygon ) )
                {
                    return std::nullopt;
                }
                values.push_back( attribute->value( polygon ) );
            }
            return values;
        }

    private:
        std::optional< geode::uuid > attribute_id_;
    };
} // namespace

namespace geode::detail
{
    MechanicsBoundaries::MechanicsBoundaries( const BRep& model )
    {
        read_displacements( model );
        read_loads( model );
    }

    void MechanicsBoundaries::read_displacements( const BRep& model )
    {
        const SurfacePropertyReader reader{ model,
            PHYSICAL_PROPERTY_NAME::boundary_displacement };
        index_t nb_conflicts{ 0 };
        std::string first_conflict;
        for( const auto& surface : model.surfaces() )
        {
            const auto values =
                reader.values< std::array< double, 3 > >( surface );
            if( !values || values->empty() )
            {
                continue;
            }
            const auto& displacement = values->front();
            bool is_uniform{ true };
            for( const auto& value : values.value() )
            {
                is_uniform =
                    is_uniform
                    && same_displacement_components( value, displacement );
            }
            if( !is_uniform )
            {
                continue;
            }
            const auto& mesh = surface.mesh();
            for( const auto vertex : Range{ mesh.nb_vertices() } )
            {
                const auto unique_vertex =
                    model.unique_vertex( { surface.component_id(), vertex } );
                auto [imposed, inserted] =
                    displacements_.try_emplace( unique_vertex, displacement );
                if( inserted )
                {
                    continue;
                }
                for( const auto axis : LRange{ 3 } )
                {
                    if( std::isnan( displacement[axis] ) )
                    {
                        continue;
                    }
                    auto& component = imposed->second[axis];
                    if( std::isnan( component ) )
                    {
                        component = displacement[axis];
                    }
                    else if( component != displacement[axis] )
                    {
                        if( nb_conflicts == 0 )
                        {
                            first_conflict =
                                absl::StrCat( DISPLACEMENT_AXES[axis], " = ",
                                    component, " and ", displacement[axis],
                                    " on unique vertex ", unique_vertex, " of ",
                                    csmp_component_description( surface ) );
                        }
                        nb_conflicts++;
                    }
                }
            }
        }
        if( nb_conflicts != 0 )
        {
            issues_.push_back( absl::StrCat( "Surfaces impose different "
                                             "displacements on ",
                nb_conflicts,
                " shared vertex components (first: ", first_conflict, ")" ) );
        }
    }

    void MechanicsBoundaries::read_loads( const BRep& model )
    {
        const SurfacePropertyReader traction_reader{ model,
            PHYSICAL_PROPERTY_NAME::boundary_traction };
        const SurfacePropertyReader normal_reader{ model,
            PHYSICAL_PROPERTY_NAME::boundary_normal_traction };
        for( const auto& surface : model.surfaces() )
        {
            SurfaceLoad load{ surface.id(), {}, {} };
            if( auto tractions =
                    traction_reader.values< std::array< double, 3 > >(
                        surface ) )
            {
                load.tractions = std::move( tractions.value() );
            }
            if( auto normal_tractions =
                    normal_reader.values< double >( surface ) )
            {
                load.normal_tractions = std::move( normal_tractions.value() );
            }
            if( load.tractions.empty() && load.normal_tractions.empty() )
            {
                continue;
            }
            if( !is_csmp_boundary_surface( model, surface ) )
            {
                issues_.push_back( absl::StrCat( "Tractions on ",
                    csmp_component_description( surface ),
                    " are only supported on the model boundary (Surfaces "
                    "incident to a single Block)" ) );
                continue;
            }
            const auto is_valid = []( const auto& values ) {
                return absl::c_all_of( values, []( const auto& value ) {
                    return is_finite_load( value );
                } );
            };
            if( !is_valid( load.tractions )
                || !is_valid( load.normal_tractions ) )
            {
                continue;
            }
            loads_.push_back( std::move( load ) );
        }
    }
} // namespace geode::detail
