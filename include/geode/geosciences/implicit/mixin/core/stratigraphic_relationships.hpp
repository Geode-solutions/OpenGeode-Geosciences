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

#include <geode/basic/passkey.hpp>
#include <geode/basic/pimpl.hpp>

#include <geode/model/mixin/core/component_type.hpp>
#include <geode/model/representation/core/mapping.hpp>

#include <geode/geosciences/implicit/common.hpp>

namespace geode
{
    class AttributeManager;
    class StratigraphicRelationshipsBuilder;
    struct uuid;
} // namespace geode

namespace geode::detail
{
    class InputFiles;
} // namespace geode::detail

namespace geode
{
    /*!
     * Above-under relations between geological components, identified by their
     * uuids, in the stratigraphy
     */
    class opengeode_geosciences_implicit_api StratigraphicRelationships
    {
    public:
        PASSKEY( StratigraphicRelationshipsBuilder,
            StratigraphicRelationshipsBuilderKey );

    public:
        /*!
         * Build an empty set of relations
         */
        StratigraphicRelationships();
        StratigraphicRelationships( BITSERY );
        ~StratigraphicRelationships();

        /*!
         * Return true if the component above is above the component under,
         * directly or through other components
         */
        [[nodiscard]] bool is_above(
            const uuid& above, const uuid& under ) const;

        /*!
         * Return true if the component above is directly above the component
         * under
         */
        [[nodiscard]] bool is_directly_above(
            const uuid& above, const uuid& under ) const;

        /*!
         * Return the uuid of the component directly above the element, or
         * std::nullopt if there is none
         */
        [[nodiscard]] std::optional< uuid > above( const uuid& element ) const;

        /*!
         * Return the uuid of the component directly under the element, or
         * std::nullopt if there is none
         */
        [[nodiscard]] std::optional< uuid > under( const uuid& element ) const;

        void save_stratigraphic_relationships(
            std::string_view directory ) const;

    public:
        /*!
         * Remove a component and all its associated relationships
         * @param[in] id Unique index of the component to remove
         */
        void remove_component(
            const uuid& id, StratigraphicRelationshipsBuilderKey );

        /*!
         * Adds a new relationship of type above-under between two
         * components
         */
        index_t add_above_relation( const ComponentID& above,
            const ComponentID& under,
            StratigraphicRelationshipsBuilderKey );

        /*!
         * Remove all relations between two components
         */
        void remove_relation( const uuid& id1,
            const uuid& id2,
            StratigraphicRelationshipsBuilderKey );

        /*!
         * Removes any above/under relationship between two components
         */
        void remove_above_relation( const uuid& id1,
            const uuid& id2,
            StratigraphicRelationshipsBuilderKey );

        void copy_stratigraphic_relationships( const ModelCopyMapping& mapping,
            const StratigraphicRelationships& relationships,
            StratigraphicRelationshipsBuilderKey );

        void load_stratigraphic_relationships( const detail::InputFiles& files,
            StratigraphicRelationshipsBuilderKey );

    protected:
        StratigraphicRelationships(
            StratigraphicRelationships&& other ) noexcept;

        StratigraphicRelationships& operator=(
            StratigraphicRelationships&& other ) noexcept;

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
} // namespace geode
