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

#include <geode/basic/passkey.hpp>
#include <geode/basic/pimpl.hpp>

#include <geode/geosciences/explicit/common.hpp>
#include <geode/geosciences/explicit/mixin/core/embedded_well.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( EmbeddedWellsBuilder );

    struct uuid;
} // namespace geode

namespace geode::detail
{
    class InputFiles;
} // namespace geode::detail

namespace geode
{
    /*!
     * Storage of the EmbeddedWell components of a model, read through the model
     * class
     */
    template < index_t dimension >
    class opengeode_geosciences_explicit_api EmbeddedWells
    {
        OPENGEODE_DISABLE_COPY( EmbeddedWells );

    public:
        PASSKEY( EmbeddedWellsBuilder< dimension >, EmbeddedWellsBuilderKey );
        using Builder = EmbeddedWellsBuilder< dimension >;
        using Type = EmbeddedWell< dimension >;

        class opengeode_geosciences_explicit_api EmbeddedWellRangeBase
        {
        public:
            ~EmbeddedWellRangeBase();

            [[nodiscard]] bool operator!=(
                const EmbeddedWellRangeBase& /*unused*/ ) const;

            void operator++();

            void set_active_only();

        protected:
            EmbeddedWellRangeBase( const EmbeddedWells& embedded_wells );
            EmbeddedWellRangeBase( EmbeddedWellRangeBase&& other ) noexcept;
            EmbeddedWellRangeBase( const EmbeddedWellRangeBase& other );

        protected:
            IMPLEMENTATION_MEMBER( impl_ );
        };

        class opengeode_geosciences_explicit_api EmbeddedWellRange
            : public EmbeddedWellRangeBase
        {
        public:
            EmbeddedWellRange( const EmbeddedWells& embedded_wells );

            [[nodiscard]] const EmbeddedWellRange& begin() const
            {
                return *this;
            }

            [[nodiscard]] const EmbeddedWellRange& end() const
            {
                return *this;
            }

            [[nodiscard]] const EmbeddedWell< dimension >& operator*() const;
        };

    public:
        ~EmbeddedWells();

        /*!
         * Return the number of EmbeddedWell components of the model
         */
        [[nodiscard]] index_t nb_embedded_wells() const;

        /*!
         * Return the number of active EmbeddedWell components of the model
         */
        [[nodiscard]] index_t nb_active_embedded_wells() const;

        /*!
         * Return true if the model has an EmbeddedWell with the given uuid
         */
        [[nodiscard]] bool has_embedded_well( const uuid& id ) const;

        /*!
         * Return the EmbeddedWell with the given uuid
         * @exception OpenGeodeException if the model has no EmbeddedWell with
         * this uuid (data error)
         */
        [[nodiscard]] const EmbeddedWell< dimension >& embedded_well(
            const uuid& id ) const;

        /*!
         * Return the range of all the EmbeddedWell components of the model
         */
        [[nodiscard]] EmbeddedWellRange embedded_wells() const;

        /*!
         * Return the range of the active EmbeddedWell components of the model
         */
        [[nodiscard]] EmbeddedWellRange active_embedded_wells() const;

        [[nodiscard]] EmbeddedWellRange components() const
        {
            return embedded_wells();
        }

        [[nodiscard]] bool has_component( const uuid& id ) const
        {
            return has_embedded_well( id );
        }

        [[nodiscard]] const EmbeddedWell< dimension >& component(
            const uuid& id ) const
        {
            return embedded_well( id );
        }

        /*!
         * Save the EmbeddedWell components in the given directory
         */
        void save_embedded_wells( std::string_view directory ) const;

    protected:
        friend class EmbeddedWellsBuilder< dimension >;
        EmbeddedWells();
        EmbeddedWells( EmbeddedWells&& other ) noexcept;

        EmbeddedWells& operator=( EmbeddedWells&& other ) noexcept;

    private:
        class ModifiableEmbeddedWellRange : public EmbeddedWellRangeBase
        {
        public:
            ModifiableEmbeddedWellRange( const EmbeddedWells& embedded_wells );

            [[nodiscard]] const ModifiableEmbeddedWellRange& begin() const
            {
                return *this;
            }

            [[nodiscard]] const ModifiableEmbeddedWellRange& end() const
            {
                return *this;
            }

            [[nodiscard]] EmbeddedWell< dimension >& operator*() const;
        };

    public:
        [[nodiscard]] const uuid& create_embedded_well(
            EmbeddedWellsBuilderKey key );

        void create_embedded_well(
            uuid embedded_well_id, EmbeddedWellsBuilderKey key );

        void delete_embedded_well(
            const EmbeddedWell< dimension >& embedded_well,
            EmbeddedWellsBuilderKey key );

        void load_embedded_wells(
            const detail::InputFiles& files, EmbeddedWellsBuilderKey key );

        [[nodiscard]] ModifiableEmbeddedWellRange modifiable_embedded_wells(
            EmbeddedWellsBuilderKey key );

        [[nodiscard]] EmbeddedWell< dimension >& modifiable_embedded_well(
            const uuid& id, EmbeddedWellsBuilderKey key );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_2D_AND_3D( EmbeddedWells );
} // namespace geode
