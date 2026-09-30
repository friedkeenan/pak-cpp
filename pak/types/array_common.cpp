module pak:types.array_common;

import std;

import :const_error;

import :impl.meta;

namespace pak::types::impl {

    template<typename Container>
    concept reservable_container = (
        std::ranges::sized_range<Container &>

        and requires(Container &c, std::ranges::range_size_t<Container &> n) {
            c.reserve(n);
            { c.capacity() } -> std::same_as<decltype(n)>;
            { c.max_size() } -> std::same_as<decltype(n)>;
        }
    );

    /* NOTE: We do not consider 'emplace_hint' suitable for appending. */
    template<typename Container, typename Ref>
    concept container_appendable = requires(Container &c, Ref &&ref) {
        requires (
            requires { c.emplace_back(std::forward<Ref>(ref)); }
            or requires { c.push_back(std::forward<Ref>(ref)); }
            or requires { c.insert(c.end(), std::forward<Ref>(ref)); }
        );
    };

    template<typename Container, typename Ref>
    requires (impl::container_appendable<Container, Ref>)
    constexpr auto container_append(Container &c, Ref &&ref) -> void {
        if constexpr (requires { c.emplace_back(std::forward<Ref>(ref)); }) {
            c.emplace_back(std::forward<Ref>(ref));
        } else if constexpr (requires { c.push_back(std::forward<Ref>(ref)); }) {
            c.push_back(std::forward<Ref>(ref));
        } else {
            c.insert(c.end(), std::forward<Ref>(ref));
        }
    }

    template<typename Container, typename ValueType>
    concept sequence_container_of = (
        not std::is_array_v<Container>

        and std::movable<Container>

        and is_default_constructible_type(^^Container)

        and std::ranges::input_range<const Container &>

        and std::same_as<
            std::ranges::range_value_t<Container &>,
            ValueType
        >

        and std::same_as<
            std::ranges::range_value_t<const Container &>,
            ValueType
        >

        and impl::container_appendable<Container, ValueType>
    );

    template<typename Container, typename ValueType>
    concept sized_sequence_container_of = impl::sequence_container_of<Container, ValueType> and (
        std::ranges::sized_range<const Container &>

        /* Integer-like class types are not allowed. */
        and pak::impl::is_integer_type(
            ^^std::ranges::range_size_t<const Container &>
        )
    );

    template<typename Range>
    struct deduce_container_iterator {
        using iterator_category = std::input_iterator_tag;
        using value_type        = std::ranges::range_value_t<Range>;
        using reference         = std::ranges::range_reference_t<Range>;
        using pointer           = std::add_pointer_t<reference>;
        using difference_type   = std::ptrdiff_t;

        auto operator *(this const deduce_container_iterator &)  -> reference;
        auto operator ->(this const deduce_container_iterator &) -> pointer;

        auto operator ++(this deduce_container_iterator &)      -> deduce_container_iterator &;
        auto operator ++(this deduce_container_iterator &, int) -> deduce_container_iterator;

        auto operator ==(this const deduce_container_iterator &, const deduce_container_iterator &) -> bool;
    };

    template<std::meta::info NewContainer, typename OldContainer>
    concept deduceable_container_from = (
        requires {
            typename[: NewContainer :](std::declval<OldContainer>());
        }

        or requires {
            typename[: NewContainer :](std::from_range, std::declval<OldContainer>());
        }

        or requires {
            typename[: NewContainer :](
                std::declval<impl::deduce_container_iterator<OldContainer>>(),
                std::declval<impl::deduce_container_iterator<OldContainer>>()
            );
        }
    );

    template<std::meta::info NewContainer, typename OldContainer>
    requires (impl::deduceable_container_from<NewContainer, OldContainer>)
    constexpr inline std::meta::info deduce_container_helper = []() {
        if constexpr (requires { typename[: NewContainer :](std::declval<OldContainer>()); }) {
            return ^^decltype(
                typename[: NewContainer :](std::declval<OldContainer>())
            );
        } else if constexpr (requires { typename[: NewContainer :](std::from_range, std::declval<OldContainer>()); }) {
            return ^^decltype(
                typename[: NewContainer :](
                    std::from_range,
                    std::declval<OldContainer>()
                )
            );
        } else {
            return ^^decltype(
                typename[: NewContainer :](
                    std::declval<impl::deduce_container_iterator<OldContainer>>(),
                    std::declval<impl::deduce_container_iterator<OldContainer>>()
                )
            );
        }
    }();

    consteval auto deduce_container(const std::meta::info new_container, const std::meta::info old_container) -> std::meta::info {
        const auto args = std::vector{
            std::meta::reflect_constant(new_container),
            old_container
        };

        if (not can_substitute(^^impl::deduce_container_helper, args)) {
            pak::const_error(
                "Provided container is unable to be deduced from the previous container",

                {new_container, old_container}
            );
        }

        return extract<std::meta::info>(substitute(
            ^^impl::deduce_container_helper, args
        ));
    }

}
