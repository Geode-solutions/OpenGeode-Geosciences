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

#include <geode/basic/assert.hpp>
#include <geode/basic/logger.hpp>

#include <geode/geosciences/explicit/mixin/builder/horizons_builder.hpp>
#include <geode/geosciences/explicit/mixin/builder/stratigraphic_units_builder.hpp>
#include <geode/geosciences/explicit/mixin/core/horizons.hpp>
#include <geode/geosciences/explicit/mixin/core/stratigraphic_units.hpp>

namespace
{
    class TestHorizons1D : public geode::Horizons1D
    {
    public:
        TestHorizons1D() = default;
    };

    class TestHorizonsBuilder1D : public geode::HorizonsBuilder1D
    {
    public:
        explicit TestHorizonsBuilder1D( TestHorizons1D& horizons )
            : geode::HorizonsBuilder1D( horizons )
        {
        }

        using geode::HorizonsBuilder1D::create_horizon;
        using geode::HorizonsBuilder1D::delete_horizon;
    };

    class TestStratigraphicUnits1D : public geode::StratigraphicUnits1D
    {
    public:
        TestStratigraphicUnits1D() = default;
    };

    class TestStratigraphicUnitsBuilder1D
        : public geode::StratigraphicUnitsBuilder1D
    {
    public:
        explicit TestStratigraphicUnitsBuilder1D(
            TestStratigraphicUnits1D& units )
            : geode::StratigraphicUnitsBuilder1D( units )
        {
        }

        using geode::StratigraphicUnitsBuilder1D::create_stratigraphic_unit;
        using geode::StratigraphicUnitsBuilder1D::delete_stratigraphic_unit;
    };

    void test_horizons_1d()
    {
        TestHorizons1D horizons;
        TestHorizonsBuilder1D builder{ horizons };
        const auto id0 = builder.create_horizon();
        const auto id1 = builder.create_horizon();
        geode::OpenGeodeGeosciencesExplicitException::test(
            horizons.nb_horizons() == 2, "Should have 2 Horizon1D" );
        geode::OpenGeodeGeosciencesExplicitException::test(
            horizons.has_horizon( id0 ) && horizons.has_horizon( id1 ),
            "Horizon1D should be found by id" );
        builder.set_horizon_name( horizons.horizon( id0 ), "top" );
        builder.set_horizon_name( horizons.horizon( id1 ), "base" );
        geode::OpenGeodeGeosciencesExplicitException::test(
            horizons.horizon( id0 ).name() == "top"
                && horizons.horizon( id1 ).name() == "base",
            "Wrong Horizon1D names" );
        geode::OpenGeodeGeosciencesExplicitException::test(
            geode::Horizon1D::component_type_static().get() == "Horizon",
            "Horizon1D component type should be Horizon" );
        builder.set_horizon_active( horizons.horizon( id1 ), false );
        geode::OpenGeodeGeosciencesExplicitException::test(
            horizons.nb_active_horizons() == 1,
            "Should have 1 active Horizon1D" );
        builder.delete_horizon( horizons.horizon( id0 ) );
        geode::OpenGeodeGeosciencesExplicitException::test(
            horizons.nb_horizons() == 1 && !horizons.has_horizon( id0 ),
            "Horizon1D should have been removed" );
    }

    void test_stratigraphic_units_1d()
    {
        TestStratigraphicUnits1D units;
        TestStratigraphicUnitsBuilder1D builder{ units };
        const auto id0 = builder.create_stratigraphic_unit();
        const auto id1 = builder.create_stratigraphic_unit();
        geode::OpenGeodeGeosciencesExplicitException::test(
            units.nb_stratigraphic_units() == 2,
            "Should have 2 StratigraphicUnit1D" );
        geode::OpenGeodeGeosciencesExplicitException::test(
            units.has_stratigraphic_unit( id0 )
                && units.has_stratigraphic_unit( id1 ),
            "StratigraphicUnit1D should be found by id" );
        builder.set_stratigraphic_unit_name(
            units.stratigraphic_unit( id0 ), "sandstone" );
        builder.set_stratigraphic_unit_name(
            units.stratigraphic_unit( id1 ), "shale" );
        geode::OpenGeodeGeosciencesExplicitException::test(
            units.stratigraphic_unit( id0 ).name() == "sandstone"
                && units.stratigraphic_unit( id1 ).name() == "shale",
            "Wrong StratigraphicUnit1D names" );
        geode::OpenGeodeGeosciencesExplicitException::test(
            geode::StratigraphicUnit1D::component_type_static().get()
                == "StratigraphicUnit",
            "StratigraphicUnit1D component type should be StratigraphicUnit" );
        builder.set_stratigraphic_unit_active(
            units.stratigraphic_unit( id1 ), false );
        geode::OpenGeodeGeosciencesExplicitException::test(
            units.nb_active_stratigraphic_units() == 1,
            "Should have 1 active StratigraphicUnit1D" );
        builder.delete_stratigraphic_unit( units.stratigraphic_unit( id0 ) );
        geode::OpenGeodeGeosciencesExplicitException::test(
            units.nb_stratigraphic_units() == 1
                && !units.has_stratigraphic_unit( id0 ),
            "StratigraphicUnit1D should have been removed" );
    }
} // namespace

int main()
{
    try
    {
        geode::OpenGeodeGeosciencesExplicitLibrary::initialize();
        test_horizons_1d();
        test_stratigraphic_units_1d();

        geode::Logger::info( "TEST SUCCESS" );
        return 0;
    }
    catch( ... )
    {
        return geode::geode_lippincott();
    }
}
