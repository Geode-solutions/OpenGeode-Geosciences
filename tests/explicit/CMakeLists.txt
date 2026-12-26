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

add_geode_test(
    SOURCE "test-cross-section.cpp"
    DEPENDENCIES
        OpenGeode::basic
        OpenGeode::model
        ${PROJECT_NAME}::explicit
)

add_geode_test(
    SOURCE "test-dip-and-azimuth.cpp"
    DEPENDENCIES
        OpenGeode::basic
        OpenGeode::geometry
        ${PROJECT_NAME}::explicit
)

add_geode_test(
    SOURCE "test-embedded-well.cpp"
    DEPENDENCIES
        OpenGeode::basic
        OpenGeode::mesh
        OpenGeode::model
        ${PROJECT_NAME}::explicit
)

add_geode_test(
    SOURCE "test-geographic-coordinate-system.cpp"
    DEPENDENCIES
        OpenGeode::basic
        ${PROJECT_NAME}::explicit
)

add_geode_test(
    SOURCE "test-horizon-1d.cpp"
    DEPENDENCIES
        OpenGeode::basic
        ${PROJECT_NAME}::explicit
)

add_geode_test(
    SOURCE "test-structural-model.cpp"
    DEPENDENCIES
        OpenGeode::basic
        OpenGeode::model
        ${PROJECT_NAME}::explicit
    ESSENTIAL
)

add_geode_test(
    SOURCE "test-structural-model-fault-blocks-builder.cpp"
    DEPENDENCIES
        OpenGeode::basic
        OpenGeode::model
        ${PROJECT_NAME}::explicit
)

add_geode_test(
    SOURCE "test-geological-model-archive-input.cpp"
    DEPENDENCIES
        OpenGeode::basic
        OpenGeode::mesh
        OpenGeode::model
        ${PROJECT_NAME}::explicit
)

add_geode_test(
    SOURCE "test-well.cpp"
    DEPENDENCIES
        OpenGeode::basic
        OpenGeode::mesh
        OpenGeode::model
        ${PROJECT_NAME}::explicit
)
