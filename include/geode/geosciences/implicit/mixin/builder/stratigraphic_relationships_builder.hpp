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

#include <geode/model/mixin/builder/relationships_builder.hpp>

#include <geode/geosciences/implicit/common.hpp>
#include <geode/geosciences/implicit/mixin/core/stratigraphic_relationships.hpp>

namespace geode
{
    /*!
     * Builder of the StratigraphicRelationships, inherited by the builders of
     * the stacks
     */
    class opengeode_geosciences_implicit_api StratigraphicRelationshipsBuilder
    {
    public:
        /*!
         * Build a builder of the relationships
         */
        explicit StratigraphicRelationshipsBuilder(
            StratigraphicRelationships& relationships );

        /*!
         * Remove the component from the registered ones, with its above-under
         * relations
         * @param[in] id Unique index of the component to remove
         */
        void unregister_component( const uuid& id );

        /*!
         * Remove the relations between the two components
         */
        void remove_relation( const uuid& id1, const uuid& id2 );

        /*!
         * Remove the above-under relation between the two components
         */
        void remove_above_relation( const uuid& id1, const uuid& id2 );

        void copy_stratigraphic_relationships( const ModelCopyMapping& mapping,
            const StratigraphicRelationships& relationships );

        void load_stratigraphic_relationships( std::string_view directory );

        void load_stratigraphic_relationships(
            const detail::InputFiles& files );

    protected:
        /*!
         * Adds a new relationship of type above-under between two
         * components
         */
        index_t add_above_relation(
            const ComponentID& above, const ComponentID& under );

    private:
        StratigraphicRelationships& relationships_;
    };
} // namespace geode