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

#include <geode/geosciences/simulation/helpers/detail/csmp_mesh.hpp>

#include <array>
#include <utility>

#include <absl/algorithm/container.h>
#include <absl/types/span.h>

#include <geode/basic/range.hpp>

#include <geode/geometry/vector.hpp>

#include <geode/mesh/core/detail/geode_elements.hpp>
#include <geode/mesh/core/solid_mesh.hpp>

#include <geode/model/mixin/core/surface.hpp>
#include <geode/model/representation/core/brep.hpp>

namespace
{
    using Vertices = absl::InlinedVector< geode::index_t, 8 >;
    using Facets = absl::InlinedVector< geode::PolyhedronFacetVertices, 6 >;

    Facets polyhedron_facets(
        const geode::SolidMesh3D& mesh, geode::index_t polyhedron )
    {
        Facets facets;
        for( const auto facet :
            geode::LRange{ mesh.nb_polyhedron_facets( polyhedron ) } )
        {
            facets.push_back(
                mesh.polyhedron_facet_vertices( { polyhedron, facet } ) );
        }
        return facets;
    }

    bool are_adjacent(
        const Facets& facets, geode::index_t vertex0, geode::index_t vertex1 )
    {
        for( const auto& facet : facets )
        {
            for( const auto index : geode::Indices{ facet } )
            {
                const auto next = facet[( index + 1 ) % facet.size()];
                if( ( facet[index] == vertex0 && next == vertex1 )
                    || ( facet[index] == vertex1 && next == vertex0 ) )
                {
                    return true;
                }
            }
        }
        return false;
    }

    // Vertices of the facet opposite to the base, in the base order: the
    // only neighbor of each base vertex outside the base
    std::optional< Vertices > opposite_vertices( const Facets& facets,
        absl::Span< const geode::index_t > polyhedron_vertices,
        absl::Span< const geode::index_t > base )
    {
        Vertices opposite;
        for( const auto base_vertex : base )
        {
            std::optional< geode::index_t > neighbor;
            for( const auto vertex : polyhedron_vertices )
            {
                if( absl::c_linear_search( base, vertex )
                    || !are_adjacent( facets, base_vertex, vertex ) )
                {
                    continue;
                }
                if( neighbor )
                {
                    return std::nullopt;
                }
                neighbor = vertex;
            }
            if( !neighbor )
            {
                return std::nullopt;
            }
            opposite.push_back( neighbor.value() );
        }
        return opposite;
    }

    template < typename ReferenceFacets >
    bool has_reference_facets( const Facets& facets,
        const Vertices& ordered,
        const ReferenceFacets& reference_facets )
    {
        return absl::c_all_of(
            reference_facets, [&facets, &ordered]( const auto& reference ) {
                return absl::c_any_of(
                    facets, [&ordered, &reference]( const auto& facet ) {
                        return facet.size() == reference.size()
                               && absl::c_all_of( reference,
                                   [&facet, &ordered]( const auto vertex ) {
                                       return absl::c_linear_search(
                                           facet, ordered[vertex] );
                                   } );
                    } );
            } );
    }

    double signed_volume( const geode::SolidMesh3D& mesh,
        const Vertices& vertices,
        std::array< geode::local_index_t, 4 > corners )
    {
        const auto& origin = mesh.point( vertices[corners[0]] );
        const geode::Vector3D edge0{ origin,
            mesh.point( vertices[corners[1]] ) };
        const geode::Vector3D edge1{ origin,
            mesh.point( vertices[corners[2]] ) };
        const geode::Vector3D edge2{ origin,
            mesh.point( vertices[corners[3]] ) };
        return edge0.cross( edge1 ).dot( edge2 );
    }

    const geode::PolyhedronFacetVertices* find_facet(
        const Facets& facets, geode::local_index_t nb_vertices )
    {
        const auto facet =
            absl::c_find_if( facets, [nb_vertices]( const auto& candidate ) {
                return candidate.size() == nb_vertices;
            } );
        return facet == facets.end() ? nullptr : &*facet;
    }

    // Base facet followed by its opposite vertices
    std::optional< Vertices > extruded_vertices( const Facets& facets,
        absl::Span< const geode::index_t > polyhedron_vertices,
        geode::local_index_t base_size )
    {
        const auto* base = find_facet( facets, base_size );
        if( base == nullptr )
        {
            return std::nullopt;
        }
        const auto opposite =
            opposite_vertices( facets, polyhedron_vertices, *base );
        if( !opposite )
        {
            return std::nullopt;
        }
        Vertices ordered{ base->begin(), base->end() };
        ordered.insert( ordered.end(), opposite->begin(), opposite->end() );
        return ordered;
    }

    std::optional< Vertices > pyramid_vertices( const Facets& facets,
        absl::Span< const geode::index_t > polyhedron_vertices )
    {
        const auto* base = find_facet( facets, 4 );
        if( base == nullptr )
        {
            return std::nullopt;
        }
        Vertices ordered{ base->begin(), base->end() };
        for( const auto vertex : polyhedron_vertices )
        {
            if( !absl::c_linear_search( *base, vertex ) )
            {
                ordered.push_back( vertex );
            }
        }
        return ordered;
    }

    std::optional< geode::detail::CsmpVolumeElement > ordered_element(
        const geode::SolidMesh3D& mesh, geode::index_t polyhedron )
    {
        const auto polyhedron_vertices = mesh.polyhedron_vertices( polyhedron );
        const auto facets = polyhedron_facets( mesh, polyhedron );
        switch( polyhedron_vertices.size() )
        {
            case 5: {
                const auto ordered =
                    pyramid_vertices( facets, polyhedron_vertices );
                if( ordered
                    && has_reference_facets( facets, ordered.value(),
                        geode::detail::PYRAMID_FACET_VERTICES ) )
                {
                    return geode::detail::CsmpVolumeElement{
                        geode::detail::CSMP_VOLUME_ELEMENT::pyramid,
                        ordered.value()
                    };
                }
                return std::nullopt;
            }
            case 6: {
                const auto ordered =
                    extruded_vertices( facets, polyhedron_vertices, 3 );
                if( ordered
                    && has_reference_facets( facets, ordered.value(),
                        geode::detail::PRISM_FACET_VERTICES ) )
                {
                    return geode::detail::CsmpVolumeElement{
                        geode::detail::CSMP_VOLUME_ELEMENT::prism,
                        ordered.value()
                    };
                }
                return std::nullopt;
            }
            case 8: {
                const auto ordered =
                    extruded_vertices( facets, polyhedron_vertices, 4 );
                if( ordered
                    && has_reference_facets( facets, ordered.value(),
                        geode::detail::HEXAHEDRON_FACET_VERTICES ) )
                {
                    return geode::detail::CsmpVolumeElement{
                        geode::detail::CSMP_VOLUME_ELEMENT::hexahedron,
                        ordered.value()
                    };
                }
                return std::nullopt;
            }
            default:
                return std::nullopt;
        }
    }

    // Mirrors the element when its volume is negative
    void orient( const geode::SolidMesh3D& mesh,
        geode::detail::CsmpVolumeElement& element )
    {
        auto& vertices = element.vertices;
        switch( element.type )
        {
            case geode::detail::CSMP_VOLUME_ELEMENT::tetrahedron:
                if( signed_volume( mesh, vertices, { 0, 1, 2, 3 } ) < 0 )
                {
                    std::swap( vertices[1], vertices[2] );
                }
                return;
            case geode::detail::CSMP_VOLUME_ELEMENT::pyramid:
                if( signed_volume( mesh, vertices, { 0, 1, 3, 4 } ) < 0 )
                {
                    std::swap( vertices[1], vertices[3] );
                }
                return;
            case geode::detail::CSMP_VOLUME_ELEMENT::prism:
                if( signed_volume( mesh, vertices, { 0, 1, 2, 3 } ) < 0 )
                {
                    std::swap( vertices[1], vertices[2] );
                    std::swap( vertices[4], vertices[5] );
                }
                return;
            case geode::detail::CSMP_VOLUME_ELEMENT::hexahedron:
                if( signed_volume( mesh, vertices, { 0, 1, 3, 4 } ) < 0 )
                {
                    std::swap( vertices[1], vertices[3] );
                    std::swap( vertices[5], vertices[7] );
                }
                return;
        }
    }
} // namespace

namespace geode::detail
{
    std::optional< CsmpVolumeElement > csmp_volume_element(
        const SolidMesh3D& mesh, index_t polyhedron )
    {
        std::optional< CsmpVolumeElement > element;
        if( mesh.nb_polyhedron_vertices( polyhedron ) == 4 )
        {
            const auto vertices = mesh.polyhedron_vertices( polyhedron );
            element = CsmpVolumeElement{ CSMP_VOLUME_ELEMENT::tetrahedron,
                { vertices.begin(), vertices.end() } };
        }
        else
        {
            element = ordered_element( mesh, polyhedron );
        }
        if( element )
        {
            orient( mesh, element.value() );
        }
        return element;
    }

    bool is_csmp_boundary_surface( const BRep& model, const Surface3D& surface )
    {
        return model.nb_incidences( surface.id() ) == 1;
    }
} // namespace geode::detail
