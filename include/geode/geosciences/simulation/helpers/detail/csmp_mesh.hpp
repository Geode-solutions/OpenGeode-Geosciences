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

#include <optional>

#include <absl/container/inlined_vector.h>

#include <geode/geosciences/simulation/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( SolidMesh );
    FORWARD_DECLARATION_DIMENSION_CLASS( Surface );
    ALIAS_3D( SolidMesh );
    ALIAS_3D( Surface );
    class BRep;
} // namespace geode

namespace geode::detail
{
    enum struct CSMP_VOLUME_ELEMENT
    {
        tetrahedron,
        pyramid,
        prism,
        hexahedron
    };

    struct CsmpVolumeElement
    {
        CSMP_VOLUME_ELEMENT type;
        /// Mesh vertices in the CSMP element order, with a positive volume
        absl::InlinedVector< index_t, 8 > vertices;
    };

    /*!
     * CSMP element of a polyhedron, whatever its vertex order (e.g. the
     * lexicographic order of RegularGrid cells). No value if the polyhedron
     * is not a tetrahedron, a pyramid, a prism or a hexahedron.
     */
    [[nodiscard]] std::optional< CsmpVolumeElement >
        opengeode_geosciences_simulation_api csmp_volume_element(
            const SolidMesh3D& mesh, index_t polyhedron );

    /// A Surface bounding exactly one Block is a CSMP boundary
    [[nodiscard]] bool opengeode_geosciences_simulation_api
        is_csmp_boundary_surface( const BRep& model, const Surface3D& surface );
} // namespace geode::detail
