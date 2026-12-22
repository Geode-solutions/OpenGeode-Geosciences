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

#include <array>
#include <cmath>
#include <optional>
#include <string_view>
#include <vector>

#include <absl/algorithm/container.h>
#include <absl/types/span.h>

#include <geode/basic/logger.hpp>
#include <geode/basic/range.hpp>

#include <geode/geometry/point.hpp>
#include <geode/geometry/vector.hpp>

#include <geode/mesh/builder/polyhedral_solid_builder.hpp>
#include <geode/mesh/builder/regular_grid_solid_builder.hpp>
#include <geode/mesh/core/detail/geode_elements.hpp>
#include <geode/mesh/core/polyhedral_solid.hpp>
#include <geode/mesh/core/regular_grid_solid.hpp>

#include <geode/geosciences/simulation/common.hpp>
#include <geode/geosciences/simulation/helpers/detail/csmp_mesh.hpp>

namespace
{
    using geode::detail::CSMP_VOLUME_ELEMENT;
    using Facets = std::vector< std::vector< geode::local_index_t > >;

    template < typename ReferenceFacets >
    Facets to_facets( const ReferenceFacets& reference )
    {
        Facets facets;
        for( const auto& facet : reference )
        {
            facets.emplace_back( facet.begin(), facet.end() );
        }
        return facets;
    }

    // Mirrors the points through the plane x = 0
    std::vector< geode::Point3D > mirrored(
        absl::Span< const geode::Point3D > points )
    {
        std::vector< geode::Point3D > result;
        for( const auto& point : points )
        {
            result.emplace_back( std::array< double, 3 >{
                -point.value( 0 ), point.value( 1 ), point.value( 2 ) } );
        }
        return result;
    }

    // Polyhedral solid with a single polyhedron using every point, in order
    std::unique_ptr< geode::PolyhedralSolid3D > single_cell(
        absl::Span< const geode::Point3D > points, const Facets& facets )
    {
        auto mesh = geode::PolyhedralSolid3D::create();
        auto builder = geode::PolyhedralSolidBuilder3D::create( *mesh );
        std::vector< geode::index_t > vertices;
        for( const auto& point : points )
        {
            vertices.push_back( builder->create_point( point ) );
        }
        static_cast< void >( builder->create_polyhedron( vertices, facets ) );
        return mesh;
    }

    // Same corners as orient() in csmp_mesh.cpp
    std::array< geode::local_index_t, 4 > orientation_corners(
        CSMP_VOLUME_ELEMENT type )
    {
        if( type == CSMP_VOLUME_ELEMENT::pyramid
            || type == CSMP_VOLUME_ELEMENT::hexahedron )
        {
            return { 0, 1, 3, 4 };
        }
        return { 0, 1, 2, 3 };
    }

    double csmp_signed_volume( const geode::SolidMesh3D& mesh,
        const geode::detail::CsmpVolumeElement& element )
    {
        const auto corners = orientation_corners( element.type );
        const auto& vertices = element.vertices;
        const auto& origin = mesh.point( vertices[corners[0]] );
        const geode::Vector3D edge0{ origin,
            mesh.point( vertices[corners[1]] ) };
        const geode::Vector3D edge1{ origin,
            mesh.point( vertices[corners[2]] ) };
        const geode::Vector3D edge2{ origin,
            mesh.point( vertices[corners[3]] ) };
        return edge0.cross( edge1 ).dot( edge2 );
    }

    Facets csmp_facets( CSMP_VOLUME_ELEMENT type )
    {
        switch( type )
        {
            case CSMP_VOLUME_ELEMENT::tetrahedron:
                return to_facets( geode::detail::TETRAHEDRON_FACET_VERTICES );
            case CSMP_VOLUME_ELEMENT::pyramid:
                return to_facets( geode::detail::PYRAMID_FACET_VERTICES );
            case CSMP_VOLUME_ELEMENT::prism:
                return to_facets( geode::detail::PRISM_FACET_VERTICES );
            case CSMP_VOLUME_ELEMENT::hexahedron:
                return to_facets( geode::detail::HEXAHEDRON_FACET_VERTICES );
        }
        return {};
    }

    // Every element facet, in the reference (CSMP) order, turns the same way
    // around the cell: a wrong vertex swap twists or flips some facets
    bool has_consistent_facets( const geode::SolidMesh3D& mesh,
        const geode::detail::CsmpVolumeElement& element )
    {
        const auto& vertices = element.vertices;
        geode::Vector3D center;
        for( const auto vertex : vertices )
        {
            center += geode::Vector3D{ mesh.point( vertex ) };
        }
        center /= static_cast< double >( vertices.size() );
        std::optional< bool > outward;
        for( const auto& facet : csmp_facets( element.type ) )
        {
            geode::Vector3D normal;
            geode::Vector3D facet_center;
            for( const auto local : geode::Indices{ facet } )
            {
                const geode::Vector3D point{ mesh.point(
                    vertices[facet[local]] ) };
                const geode::Vector3D next{ mesh.point(
                    vertices[facet[( local + 1 ) % facet.size()]] ) };
                normal += point.cross( next );
                facet_center += point;
            }
            facet_center /= static_cast< double >( facet.size() );
            const auto side = normal.dot( facet_center - center );
            if( std::fabs( side ) < 1e-12 )
            {
                return false;
            }
            if( !outward )
            {
                outward = side > 0;
            }
            else if( outward.value() != ( side > 0 ) )
            {
                return false;
            }
        }
        return true;
    }

    void check_element( const geode::SolidMesh3D& mesh,
        geode::index_t polyhedron,
        CSMP_VOLUME_ELEMENT expected_type,
        std::string_view name )
    {
        const auto element =
            geode::detail::csmp_volume_element( mesh, polyhedron );
        geode::OpenGeodeGeosciencesSimulationException::test(
            element.has_value(), "[Test] ", name, " should be a CSMP element" );
        geode::OpenGeodeGeosciencesSimulationException::test(
            element->type == expected_type, "[Test] ", name,
            " has a wrong CSMP element type" );
        const auto polyhedron_vertices = mesh.polyhedron_vertices( polyhedron );
        std::vector< geode::index_t > expected{ polyhedron_vertices.begin(),
            polyhedron_vertices.end() };
        std::vector< geode::index_t > result{ element->vertices.begin(),
            element->vertices.end() };
        absl::c_sort( expected );
        absl::c_sort( result );
        geode::OpenGeodeGeosciencesSimulationException::test(
            expected == result, "[Test] ", name,
            " CSMP vertices should be a permutation of its vertices" );
        geode::OpenGeodeGeosciencesSimulationException::test(
            csmp_signed_volume( mesh, element.value() ) > 0, "[Test] ", name,
            " should have a positive CSMP volume" );
        geode::OpenGeodeGeosciencesSimulationException::test(
            has_consistent_facets( mesh, element.value() ), "[Test] ", name,
            " CSMP facets should all be oriented the same way" );
    }

    void check_cell( absl::Span< const geode::Point3D > points,
        const Facets& facets,
        CSMP_VOLUME_ELEMENT expected_type,
        std::string_view name )
    {
        const auto reference = single_cell( points, facets );
        check_element( *reference, 0, expected_type, name );
        const auto mirror = single_cell( mirrored( points ), facets );
        check_element( *mirror, 0, expected_type, name );
    }

    void test_tetrahedron()
    {
        const std::array< geode::Point3D, 4 > points{
            geode::Point3D{ { 0, 0, 0 } }, geode::Point3D{ { 1, 0, 0 } },
            geode::Point3D{ { 0, 1, 0 } }, geode::Point3D{ { 0, 0, 1 } }
        };
        check_cell( points,
            to_facets( geode::detail::TETRAHEDRON_FACET_VERTICES ),
            CSMP_VOLUME_ELEMENT::tetrahedron, "Tetrahedron" );
    }

    void test_pyramid()
    {
        const std::array< geode::Point3D, 5 > points{ geode::Point3D{
                                                          { 0, 0, 0 } },
            geode::Point3D{ { 1, 0, 0 } }, geode::Point3D{ { 1, 1, 0 } },
            geode::Point3D{ { 0, 1, 0 } }, geode::Point3D{ { 0.5, 0.5, 1 } } };
        check_cell( points, to_facets( geode::detail::PYRAMID_FACET_VERTICES ),
            CSMP_VOLUME_ELEMENT::pyramid, "Pyramid" );
    }

    void test_prism()
    {
        const std::array< geode::Point3D, 6 > points{
            geode::Point3D{ { 0, 0, 0 } }, geode::Point3D{ { 1, 0, 0 } },
            geode::Point3D{ { 0, 1, 0 } }, geode::Point3D{ { 0, 0, 1 } },
            geode::Point3D{ { 1, 0, 1 } }, geode::Point3D{ { 0, 1, 1 } }
        };
        check_cell( points, to_facets( geode::detail::PRISM_FACET_VERTICES ),
            CSMP_VOLUME_ELEMENT::prism, "Prism" );
    }

    const std::array< geode::Point3D, 8 >& hexahedron_points()
    {
        static const std::array< geode::Point3D, 8 > points{
            geode::Point3D{ { 0, 0, 0 } }, geode::Point3D{ { 1, 0, 0 } },
            geode::Point3D{ { 1, 1, 0 } }, geode::Point3D{ { 0, 1, 0 } },
            geode::Point3D{ { 0, 0, 1 } }, geode::Point3D{ { 1, 0, 1 } },
            geode::Point3D{ { 1, 1, 1 } }, geode::Point3D{ { 0, 1, 1 } }
        };
        return points;
    }

    void test_hexahedron()
    {
        check_cell( hexahedron_points(),
            to_facets( geode::detail::HEXAHEDRON_FACET_VERTICES ),
            CSMP_VOLUME_ELEMENT::hexahedron, "Hexahedron" );
    }

    // Same hexahedron, its vertices listed in another order
    void test_shuffled_hexahedron()
    {
        const std::array< geode::local_index_t, 8 > order{ 6, 2, 7, 0, 5, 3, 1,
            4 };
        std::array< geode::local_index_t, 8 > position{};
        std::vector< geode::Point3D > points;
        for( const auto local : geode::LRange{ 8 } )
        {
            position[order[local]] = local;
            points.push_back( hexahedron_points()[order[local]] );
        }
        Facets facets;
        for( const auto& facet : geode::detail::HEXAHEDRON_FACET_VERTICES )
        {
            auto& shuffled = facets.emplace_back();
            for( const auto vertex : facet )
            {
                shuffled.push_back( position[vertex] );
            }
        }
        check_cell( points, facets, CSMP_VOLUME_ELEMENT::hexahedron,
            "Shuffled hexahedron" );
    }

    void check_rejected( absl::Span< const geode::Point3D > points,
        const Facets& facets,
        std::string_view name )
    {
        const auto mesh = single_cell( points, facets );
        geode::OpenGeodeGeosciencesSimulationException::test(
            !geode::detail::csmp_volume_element( *mesh, 0 ), "[Test] ", name,
            " should not be a CSMP element" );
    }

    // Hexagonal pyramid: 7 vertices
    void test_seven_vertices()
    {
        std::vector< geode::Point3D > points{ geode::Point3D{ { 1, 0, 0 } },
            geode::Point3D{ { 0.5, 0.87, 0 } },
            geode::Point3D{ { -0.5, 0.87, 0 } }, geode::Point3D{ { -1, 0, 0 } },
            geode::Point3D{ { -0.5, -0.87, 0 } },
            geode::Point3D{ { 0.5, -0.87, 0 } },
            geode::Point3D{ { 0, 0, 1 } } };
        const Facets facets{ { 5, 4, 3, 2, 1, 0 }, { 0, 1, 6 }, { 1, 2, 6 },
            { 2, 3, 6 }, { 3, 4, 6 }, { 4, 5, 6 }, { 5, 0, 6 } };
        check_rejected( points, facets, "Hexagonal pyramid" );
    }

    // Hexagonal bipyramid: 8 vertices but triangular facets only
    void test_eight_vertices_not_hexahedron()
    {
        std::vector< geode::Point3D > points{ geode::Point3D{ { 1, 0, 0 } },
            geode::Point3D{ { 0.5, 0.87, 0 } },
            geode::Point3D{ { -0.5, 0.87, 0 } }, geode::Point3D{ { -1, 0, 0 } },
            geode::Point3D{ { -0.5, -0.87, 0 } },
            geode::Point3D{ { 0.5, -0.87, 0 } }, geode::Point3D{ { 0, 0, 1 } },
            geode::Point3D{ { 0, 0, -1 } } };
        Facets facets;
        for( const auto vertex : geode::LRange{ 6 } )
        {
            const auto next =
                static_cast< geode::local_index_t >( ( vertex + 1 ) % 6 );
            facets.push_back( { vertex, next, 6 } );
            facets.push_back( { next, vertex, 7 } );
        }
        check_rejected( points, facets, "Hexagonal bipyramid" );
    }

    // Square antiprism: 8 vertices and quad facets, but no hexahedron
    void test_square_antiprism()
    {
        std::vector< geode::Point3D > points{ geode::Point3D{ { 1, 0, 0 } },
            geode::Point3D{ { 0, 1, 0 } }, geode::Point3D{ { -1, 0, 0 } },
            geode::Point3D{ { 0, -1, 0 } },
            geode::Point3D{ { 0.707, 0.707, 1 } },
            geode::Point3D{ { -0.707, 0.707, 1 } },
            geode::Point3D{ { -0.707, -0.707, 1 } },
            geode::Point3D{ { 0.707, -0.707, 1 } } };
        Facets facets{ { 0, 3, 2, 1 }, { 4, 5, 6, 7 } };
        for( const geode::local_index_t vertex : geode::LRange{ 4 } )
        {
            const auto next =
                static_cast< geode::local_index_t >( ( vertex + 1 ) % 4 );
            const auto top = static_cast< geode::local_index_t >( vertex + 4 );
            const auto next_top =
                static_cast< geode::local_index_t >( next + 4 );
            facets.push_back( { vertex, next, top } );
            facets.push_back( { top, next, next_top } );
        }
        check_rejected( points, facets, "Square antiprism" );
    }

    void check_grid( const std::array< geode::Vector3D, 3 >& directions,
        std::string_view name )
    {
        auto grid = geode::RegularGrid3D::create();
        geode::RegularGridBuilder3D::create( *grid )->initialize_grid(
            geode::Point3D{ { 1, 2, 3 } }, { 2, 3, 2 }, directions );
        for( const auto cell : geode::Range{ grid->nb_polyhedra() } )
        {
            check_element( *grid, cell, CSMP_VOLUME_ELEMENT::hexahedron, name );
        }
    }

    void test_regular_grid()
    {
        check_grid(
            { geode::Vector3D{ { 1, 0, 0 } }, geode::Vector3D{ { 0, 2, 0 } },
                geode::Vector3D{ { 0, 0, 0.5 } } },
            "RegularGrid cell" );
        check_grid(
            { geode::Vector3D{ { -1, 0, 0 } }, geode::Vector3D{ { 0, 2, 0 } },
                geode::Vector3D{ { 0, 0, 0.5 } } },
            "Left-handed RegularGrid cell" );
    }
} // namespace

int main()
{
    try
    {
        geode::OpenGeodeGeosciencesSimulationLibrary::initialize();
        test_tetrahedron();
        test_pyramid();
        test_prism();
        test_hexahedron();
        test_shuffled_hexahedron();
        test_seven_vertices();
        test_eight_vertices_not_hexahedron();
        test_square_antiprism();
        test_regular_grid();

        geode::Logger::info( "TEST SUCCESS" );
        return 0;
    }
    catch( ... )
    {
        return geode::geode_lippincott();
    }
}
