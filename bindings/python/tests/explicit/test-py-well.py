# -*- coding: utf-8 -*-
# Copyright (c) 2019 - 2026 Geode-solutions
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

import os
import tempfile

import geode_test_env

import opengeode
import opengeode_geosciences_py_explicit as geosciences

# The files written by the test, removed at exit
OUTPUT_DIRECTORY = tempfile.TemporaryDirectory()


def check(condition, message):
    if not condition:
        raise ValueError("[Test] " + message)


def check_raises(function, error, message):
    try:
        function()
    except error:
        return
    raise ValueError(f"[Test] {message} should raise {error.__name__}")


def output_path(name):
    return os.path.join(OUTPUT_DIRECTORY.name, name)


def build_chain():
    """Three Corners joined by two Lines, with vertices at 0, 1.5 and 4"""
    well = geosciences.Well()
    builder = geosciences.WellBuilder(well)
    corners = [builder.add_corner() for _ in range(3)]
    lines = [builder.add_line() for _ in range(2)]
    for index, abscissa in enumerate([0.0, 1.5, 4.0]):
        builder.corner_mesh_builder(well.corner(corners[index])).create_point(
            opengeode.Point1D([abscissa])
        )
    for index in range(2):
        line_builder = builder.line_mesh_builder(well.line(lines[index]))
        line_builder.create_point(opengeode.Point1D([[0.0, 1.5][index]]))
        line_builder.create_point(opengeode.Point1D([[1.5, 4.0][index]]))
        line_builder.create_edge_with_vertices(0, 1)
        builder.add_corner_line_boundary_relationship(
            well.corner(corners[index]), well.line(lines[index])
        )
        builder.add_corner_line_boundary_relationship(
            well.corner(corners[index + 1]), well.line(lines[index])
        )
    return well, builder, corners, lines


def add_geology(well, builder, corners, lines):
    top = builder.add_horizon()
    if well.horizon(top).contact_type() != geosciences.Horizon1D.ContactType.conformal:
        raise ValueError("[Test] Addition of a Horizon in Well is not correct")
    base = builder.add_horizon(contact_type=geosciences.Horizon1D.ContactType.erosion)
    if well.horizon(base).contact_type() != geosciences.Horizon1D.ContactType.erosion:
        raise ValueError("[Test] Horizon should be created with its contact type")
    builder.set_horizon_name(well.horizon(top), "top")
    unit0 = builder.add_stratigraphic_unit()
    unit1 = builder.add_stratigraphic_unit()
    builder.set_stratigraphic_unit_name(well.stratigraphic_unit(unit1), "cretaceous")
    check(well.nb_horizons() == 2, "Number of horizons in Well should be 2")
    check(well.nb_stratigraphic_units() == 2, "Number of units in Well should be 2")
    check(well.horizon(top).name() == "top", "Wrong Horizon name")
    check(
        well.stratigraphic_unit(unit1).name() == "cretaceous",
        "Wrong StratigraphicUnit name",
    )
    check(
        builder.add_corner_in_horizon(well.corner(corners[0]), well.horizon(top))
        != builder.add_corner_in_horizon(well.corner(corners[1]), well.horizon(top)),
        "The relations should have distinct indices",
    )
    builder.add_corner_in_horizon(well.corner(corners[2]), well.horizon(base))
    builder.add_line_in_stratigraphic_unit(
        well.line(lines[0]), well.stratigraphic_unit(unit0)
    )
    builder.add_line_in_stratigraphic_unit(
        well.line(lines[1]), well.stratigraphic_unit(unit1)
    )
    return top, base, unit0, unit1


def check_geology(well, corners, lines, top, base, unit0, unit1):
    check(well.nb_corners() == 3 and well.nb_lines() == 2, "Well components")
    check(well.nb_horizons() == 2, "Well horizons")
    check(well.nb_stratigraphic_units() == 2, "Well units")
    check(well.nb_items(top) == 2, "Number of items in the top Horizon should be 2")
    check(well.nb_items(base) == 1, "Number of items in the base Horizon should be 1")
    check(well.nb_items(unit0) == 1, "Number of items in unit0 should be 1")
    check(well.nb_collections(corners[0]) == 1, "A Corner is in one Horizon")
    check(well.nb_collections(lines[1]) == 1, "A Line is in one StratigraphicUnit")
    top_items = well.horizon_items(well.horizon(top))
    check(
        sorted(corner.id().string() for corner in top_items)
        == sorted([corners[0].string(), corners[1].string()]),
        "Items of the top Horizon",
    )
    check(
        all(isinstance(corner, opengeode.Corner1D) for corner in top_items),
        "Horizon items are Corner1D",
    )
    unit_items = well.stratigraphic_unit_items(well.stratigraphic_unit(unit1))
    check(
        [line.id().string() for line in unit_items] == [lines[1].string()],
        "Items of the second StratigraphicUnit",
    )
    check(
        all(isinstance(line, opengeode.Line1D) for line in unit_items),
        "StratigraphicUnit items are Line1D",
    )
    check(
        well.is_horizon_item(well.corner(corners[0]), well.horizon(top))
        and not well.is_horizon_item(well.corner(corners[2]), well.horizon(top)),
        "is_horizon_item",
    )
    check(
        well.is_stratigraphic_unit_item(
            well.line(lines[0]), well.stratigraphic_unit(unit0)
        )
        and not well.is_stratigraphic_unit_item(
            well.line(lines[0]), well.stratigraphic_unit(unit1)
        ),
        "is_stratigraphic_unit_item",
    )
    check(
        well.line(lines[1]).mesh().point(0).value(0) == 1.5, "Line mesh point"
    )


def test_components():
    well, builder, corners, lines = build_chain()
    ids = add_geology(well, builder, corners, lines)
    check_geology(well, corners, lines, *ids)
    check(well.native_extension() == "og_well", "native extension")
    check(isinstance(well, opengeode.Wire), "A Well is a Wire")
    check(isinstance(well.horizon(ids[0]), geosciences.Horizon1D), "Horizon1D")
    check(
        isinstance(well.well_component(corners[0]), opengeode.Corner1D)
        and isinstance(well.well_component(ids[0]), geosciences.Horizon1D)
        and isinstance(well.well_component(ids[2]), geosciences.StratigraphicUnit1D),
        "well_component returns the class of the component",
    )
    check_raises(
        lambda: well.well_component(opengeode.uuid()),
        opengeode.OpenGeodeDataError,
        "well_component of an unknown uuid",
    )
    text = repr(well)
    check(text.startswith("Well(id='"), f"repr {text}")
    for expected in [
        "nb_corners=3",
        "nb_lines=2",
        "nb_horizons=2",
        "nb_stratigraphic_units=2",
    ]:
        check(expected in text, f"{expected} in {text}")
    return well, builder, corners, lines, ids


def test_active_and_removal():
    well, builder, corners, lines = build_chain()
    top, base, unit0, unit1 = add_geology(well, builder, corners, lines)
    builder.set_horizon_active(horizon=well.horizon(base), active=False)
    builder.set_stratigraphic_unit_active(
        stratigraphic_unit=well.stratigraphic_unit(unit0), active=False
    )
    check(well.nb_active_horizons() == 1, "nb_active_horizons")
    check(well.nb_active_stratigraphic_units() == 1, "nb_active_stratigraphic_units")
    check(len(well.active_horizons()) == 1, "active_horizons")
    check(len(well.horizons()) == 2, "horizons lists the inactive ones")
    builder.set_horizon_contact_type(
        well.horizon(top), geosciences.Horizon1D.ContactType.topography
    )
    check(
        well.horizon(top).contact_type()
        == geosciences.Horizon1D.ContactType.topography,
        "set_horizon_contact_type",
    )
    builder.remove_horizon(horizon=well.horizon(top))
    builder.remove_stratigraphic_unit(
        stratigraphic_unit=well.stratigraphic_unit(unit1)
    )
    check(not well.has_horizon(top), "has_horizon of a removed Horizon")
    check(well.nb_horizons() == 1, "Number of horizons after removal")
    check(well.nb_stratigraphic_units() == 1, "Number of units after removal")
    check(well.nb_lines() == 2, "The items are kept")


def test_creation_with_uuid():
    well = geosciences.Well()
    builder = geosciences.WellBuilder(well)
    horizon_id = opengeode.uuid()
    unit_id = opengeode.uuid()
    builder.add_horizon(horizon_id)
    builder.add_stratigraphic_unit(unit_id)
    check(well.has_horizon(horizon_id), "Horizon created with its uuid")
    check(well.has_stratigraphic_unit(unit_id), "Unit created with its uuid")


def test_copy_and_clone():
    well, builder, corners, lines = build_chain()
    ids = add_geology(well, builder, corners, lines)
    copy = geosciences.Well()
    geosciences.WellBuilder(copy).copy(well)
    check(
        copy.nb_corners() == 3
        and copy.nb_lines() == 2
        and copy.nb_horizons() == 2
        and copy.nb_stratigraphic_units() == 2,
        "copied Well components",
    )
    nb_horizon_items = sum(len(copy.horizon_items(h)) for h in copy.horizons())
    nb_unit_items = sum(
        len(copy.stratigraphic_unit_items(u)) for u in copy.stratigraphic_units()
    )
    check(nb_horizon_items == 3, "Number of Horizon items in copied Well")
    check(nb_unit_items == 2, "Number of unit items in copied Well")
    for other in [well.clone(), geosciences.Well(well)]:
        check(other.id().string() == well.id().string(), "clone keeps the id")
        check_geology(other, corners, lines, *ids)
    from_wire = geosciences.Well(wire=opengeode.Wire())
    check(
        from_wire.nb_corners() == 0 and from_wire.nb_horizons() == 0,
        "Well from a Wire",
    )
    check_raises(
        lambda: geosciences.WellBuilder(copy).copy(well),
        opengeode.OpenGeodeDataError,
        "copy into a Well which is not empty",
    )


def test_io():
    well, builder, corners, lines = build_chain()
    ids = add_geology(well, builder, corners, lines)
    filename = output_path("test.og_well")
    check("og_well" in geosciences.WellInputFactory.list_creators(), "input factory")
    check("og_well" in geosciences.WellOutputFactory.list_creators(), "output factory")
    check(geosciences.is_well_saveable(well, filename), "is_well_saveable")
    geosciences.save_well(well, filename)
    check(geosciences.is_well_loadable(filename).value() > 0, "is_well_loadable")
    loaded = geosciences.load_well(filename)
    check(isinstance(loaded, list) and len(loaded) == 1, "load_well returns a list")
    reloaded = opengeode.load_one(loaded, filename)
    check(reloaded.id().string() == well.id().string(), "reloaded id")
    check_geology(reloaded, corners, lines, *ids)
    check_raises(
        lambda: geosciences.load_well(output_path("test.unknown")),
        opengeode.OpenGeodeDataError,
        "load of an unknown format",
    )


if __name__ == "__main__":
    geosciences.OpenGeodeGeosciencesExplicitLibrary.initialize()
    test_components()
    test_active_and_removal()
    test_creation_with_uuid()
    test_copy_and_clone()
    test_io()
