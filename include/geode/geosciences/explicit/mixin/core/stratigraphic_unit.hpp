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
#include <geode/model/mixin/core/component.hpp>

#include <geode/geosciences/explicit/common.hpp>

namespace geode
{
    FORWARD_DECLARATION_DIMENSION_CLASS( StratigraphicUnits );
    FORWARD_DECLARATION_DIMENSION_CLASS( StratigraphicUnitsBuilder );
} // namespace geode

namespace geode
{
    /*!
     * Geological component describing a StratigraphicUnit.
     */
    template < index_t dimension >
    class StratigraphicUnit final : public Component< dimension >
    {
        OPENGEODE_DISABLE_COPY( StratigraphicUnit );

    public:
        PASSKEY( StratigraphicUnits< dimension >, StratigraphicUnitsKey );
        PASSKEY( StratigraphicUnitsBuilder< dimension >,
            StratigraphicUnitsBuilderKey );

    public:
        StratigraphicUnit( StratigraphicUnit&& other ) noexcept;
        ~StratigraphicUnit();

        [[nodiscard]] static ComponentType component_type_static()
        {
            return ComponentType{ "StratigraphicUnit" };
        }

        [[nodiscard]] ComponentType component_type() const final
        {
            return component_type_static();
        }

    public:
        StratigraphicUnit( StratigraphicUnitsKey ) : StratigraphicUnit() {}

        void set_stratigraphic_unit_name(
            std::string_view name, StratigraphicUnitsBuilderKey )
        {
            this->set_name( name );
        }

        void set_stratigraphic_unit_active(
            bool active, StratigraphicUnitsBuilderKey )
        {
            this->set_active( active );
        }

    private:
        StratigraphicUnit();

        friend class bitsery::Access;
        template < typename Archive >
        void serialize( Archive& archive );
    };
    ALIAS_1D_AND_2D_AND_3D( StratigraphicUnit );
} // namespace geode
