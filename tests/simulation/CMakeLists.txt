#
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
    SOURCE "test-physical-problem.cpp"
    DEPENDENCIES
        OpenGeode::basic
        OpenGeode::geometry
        OpenGeode::mesh
        OpenGeode::model
        ${PROJECT_NAME}::simulation
)

add_geode_test(
    SOURCE "test-physical-problem-simulation.cpp"
    DEPENDENCIES
        OpenGeode::basic
        OpenGeode::geometry
        OpenGeode::mesh
        OpenGeode::model
        ${PROJECT_NAME}::simulation
)

add_geode_test(
    SOURCE "test-simulation-catalog.cpp"
    DEPENDENCIES
        OpenGeode::basic
        ${PROJECT_NAME}::simulation
)

add_geode_test(
    SOURCE "test-simulator.cpp"
    DEPENDENCIES
        OpenGeode::basic
        OpenGeode::model
        ${PROJECT_NAME}::explicit
        ${PROJECT_NAME}::simulation
)

add_geode_test(
    SOURCE "test-csmp-dead-oil.cpp"
    DEPENDENCIES
        OpenGeode::basic
        ${PROJECT_NAME}::simulation
)

add_geode_test(
    SOURCE "test-csmp-mesh.cpp"
    DEPENDENCIES
        OpenGeode::basic
        OpenGeode::geometry
        OpenGeode::mesh
        ${PROJECT_NAME}::simulation
)

add_geode_test(
    SOURCE "test-csmp-simulator.cpp"
    DEPENDENCIES
        OpenGeode::basic
        OpenGeode::geometry
        OpenGeode::mesh
        OpenGeode::model
        ${PROJECT_NAME}::explicit
        ${PROJECT_NAME}::simulation
)
