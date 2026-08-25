module pak:impl.recursive_union;

/*
    This file provides a recursive union implementation.

    We implement this in order to avoid a deleted
    destructor in cases when not all types of the
    union are trivially destructible.

    In a fully-implemented C++26, this should not
    be necessary, since 'std::meta::define_aggregate'
    should yield the desired destructor properties.

    However, my current version of GCC (16.2.1) does
    not yield those desired properties. This is because
    they punt those properties off to the implementation
    of the "trivial unions" proposals, which make
    those properties automatic beyond just 'define_aggregate'.

    But my current GCC does not implement those proposals.

    TODO: Remove this when a suitable GCC is available to me.
*/

import std;

namespace pak::impl {

    struct in_place_invoke_t {};

    /* A constructor tag to initialize an object with the result of an invocation. */
    constexpr inline auto in_place_invoke = impl::in_place_invoke_t{};

    template<typename...>
    union recursive_union;

    template<typename Head, typename... Tail>
    union recursive_union<Head, Tail...> {
        Head head;

        recursive_union<Tail...> tail;

        /* The default constructor leaves the union empty. */
        constexpr recursive_union() noexcept {}

        template<typename... Args>
        constexpr explicit recursive_union(std::in_place_index_t<0>, Args &&... args)
        :
            head(std::forward<Args>(args)...)
        {}

        template<std::size_t Index, typename... Args>
        requires (Index > 0)
        constexpr explicit recursive_union(std::in_place_index_t<Index>, Args &&... args)
        :
            tail(std::in_place_index<Index - 1>, std::forward<Args>(args)...)
        {}

        template<typename F, typename... Args>
        constexpr recursive_union(impl::in_place_invoke_t, std::in_place_index_t<0>, F &&f, Args &&... args)
        :
            head(
                std::invoke(std::forward<F>(f), std::forward<Args>(args)...)
            )
        {}

        template<std::size_t Index, typename F, typename... Args>
        requires (Index > 0)
        constexpr recursive_union(impl::in_place_invoke_t, std::in_place_index_t<Index>, F &&f, Args &&... args)
        :
            tail(
                impl::in_place_invoke,
                std::in_place_index<Index - 1>,

                std::forward<F>(f),
                std::forward<Args>(args)...
            )
        {}

        constexpr ~recursive_union()
            requires (
                std::is_trivially_destructible_v<Head>

                and (std::is_trivially_destructible_v<Tail> and ...)
            )
        = default;

        constexpr ~recursive_union() {}

        constexpr recursive_union(const recursive_union &) = default;
        constexpr auto operator =(const recursive_union &) -> recursive_union & = default;

        constexpr recursive_union(recursive_union &&) = default;
        constexpr auto operator =(recursive_union &&) -> recursive_union & = default;
    };

    template<>
    union recursive_union<> {};

    template<std::size_t Index, typename... Types>
    struct recursive_union_accessor_t {
        static constexpr auto Fields = []() {
            /*
                We have 'Index + 1' fields because of
                the extra access of the 'head' field.
            */
            auto result = std::array<std::meta::info, Index + 1>{};

            auto types      = std::vector{^^Types...};
            auto union_type = substitute(
                ^^impl::recursive_union, types
            );

            for (const auto i : std::views::indices(Index)) {
                /* The 'tail' field. */
                const auto field = nonstatic_data_members_of(
                    union_type, std::meta::access_context::unchecked()
                )[1];

                result[i] = field;

                types.erase(types.begin());
                union_type = substitute(
                    ^^impl::recursive_union, types
                );
            }

            /* The 'head' field. */
            const auto last_field = nonstatic_data_members_of(
                union_type, std::meta::access_context::unchecked()
            )[0];

            result.back() = last_field;

            return result;
        }();

        using union_type = impl::recursive_union<Types...>;

        static constexpr auto operator ()(union_type &obj) -> decltype(auto) {
            static constexpr auto &[...Accessors] = Fields;

            return (obj.* ... .*(&[: Accessors :]));
        }

        static constexpr auto operator ()(const union_type &obj) -> decltype(auto) {
            static constexpr auto &[...Accessors] = Fields;

            return (obj.* ... .*(&[: Accessors :]));
        }

        /*
            NOTE: This is only needed to appease the
            union-alternative initialization rules.
        */
        template<typename... Args>
        static constexpr auto construct(union_type &obj, Args &&... args) -> void {
            std::construct_at(&obj, std::in_place_index<Index>, std::forward<Args>(args)...);
        }
    };

    template<std::size_t Index, typename... Types>
    constexpr inline auto recursive_union_accessor = recursive_union_accessor_t<Index, Types...>{};

}
