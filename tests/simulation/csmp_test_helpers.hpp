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

#include <array>
#include <cmath>
#include <limits>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

#include <absl/types/span.h>

#include <geode/basic/attribute_manager.hpp>
#include <geode/basic/constant_attribute.hpp>
#include <geode/basic/range.hpp>
#include <geode/basic/uuid.hpp>

#include <geode/geometry/bounding_box.hpp>
#include <geode/geometry/point.hpp>

#include <geode/mesh/builder/polygonal_surface_builder.hpp>
#include <geode/mesh/builder/regular_grid_solid_builder.hpp>
#include <geode/mesh/core/mesh_factory.hpp>
#include <geode/mesh/core/polygonal_surface.hpp>
#include <geode/mesh/core/regular_grid_solid.hpp>
#include <geode/mesh/core/solid_mesh.hpp>
#include <geode/mesh/core/surface_mesh.hpp>

#include <geode/model/mixin/core/block.hpp>
#include <geode/model/mixin/core/physical_properties.hpp>
#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/builder/brep_builder.hpp>
#include <geode/model/representation/core/brep.hpp>

#include <geode/geosciences/simulation/builder/physical_problem_builder.hpp>
#include <geode/geosciences/simulation/core/flow_model.hpp>
#include <geode/geosciences/simulation/core/fluid.hpp>
#include <geode/geosciences/simulation/core/initial_condition.hpp>
#include <geode/geosciences/simulation/core/material.hpp>
#include <geode/geosciences/simulation/core/physical_problem.hpp>
#include <geode/geosciences/simulation/core/schedule.hpp>

// Models and problems built in code for the CSMP simulator tests
namespace geode::test
{
    /// Surfaces lying on the plane coordinate[axis] == value
    inline std::vector< uuid > surfaces_on_plane(
        const BRep& model, local_index_t axis, double value )
    {
        static constexpr double TOLERANCE{ 1e-3 };
        std::vector< uuid > surfaces;
        for( const auto& surface : model.surfaces() )
        {
            const auto box = surface.mesh().bounding_box();
            if( std::fabs( box.min().value( axis ) - value ) < TOLERANCE
                && std::fabs( box.max().value( axis ) - value ) < TOLERANCE )
            {
                surfaces.push_back( surface.id() );
            }
        }
        return surfaces;
    }

    /// Displacement component left free in boundary_displacement
    inline const double FREE{ std::numeric_limits< double >::quiet_NaN() };

    /// Block property with one value per Block, in the model Block order
    template < typename Value >
    void add_block_values( BRep& model,
        PHYSICAL_PROPERTY_NAME property,
        std::string_view name,
        absl::Span< const Value > block_values )
    {
        const uuid attribute_id;
        index_t block_index{ 0 };
        for( const auto& block : model.blocks() )
        {
            AttributeValues< Value > values;
            values.default_value = block_values[block_index++];
            block.mesh()
                .polyhedron_attribute_manager()
                .template create_attribute< ConstantAttribute, Value >(
                    name, attribute_id, values, {} );
        }
        BRepBuilder{ model }.set_physical_property(
            property, Block3D::component_type_static(), attribute_id );
    }

    template < typename Value >
    void add_block_property( BRep& model,
        PHYSICAL_PROPERTY_NAME property,
        std::string_view name,
        Value value )
    {
        const std::vector< Value > values( model.nb_blocks(), value );
        add_block_values< Value >( model, property, name, values );
    }

    /// Surface property with one value per group of Surfaces
    template < typename Value >
    void add_surface_property( BRep& model,
        PHYSICAL_PROPERTY_NAME property,
        std::string_view name,
        const std::vector< std::pair< std::vector< uuid >, Value > >&
            surface_values )
    {
        const uuid attribute_id;
        for( const auto& [surfaces, value] : surface_values )
        {
            AttributeValues< Value > values;
            values.default_value = value;
            for( const auto& surface : surfaces )
            {
                model.surface( surface )
                    .mesh()
                    .polygon_attribute_manager()
                    .template create_attribute< ConstantAttribute, Value >(
                        name, attribute_id, values, {} );
            }
        }
        BRepBuilder{ model }.set_physical_property(
            property, Surface3D::component_type_static(), attribute_id );
    }

    /// Surfaces on the min or max face of the model bounding box
    inline std::vector< uuid > face(
        const BRep& model, local_index_t axis, bool is_max )
    {
        const auto box = model.bounding_box();
        return surfaces_on_plane( model, axis,
            is_max ? box.max().value( axis ) : box.min().value( axis ) );
    }

    /// Normal displacement blocked on the given faces (axis, is max)
    inline void add_rollers( BRep& model,
        const std::vector< std::pair< local_index_t, bool > >& faces )
    {
        std::vector< std::pair< std::vector< uuid >, std::array< double, 3 > > >
            displacements;
        for( const auto& [axis, is_max] : faces )
        {
            std::array< double, 3 > displacement{ FREE, FREE, FREE };
            displacement[axis] = 0;
            displacements.emplace_back(
                face( model, axis, is_max ), displacement );
        }
        add_surface_property( model,
            PHYSICAL_PROPERTY_NAME::boundary_displacement,
            "boundary_displacement", displacements );
    }

    /*!
     * nb_blocks Blocks of hexahedra side by side along x from the origin,
     * each one of the given cells. One quadrangle Surface per Block face:
     * a face shared by two Blocks is one Surface bounding both.
     */
    inline BRep box_model( std::array< index_t, 3 > cells,
        std::array< double, 3 > cell_length,
        index_t nb_blocks = 1 )
    {
        BRep model;
        BRepBuilder builder{ model };
        const std::array< index_t, 3 > nb_vertices{ nb_blocks * cells[0] + 1,
            cells[1] + 1, cells[2] + 1 };
        static_cast< void >( builder.create_unique_vertices(
            nb_vertices[0] * nb_vertices[1] * nb_vertices[2] ) );
        // Unique vertex of a vertex of a Block grid
        const auto unique_vertex = [&nb_vertices, &cells]( index_t block_index,
                                       std::array< index_t, 3 > index ) {
            return index[0] + block_index * cells[0]
                   + nb_vertices[0] * ( index[1] + nb_vertices[1] * index[2] );
        };
        std::vector< uuid > blocks;
        for( const auto block_index : Range{ nb_blocks } )
        {
            const auto& block =
                model.block( builder.add_block( MeshFactory::default_impl(
                    RegularGrid3D::type_name_static() ) ) );
            blocks.push_back( block.id() );
            builder.block_mesh_builder< RegularGrid3D >( block )
                ->initialize_grid(
                    Point3D{
                        { block_index * cells[0] * cell_length[0], 0, 0 } },
                    cells, cell_length );
            const auto& grid = block.mesh< RegularGrid3D >();
            for( const auto vertex : Range{ grid.nb_vertices() } )
            {
                builder.set_unique_vertex( { block.component_id(), vertex },
                    unique_vertex(
                        block_index, grid.vertex_indices( vertex ) ) );
            }
        }
        for( const auto block_index : Range{ nb_blocks } )
        {
            const auto& block = model.block( blocks[block_index] );
            const auto& grid = block.mesh< RegularGrid3D >();
            for( const auto axis : LRange{ 3 } )
            {
                const auto first =
                    static_cast< local_index_t >( ( axis + 1 ) % 3 );
                const auto second =
                    static_cast< local_index_t >( ( axis + 2 ) % 3 );
                for( const auto side : { index_t{ 0 }, cells[axis] } )
                {
                    if( axis == 0 && side == 0 && block_index != 0 )
                    {
                        // Max x face of the previous Block
                        continue;
                    }
                    const auto& surface = model.surface(
                        builder.add_surface( MeshFactory::default_impl(
                            PolygonalSurface3D::type_name_static() ) ) );
                    auto surface_builder =
                        builder.surface_mesh_builder< PolygonalSurface3D >(
                            surface );
                    std::vector< std::vector< index_t > > face_vertices(
                        cells[first] + 1,
                        std::vector< index_t >( cells[second] + 1 ) );
                    for( const auto first_index : Range{ cells[first] + 1 } )
                    {
                        for( const auto second_index :
                            Range{ cells[second] + 1 } )
                        {
                            std::array< index_t, 3 > index;
                            index[axis] = side;
                            index[first] = first_index;
                            index[second] = second_index;
                            const auto surface_vertex =
                                surface_builder->create_point(
                                    grid.point( grid.vertex_index( index ) ) );
                            builder.set_unique_vertex(
                                { surface.component_id(), surface_vertex },
                                unique_vertex( block_index, index ) );
                            face_vertices[first_index][second_index] =
                                surface_vertex;
                        }
                    }
                    for( const auto first_index : Range{ cells[first] } )
                    {
                        for( const auto second_index : Range{ cells[second] } )
                        {
                            surface_builder->create_polygon(
                                { face_vertices[first_index][second_index],
                                    face_vertices[first_index + 1]
                                                 [second_index],
                                    face_vertices[first_index + 1]
                                                 [second_index + 1],
                                    face_vertices[first_index]
                                                 [second_index + 1] } );
                        }
                    }
                    builder.add_surface_block_boundary_relationship(
                        surface, block );
                    if( axis == 0 && side == cells[0]
                        && block_index + 1 < nb_blocks )
                    {
                        builder.add_surface_block_boundary_relationship(
                            surface, model.block( blocks[block_index + 1] ) );
                    }
                }
            }
        }
        return model;
    }

    /// Constant boundary pressures, one value per group of Surfaces
    inline void add_boundary_pressures( BRep& model,
        absl::Span< const std::pair< std::vector< uuid >, double > >
            surface_pressures )
    {
        const uuid attribute_id;
        for( const auto& [surfaces, pressure] : surface_pressures )
        {
            AttributeValues< double > values;
            values.default_value = pressure;
            for( const auto& surface : surfaces )
            {
                model.surface( surface )
                    .mesh()
                    .polygon_attribute_manager()
                    .create_attribute< ConstantAttribute, double >(
                        "boundary_pressure", attribute_id, values, {} );
            }
        }
        BRepBuilder{ model }.set_physical_property(
            PHYSICAL_PROPERTY_NAME::boundary_pressure,
            Surface3D::component_type_static(), attribute_id );
    }

    inline std::shared_ptr< SinglePhaseFlow > water_flow(
        double compressibility )
    {
        auto fluid = std::make_shared< SinglePhaseFluid >(
            std::vector< PHASE >{ PHASE::water },
            std::vector< FluidComponent >{ { "water", 0.018 } }, 1000., 1e-3,
            compressibility, 0., 0. );
        auto flow = std::make_shared< SinglePhaseFlow >();
        flow->set_fluid( fluid );
        return flow;
    }
} // namespace geode::test
