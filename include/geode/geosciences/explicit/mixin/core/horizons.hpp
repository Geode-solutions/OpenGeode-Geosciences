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
#include <geode/geosciences/explicit/mixin/core/horizon.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( HorizonsBuilder );

    struct uuid;
} // namespace geode

namespace geode::detail
{
    class InputFiles;
} // namespace geode::detail

namespace geode
{
    /*!
     * Storage of the Horizon components of a model, read through the model
     * class
     */
    template < index_t dimension >
    class Horizons
    {
        OPENGEODE_DISABLE_COPY( Horizons );

    public:
        PASSKEY( HorizonsBuilder< dimension >, HorizonsBuilderKey );
        using Builder = HorizonsBuilder< dimension >;
        using Type = Horizon< dimension >;
        using CONTACT_TYPE = typename Horizon< dimension >::CONTACT_TYPE;

        class opengeode_geosciences_explicit_api HorizonRangeBase
        {
        public:
            ~HorizonRangeBase();

            [[nodiscard]] bool operator!=(
                const HorizonRangeBase& /*unused*/ ) const;

            void operator++();

            void set_active_only();

        protected:
            HorizonRangeBase( const Horizons& horizons );
            HorizonRangeBase( HorizonRangeBase&& other ) noexcept;
            HorizonRangeBase( const HorizonRangeBase& other );

        protected:
            IMPLEMENTATION_MEMBER( impl_ );
        };

        class opengeode_geosciences_explicit_api HorizonRange
            : public HorizonRangeBase
        {
        public:
            HorizonRange( const Horizons& horizons );

            [[nodiscard]] const HorizonRange& begin() const
            {
                return *this;
            }

            [[nodiscard]] const HorizonRange& end() const
            {
                return *this;
            }

            [[nodiscard]] const Horizon< dimension >& operator*() const;
        };

    public:
        ~Horizons();

        /*!
         * Return the number of Horizon components of the model
         */
        [[nodiscard]] index_t nb_horizons() const;

        /*!
         * Return the number of active Horizon components of the model
         */
        [[nodiscard]] index_t nb_active_horizons() const;

        /*!
         * Return true if the model has a Horizon with the given uuid
         */
        [[nodiscard]] bool has_horizon( const uuid& id ) const;

        /*!
         * Return the Horizon with the given uuid
         * @exception OpenGeodeException if the model has no Horizon with this
         * uuid (data error)
         */
        [[nodiscard]] const Horizon< dimension >& horizon(
            const uuid& id ) const;

        [[nodiscard]] HorizonRange horizons() const;

        [[nodiscard]] HorizonRange active_horizons() const;

        [[nodiscard]] HorizonRange components() const
        {
            return horizons();
        }

        [[nodiscard]] bool has_component( const uuid& id ) const
        {
            return has_horizon( id );
        }

        [[nodiscard]] const Horizon< dimension >& component(
            const uuid& id ) const
        {
            return horizon( id );
        }

        void save_horizons( std::string_view directory ) const;

    protected:
        Horizons();
        Horizons( Horizons&& other ) noexcept;

        Horizons< dimension >& operator=(
            Horizons< dimension >&& other ) noexcept;

    private:
        class ModifiableHorizonRange : public HorizonRangeBase
        {
        public:
            ModifiableHorizonRange( const Horizons& horizons );

            [[nodiscard]] const ModifiableHorizonRange& begin() const
            {
                return *this;
            }

            [[nodiscard]] const ModifiableHorizonRange& end() const
            {
                return *this;
            }

            [[nodiscard]] Horizon< dimension >& operator*() const;
        };

    public:
        [[nodiscard]] const uuid& create_horizon( HorizonsBuilderKey key );

        [[nodiscard]] const uuid& create_horizon(
            CONTACT_TYPE contact_type, HorizonsBuilderKey key );

        void create_horizon( uuid horizon_id, HorizonsBuilderKey key );

        void create_horizon( uuid horizon_id,
            CONTACT_TYPE contact_type,
            HorizonsBuilderKey key );

        void delete_horizon(
            const Horizon< dimension >& horizon, HorizonsBuilderKey key );

        void load_horizons(
            const detail::InputFiles& files, HorizonsBuilderKey key );

        [[nodiscard]] ModifiableHorizonRange modifiable_horizons(
            HorizonsBuilderKey key );

        [[nodiscard]] Horizon< dimension >& modifiable_horizon(
            const uuid& id, HorizonsBuilderKey key );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_1D_AND_2D_AND_3D( Horizons );
} // namespace geode
