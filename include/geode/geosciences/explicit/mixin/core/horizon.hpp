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

#include <geode/model/mixin/core/component.hpp>

#include <geode/geosciences/explicit/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( Horizons );
    FORWARD_DECLARATION_DIMENSION_CLASS( HorizonsBuilder );
} // namespace geode

namespace geode
{
    /*!
     * Geological component describing a Horizon.
     * This component is described by a horizon type.
     */
    template < index_t dimension >
    class Horizon final : public Component< dimension >
    {
        OPENGEODE_DISABLE_COPY( Horizon );

    public:
        PASSKEY( HorizonsBuilder< dimension >, HorizonsBuilderKey );
        PASSKEY( Horizons< dimension >, HorizonsKey );

    public:
        /*!
         * Contact of a Horizon with the units around it; conformal is the
         * default
         */
        enum struct CONTACT_TYPE
        {
            /// Default value - Horizon is conformal to units around it
            conformal,
            erosion,
            baselap,
            discontinuity,
            topography,
            intrusion
        };

    public:
        Horizon( Horizon&& other ) noexcept;
        ~Horizon();

        [[nodiscard]] static ComponentType component_type_static()
        {
            return ComponentType{ "Horizon" };
        }

        [[nodiscard]] ComponentType component_type() const final
        {
            return component_type_static();
        }

        /*!
         * Return the CONTACT_TYPE of the Horizon
         */
        [[nodiscard]] CONTACT_TYPE contact_type() const;

    public:
        Horizon( HorizonsKey ) : Horizon() {}
        Horizon( CONTACT_TYPE type, HorizonsKey ) : Horizon( type ) {}

        void set_contact_type( CONTACT_TYPE type, HorizonsBuilderKey );

        void set_horizon_name( std::string_view name, HorizonsBuilderKey )
        {
            this->set_name( name );
        }

        void set_horizon_active( bool active, HorizonsBuilderKey )
        {
            this->set_active( active );
        }

    private:
        Horizon();
        explicit Horizon( CONTACT_TYPE type );

        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );

    private:
        IMPLEMENTATION_MEMBER( impl_ );
    };
    ALIAS_1D_AND_2D_AND_3D( Horizon );
} // namespace geode
