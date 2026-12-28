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

#include <geode/geosciences/explicit/mixin/core/embedded_wells.hpp>

#include <geode/basic/detail/count_range_elements.hpp>
#include <geode/basic/detail/input_files.hpp>
#include <geode/basic/identifier_builder.hpp>
#include <geode/basic/pimpl_impl.hpp>
#include <geode/basic/range.hpp>

#include <geode/model/mixin/core/detail/components_storage.hpp>

namespace geode
{
    template < index_t dimension >
    class EmbeddedWells< dimension >::Impl
        : public detail::ComponentsStorage< EmbeddedWell< dimension > >
    {
    };

    template < index_t dimension >
    EmbeddedWells< dimension >::EmbeddedWells() = default;

    template < index_t dimension >
    EmbeddedWells< dimension >::~EmbeddedWells() = default;

    template < index_t dimension >
    EmbeddedWells< dimension >::EmbeddedWells(
        EmbeddedWells&& ) noexcept = default;

    template < index_t dimension >
    EmbeddedWells< dimension >& EmbeddedWells< dimension >::operator=(
        EmbeddedWells< dimension >&& ) noexcept = default;

    template < index_t dimension >
    index_t EmbeddedWells< dimension >::nb_embedded_wells() const
    {
        return impl_->nb_components();
    }

    template < index_t dimension >
    index_t EmbeddedWells< dimension >::nb_active_embedded_wells() const
    {
        return detail::count_range_elements( active_embedded_wells() );
    }

    template < index_t dimension >
    bool EmbeddedWells< dimension >::has_embedded_well( const uuid& id ) const
    {
        return impl_->has_component( id );
    }

    template < index_t dimension >
    const EmbeddedWell< dimension >& EmbeddedWells< dimension >::embedded_well(
        const uuid& id ) const
    {
        return impl_->component( id );
    }

    template < index_t dimension >
    EmbeddedWell< dimension >&
        EmbeddedWells< dimension >::modifiable_embedded_well(
            const uuid& id, EmbeddedWellsBuilderKey /*unused*/ )
    {
        return impl_->component( id );
    }

    template < index_t dimension >
    void EmbeddedWells< dimension >::save_embedded_wells(
        std::string_view directory ) const
    {
        impl_->save_components( absl::StrCat( directory, "/embedded_wells" ) );
    }

    template < index_t dimension >
    void EmbeddedWells< dimension >::load_embedded_wells(
        const detail::InputFiles& files, EmbeddedWellsBuilderKey /*unused*/ )
    {
        impl_->load_components( files, "embedded_wells", false );
    }

    template < index_t dimension >
    auto EmbeddedWells< dimension >::embedded_wells() const -> EmbeddedWellRange
    {
        return { *this };
    }

    template < index_t dimension >
    auto EmbeddedWells< dimension >::active_embedded_wells() const
        -> EmbeddedWellRange
    {
        EmbeddedWellRange range{ *this };
        range.set_active_only();
        return range;
    }

    template < index_t dimension >
    auto EmbeddedWells< dimension >::modifiable_embedded_wells(
        EmbeddedWellsBuilderKey /*unused*/ ) -> ModifiableEmbeddedWellRange
    {
        return { *this };
    }

    template < index_t dimension >
    const uuid& EmbeddedWells< dimension >::create_embedded_well(
        EmbeddedWellsBuilderKey /*unused*/ )
    {
        typename EmbeddedWells< dimension >::Impl::ComponentPtr embedded_well{
            new EmbeddedWell< dimension >{
                typename EmbeddedWell< dimension >::EmbeddedWellsKey{} }
        };
        const auto& id = embedded_well->id();
        impl_->add_component( std::move( embedded_well ) );
        return id;
    }

    template < index_t dimension >
    void EmbeddedWells< dimension >::create_embedded_well(
        uuid embedded_well_id, EmbeddedWellsBuilderKey /*unused*/ )
    {
        typename EmbeddedWells< dimension >::Impl::ComponentPtr embedded_well{
            new EmbeddedWell< dimension >{
                typename EmbeddedWell< dimension >::EmbeddedWellsKey{} }
        };
        IdentifierBuilder{ *embedded_well }.set_id(
            std::move( embedded_well_id ) );
        impl_->add_component( std::move( embedded_well ) );
    }

    template < index_t dimension >
    void EmbeddedWells< dimension >::delete_embedded_well(
        const EmbeddedWell< dimension >& embedded_well,
        EmbeddedWellsBuilderKey /*unused*/ )
    {
        impl_->delete_component( embedded_well.id() );
    }

    template < index_t dimension >
    class EmbeddedWells< dimension >::EmbeddedWellRangeBase::Impl
        : public BaseRange<
              typename EmbeddedWells< dimension >::Impl::Iterator >
    {
        using Iterator = typename EmbeddedWells< dimension >::Impl::Iterator;

    public:
        Impl( Iterator begin, Iterator end )
            : BaseRange< Iterator >( begin, end )
        {
        }

        EmbeddedWell< dimension >& embedded_well() const
        {
            return *this->current()->second;
        }

        void set_active_only()
        {
            active_only_ = true;
            next_embedded_well();
        }

        void next()
        {
            this->operator++();
            next_embedded_well();
        }

    private:
        void next_embedded_well()
        {
            while( this->operator!=( *this )
                   && ( active_only_ && !embedded_well().is_active() ) )
            {
                this->operator++();
            }
        }

    private:
        bool active_only_{ false };
    };

    template < index_t dimension >
    EmbeddedWells< dimension >::EmbeddedWellRangeBase::EmbeddedWellRangeBase(
        const EmbeddedWells& embedded_wells )
        : impl_( embedded_wells.impl_->begin(), embedded_wells.impl_->end() )
    {
    }

    template < index_t dimension >
    EmbeddedWells< dimension >::EmbeddedWellRangeBase::EmbeddedWellRangeBase(
        EmbeddedWellRangeBase&& ) noexcept = default;

    template < index_t dimension >
    EmbeddedWells< dimension >::EmbeddedWellRangeBase::EmbeddedWellRangeBase(
        const EmbeddedWellRangeBase& other )
        : impl_( *other.impl_ )
    {
    }

    template < index_t dimension >
    EmbeddedWells<
        dimension >::EmbeddedWellRangeBase::~EmbeddedWellRangeBase() = default;

    template < index_t dimension >
    bool EmbeddedWells< dimension >::EmbeddedWellRangeBase::operator!=(
        const EmbeddedWellRangeBase& /*unused*/ ) const
    {
        return impl_->operator!=( *impl_ );
    }

    template < index_t dimension >
    void EmbeddedWells< dimension >::EmbeddedWellRangeBase::set_active_only()
    {
        impl_->set_active_only();
    }

    template < index_t dimension >
    void EmbeddedWells< dimension >::EmbeddedWellRangeBase::operator++()
    {
        return impl_->next();
    }

    template < index_t dimension >
    EmbeddedWells< dimension >::EmbeddedWellRange::EmbeddedWellRange(
        const EmbeddedWells& embedded_wells )
        : EmbeddedWellRangeBase( embedded_wells )
    {
    }

    template < index_t dimension >
    const EmbeddedWell< dimension >&
        EmbeddedWells< dimension >::EmbeddedWellRange::operator*() const
    {
        return this->impl_->embedded_well();
    }

    template < index_t dimension >
    EmbeddedWells< dimension >::ModifiableEmbeddedWellRange::
        ModifiableEmbeddedWellRange( const EmbeddedWells& embedded_wells )
        : EmbeddedWellRangeBase( embedded_wells )
    {
    }

    template < index_t dimension >
    EmbeddedWell< dimension >&
        EmbeddedWells< dimension >::ModifiableEmbeddedWellRange::operator*()
            const
    {
        return this->impl_->embedded_well();
    }

    template class opengeode_geosciences_explicit_api EmbeddedWells< 2 >;
    template class opengeode_geosciences_explicit_api EmbeddedWells< 3 >;
} // namespace geode
