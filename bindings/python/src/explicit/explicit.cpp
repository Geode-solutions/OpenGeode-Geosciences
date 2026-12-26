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

#include <geode/bindings/python/common.hpp>

#include <pybind11/iostream.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "geometry/crs.hpp"
#include "geometry/crs_helper.hpp"
#include "geometry/dip_and_azimuth.hpp"

#include "mixin/builder/embedded_wells_builder.hpp"
#include "mixin/builder/fault_blocks_builder.hpp"
#include "mixin/builder/faults_builder.hpp"
#include "mixin/builder/horizons_builder.hpp"
#include "mixin/builder/stratigraphic_units_builder.hpp"

#include "mixin/core/embedded_well.hpp"
#include "mixin/core/embedded_wells.hpp"
#include "mixin/core/fault.hpp"
#include "mixin/core/fault_block.hpp"
#include "mixin/core/fault_blocks.hpp"
#include "mixin/core/faults.hpp"
#include "mixin/core/horizon.hpp"
#include "mixin/core/horizons.hpp"
#include "mixin/core/stratigraphic_unit.hpp"
#include "mixin/core/stratigraphic_units.hpp"

#include "representation/builder/cross_section_builder.hpp"
#include "representation/builder/helpers/structural_model_fault_blocks_builder.hpp"
#include "representation/builder/structural_model_builder.hpp"
#include "representation/builder/well_builder.hpp"

#include "representation/core/cross_section.hpp"
#include "representation/core/structural_model.hpp"
#include "representation/core/well.hpp"

#include "representation/io/cross_section.hpp"
#include "representation/io/structural_model.hpp"
#include "representation/io/well.hpp"

PYBIND11_MODULE( opengeode_geosciences_py_explicit, module )
{
    module.doc() =
        "Explicit geosciences models of OpenGeode-Geosciences: StructuralModel "
        "(a BRep with Faults, Horizons, FaultBlocks, StratigraphicUnits and "
        "EmbeddedWells), "
        "CrossSection (the 2D equivalent on a Section) and Well (the 1D "
        "equivalent on a Wire), their builders "
        "(StructuralModelBuilder, CrossSectionBuilder, WellBuilder, and "
        "build_structural_model_fault_blocks grouping the Blocks into "
        "FaultBlocks), the functions loading "
        "and saving them (load_structural_model, save_cross_section...) and "
        "the geographic coordinate systems (GeographicCoordinateSystemInfo, "
        "GeographicCoordinateSystem2D/3D, and the functions assigning or "
        "converting them on meshes, models and grids), and the conversion "
        "of a dip and a dip azimuth into vectors (dip_vector, strike_vector, "
        "upward_plane_normal). Call "
        "OpenGeodeGeosciencesExplicitLibrary.initialize() before using the "
        "module.";
    geode::import_binding_dependency( module, "opengeode" );
    pybind11::class_< geode::OpenGeodeGeosciencesExplicitLibrary >( module,
        "OpenGeodeGeosciencesExplicitLibrary",
        "Initialization of the explicit geosciences module" )
        .def_static( "initialize",
            &geode::OpenGeodeGeosciencesExplicitLibrary::initialize,
            "Register the StructuralModel, CrossSection and Well native "
            "formats (og_strm, og_xsctn, og_well) in the factories; also "
            "initializes OpenGeodeModelLibrary. Calling it again has no "
            "effect" );
    geode::define_fault_block( module );
    geode::define_fault( module );
    geode::define_horizon( module );
    geode::define_stratigraphic_unit( module );
    geode::define_embedded_well( module );
    geode::define_fault_blocks( module );
    geode::define_faults( module );
    geode::define_horizons( module );
    geode::define_stratigraphic_units( module );
    geode::define_embedded_wells( module );

    geode::define_fault_blocks_builder( module );
    geode::define_faults_builder( module );
    geode::define_horizons_builder( module );
    geode::define_stratigraphic_units_builder( module );
    geode::define_embedded_wells_builder( module );

    geode::define_structural_model( module );
    geode::define_cross_section( module );
    geode::define_well( module );

    geode::define_structural_model_builder( module );
    geode::define_cross_section_builder( module );
    geode::define_well_builder( module );
    geode::define_structural_model_fault_blocks_builder( module );

    geode::define_structural_model_io( module );
    geode::define_cross_section_io( module );
    geode::define_well_io( module );

    geode::define_crs( module );
    geode::define_crs_helper( module );
    geode::define_dip_and_azimuth( module );
    geode::document_missing_constructors( module );
}
