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

#include <string_view>

#include <geode/basic/factory.hpp>

#include <geode/model/representation/io/wire_input.hpp>

#include <geode/geosciences/explicit/common.hpp>

namespace geode
{
    class Well;
    class WellBuilder;
} // namespace geode

namespace geode
{
    /*!
     * Load the Well objects of the file, with the default data structure, and
     * return them
     *
     * The adequate loader is called depending on the filename extension.
     * @param[in] filename Path to the file to load.
     * @return All the objects held by the file (load_one extracts the only
     * one).
     * @exception OpenGeodeException if the file cannot be read
     */
    [[nodiscard]] std::vector< Well > opengeode_geosciences_explicit_api
        load_well( std::string_view filename );

    class WellInput : public Input< Well >
    {
    protected:
        explicit WellInput( std::string_view filename )
            : Input< Well >{ filename }
        {
        }
    };

    /*!
     * Return the AdditionalFiles (mandatory and optional) used when loading the
     * file
     * @exception OpenGeodeException if no loader handles the file
     */
    [[nodiscard]] AdditionalFiles opengeode_geosciences_explicit_api
        well_additional_files( std::string_view filename );

    /*!
     * Return a Percentage of how well the file can be loaded as a Well, 0 if it
     * cannot
     */
    [[nodiscard]] Percentage opengeode_geosciences_explicit_api
        is_well_loadable( std::string_view filename );

    /*!
     * Return the priority of the loader chosen for the file, used to select the
     * geode object type when several can load it
     * @exception OpenGeodeException if no loader handles the file
     */
    [[nodiscard]] index_t opengeode_geosciences_explicit_api
        well_object_priority( std::string_view filename );

    using WellInputFactory =
        Factory< std::string, WellInput, std::string_view >;
} // namespace geode
