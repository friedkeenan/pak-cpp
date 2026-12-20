module;

#include <pak/impl/defines.hpp>

export module pak:variant;

/*
    This file provides a custom 'variant'
    implementation, one which stores all
    the values inline and which has no
    empty state without any double-buffering.

    It does this by extrapolating the
    semantics of 'std::expected', which
    also has no empty state.

    Our implementation also allows having
    lvalue-reference alternatives, which
    have the same semantics as in 'std::optional'.
*/

import std;

import :const_error;

import :impl.concepts;
import :impl.meta;
import :impl.recursive_union;

namespace pak {

    export template<std::size_t Index>
    struct index_t : std::integral_constant<std::size_t, Index> {};

    export template<std::size_t Index>
    constexpr inline auto index = pak::index_t<Index>{};

    export template<typename T>
    struct type_t : std::type_identity<T> {};

    export template<typename T>
    constexpr inline auto type = pak::type_t<T>{};

    export template<typename... Callables>
    requires (is_class_type(^^Callables) and ...)
    struct overloaded : Callables... {
        using Callables::operator ()...;
    };

    export template<typename T>
    concept variant_alternative = (
        not std::is_array_v<T>

        and (
            (std::is_object_v<T> and std::destructible<T>)

            or std::is_lvalue_reference_v<T>
        )
    );

    /* Forward declare. */
    export template<pak::variant_alternative... Types>
    struct variant;

    namespace impl {

        /*
            NOTE: We could make a 'value_or_ref' class or something
            that would abstract all the ways that references and
            values need to be treated differently for a variant,
            but I don't think it would bring much benefit, if any.
        */
        consteval auto adapt_for_variant(std::meta::info type) -> std::meta::info {
            /* Lvalue references get converted to their pointer equivalents. */
            if (is_lvalue_reference_type(type)) {
                return add_pointer(type);
            }

            return type;
        }

        consteval auto variant_index_for_num_types(std::size_t num_types) -> std::meta::info {
            if (num_types == 2) {
                /*
                    A 'bool' only has two states, as opposed
                    to an 'unsigned char', so we signal that
                    intent to the compiler more directly with
                    a 'bool' as the index type for two types.
                */
                return ^^bool;
            }

            if (num_types <= std::numeric_limits<unsigned char>::max()) {
                return ^^unsigned char;
            }

            if (num_types <= std::numeric_limits<unsigned short>::max()) {
                return ^^unsigned short;
            }

            if (num_types <= std::numeric_limits<unsigned int>::max()) {
                return ^^unsigned int;
            }

            if (num_types <= std::numeric_limits<unsigned long>::max()) {
                return ^^unsigned long;
            }

            if (num_types <= std::numeric_limits<unsigned long long>::max()) {
                return ^^unsigned long long;
            }

            return ^^typename std::size_t;
        }

        template<typename Consumer, std::size_t N>
        concept invocable_with_indices = []() {
            static constexpr auto [...Indices] = std::make_index_sequence<N>{};

            return (
                std::invocable<Consumer, const pak::index_t<Indices> &>

                and ...
            );
        }();

        template<typename Consumer, std::size_t N>
        concept nothrow_invocable_with_indices = []() {
            static constexpr auto [...Indices] = std::make_index_sequence<N>{};

            return (
                std::is_nothrow_invocable_v<Consumer, const pak::index_t<Indices> &>

                and ...
            );
        }();

        /*
            Our 'visit' accepts any type which is
            derived from a 'pak::variant' specialization,
            as 'std::visit' and such do as well.

            This enables certain patterns involving
            deriving from 'pak::variant', but more
            importantly to me, it allows us to neglect
            instantiating troublesome overloads during
            overload resolution.
        */
        struct as_variant_overloads {
            template<typename... Types>
            static constexpr auto operator ()(pak::variant<Types...> &value) -> auto && {
                return value;
            }

            template<typename... Types>
            static constexpr auto operator ()(const pak::variant<Types...> &value) -> auto && {
                return value;
            }

            template<typename... Types>
            static constexpr auto operator ()(pak::variant<Types...> &&value) -> auto && {
                return std::move(value);
            }

            template<typename... Types>
            static constexpr auto operator ()(const pak::variant<Types...> &&value) -> auto && {
                return std::move(value);
            }
        };

        constexpr inline auto as_variant = impl::as_variant_overloads{};

        template<typename Variant>
        requires (std::invocable<as_variant_overloads, Variant>)
        using as_variant_t = decltype(impl::as_variant(std::declval<Variant>()));

        template<typename Visitor, typename Variant>
        concept visitor_for_variant = std::invocable<as_variant_overloads, Variant> and []() {
            using RealVariant = impl::as_variant_t<Variant>;

            static constexpr auto N = template_arguments_of(remove_cvref(^^RealVariant)).size();

            static constexpr auto [...Indices] = std::make_index_sequence<N>{};

            return (
                std::invocable<Visitor, decltype(
                    std::declval<RealVariant>().get_unchecked(pak::index<Indices>)
                )>

                and ...
            );
        }();

        template<typename Visitor, typename Variant>
        concept nothrow_visitor_for_variant = std::invocable<as_variant_overloads, Variant> and []() {
            using RealVariant = impl::as_variant_t<Variant>;

            static constexpr auto N = template_arguments_of(remove_cvref(^^RealVariant)).size();

            static constexpr auto [...Indices] = std::make_index_sequence<N>{};

            return (
                std::is_nothrow_invocable_v<Visitor, decltype(
                    std::declval<RealVariant>().get_unchecked(pak::index<Indices>)
                )>

                and ...
            );
        }();

        template<typename T, typename... Args>
        concept variant_constructible_from = (
            (
                std::is_lvalue_reference_v<T> and (
                    sizeof...(Args) == 1

                    and std::is_constructible_v<T, Args...>

                    and not std::reference_constructs_from_temporary_v<T, Args...>
                )
            )

            or (
                not std::is_lvalue_reference_v<T>

                and std::is_constructible_v<T, Args...>
            )
        );

        consteval auto can_variant_trivially_destruct(std::meta::info type) -> bool {
            return is_trivially_destructible_type(type);
        }

        consteval auto can_variant_trivially_copy_construct(std::meta::info type) -> bool {
            return is_trivially_copy_constructible_type(type);
        }

        consteval auto can_variant_trivially_copy_assign(std::meta::info type) -> bool {
            return (
                is_trivially_copy_constructible_type(type)

                and is_trivially_copy_assignable_type(type)

                and is_trivially_destructible_type(type)
            );
        }

        consteval auto can_variant_trivially_move_construct(std::meta::info type) -> bool {
            return is_trivially_move_constructible_type(type);
        }

        consteval auto can_variant_trivially_move_assign(std::meta::info type) -> bool {
            return (
                is_trivially_move_constructible_type(type)

                and is_trivially_move_assignable_type(type)

                and is_trivially_destructible_type(type)
            );
        }

        consteval auto can_variant_recover_throwing_move_constructor(std::meta::info variant_type) -> bool {
            /*
                There can be at most one non-reference type
                which has a throwing move constructor.
            */

            bool saw_throwing_move = false;

            for (const auto type : template_arguments_of(variant_type)) {
                if (is_lvalue_reference_type(type)) {
                    continue;
                }

                if (is_nothrow_move_constructible_type(type)) {
                    continue;
                }

                if (saw_throwing_move) {
                    return false;
                }

                saw_throwing_move = true;
            }

            return true;
        }

        template<typename Variant, std::size_t Index, typename... Args>
        concept variant_can_emplace_different = []() {
            const auto target = template_arguments_of(^^Variant)[Index];

            if (is_nothrow_constructible_type(target, {^^Args...})) {
                return true;
            }

            if (is_lvalue_reference_type(target)) {
                return true;
            }

            if (is_nothrow_move_constructible_type(target)) {
                return true;
            }

            return impl::can_variant_recover_throwing_move_constructor(^^Variant);
        }();

        template<typename Variant, std::size_t Index, typename... Args>
        concept variant_can_emplace = []() {
            const auto types = template_arguments_of(^^Variant);

            const auto target = types[Index];

            if (is_nothrow_constructible_type(target, {^^Args...})) {
                return true;
            }

            if (is_lvalue_reference_type(target)) {
                return true;
            }

            return std::ranges::all_of(
                types,
                std::meta::is_nothrow_move_constructible_type,
                impl::adapt_for_variant
            );
        }();

        template<typename From, typename To>
        concept variant_convertible_to = (
            (
                std::is_lvalue_reference_v<To>

                and impl::variant_constructible_from<To, From>
            )

            or (
                not std::is_lvalue_reference_v<To>

                and impl::convertible_to_without_narrowing<From, To>
            )
        );

        template<typename T, typename Choice, std::size_t Index>
        struct variant_conversion_index_overload {
            static auto operator ()(Choice) -> pak::index_t<Index>
                requires (impl::variant_convertible_to<T, Choice>);
        };

        template<typename T, typename... Choices>
        constexpr inline auto variant_conversion_index_resolver = []() {
            static constexpr auto [...Indices] = std::make_index_sequence<sizeof...(Choices)>{};

            return pak::overloaded{
                impl::variant_conversion_index_overload<T, Choices, Indices>{}...
            };
        }();

        template<typename T, typename... Choices>
        constexpr inline std::size_t resolve_conversion_index = decltype(
            impl::variant_conversion_index_resolver<T, Choices...>(
                std::declval<T>()
            )
        )::value;

        consteval auto conversion_index_of(std::meta::info other_type, std::initializer_list<std::meta::info> choices) -> std::size_t {
            auto args = std::vector(std::from_range, choices);

            args.insert(args.begin(), other_type);

            return extract<std::size_t>(substitute(
                ^^impl::resolve_conversion_index, args
            ));
        }

        template<typename T>
        constexpr inline bool is_in_place_specialization = false;

        template<std::size_t Index>
        constexpr inline bool is_in_place_specialization<std::in_place_index_t<Index>> = true;

        template<typename T>
        constexpr inline bool is_in_place_specialization<std::in_place_type_t<T>> = true;

        template<typename To, typename From>
        concept variant_assignable_from = (
            (
                std::is_lvalue_reference_v<To>

                and impl::variant_constructible_from<To, From>
            )

            or (
                not std::is_lvalue_reference_v<To>

                and std::is_assignable_v<To &, From>
            )
        );

        template<typename To, typename From>
        concept variant_nothrow_assignable_from = (
            std::is_nothrow_constructible_v<To, From>

            and (
                not std::is_lvalue_reference_v<To>

                or std::is_nothrow_assignable_v<To &, From>
            )
        );

        template<std::meta::reflection_range R = std::initializer_list<std::meta::info>>
        consteval auto can_variant_select_index(std::meta::info type, R &&choices) -> bool {
            /* 'type' must appear exactly once within 'choices'. */

            type = dealias(type);

            auto it = std::ranges::find(choices, type, std::meta::dealias);
            if (it == std::ranges::end(choices)) {
                return false;
            }

            ++it;

            if (std::ranges::contains(std::move(it), std::ranges::end(choices), type, std::meta::dealias)) {
                return false;
            }

            return true;
        }

        template<typename T, typename... Choices>
        requires (impl::can_variant_select_index(^^T, {^^Choices...}))
        constexpr inline std::size_t select_variant_index = []() {
            const auto choices = std::vector{^^Choices...};

            return std::ranges::find(choices, dealias(^^T), std::meta::dealias) - choices.begin();
        }();


    }

    export template<pak::variant_alternative... Types>
    struct variant {
        using _value_storage = impl::recursive_union<
            typename[: impl::adapt_for_variant(^^Types) :]...
        >;

        using _index_type = [: impl::variant_index_for_num_types(sizeof...(Types)) :];

        template<typename... Predicates>
        requires (std::predicate<Predicates &, std::meta::info> and ...)
        static consteval auto _all_types(Predicates... predicates) -> bool {
            for (const auto type : {^^Types...}) {
                const bool passed_predicates = (
                    std::invoke(predicates, impl::adapt_for_variant(type))

                    and ...
                );

                if (not passed_predicates) {
                    return false;
                }
            }

            return true;
        }

        static consteval auto has_conversion_index(std::meta::info other_type) -> bool {
            if (not is_type(other_type)) {
                pak::const_error(
                    "Provided reflection is not a type",

                    {other_type}
                );
            }

            const auto resolver = substitute(^^impl::variant_conversion_index_resolver, {
                other_type, ^^Types...
            });

            return is_invocable_type(add_lvalue_reference(type_of(resolver)), {other_type});
        }

        static consteval auto conversion_index_of(std::meta::info other_type) -> std::size_t {
            if (not has_conversion_index(other_type)) {
                pak::const_error(
                    "Provided type has no conversion index for the variant",

                    {^^variant, other_type}
                );
            }

            return impl::conversion_index_of(other_type, {^^Types...});
        }

        _value_storage _values;
        _index_type    _index;

        constexpr ~variant()
            requires (_all_types(impl::can_variant_trivially_destruct))
        = default;

        constexpr auto _destroy_current(this variant &self) -> void {
            self.visit_index([&](auto index) {
                std::destroy_at(self._nth_value_ptr(index));
            });
        }

        constexpr ~variant() {
            this->_destroy_current();
        }

        constexpr variant(const variant &)
            requires (_all_types(impl::can_variant_trivially_copy_construct))
        = default;

        constexpr variant(const variant &other)
            requires (
                _all_types(std::meta::is_copy_constructible_type)

                and not _all_types(impl::can_variant_trivially_copy_construct)
            )
        :
            _values(),
            _index(other._index)
        {
            this->visit_index([&](auto index) {
                this->_construct_nth(index, other.get_unchecked(index));
            });
        }

        variant(const variant &) = delete;

        constexpr auto operator =(const variant &) -> variant &
            requires (_all_types(impl::can_variant_trivially_copy_assign))
        = default;

        constexpr auto operator =(this variant &self, const variant &other) -> variant &
            requires (
                _all_types(
                    std::meta::is_copy_constructible_type,
                    std::meta::is_copy_assignable_type
                )

                and impl::can_variant_recover_throwing_move_constructor(^^variant)

                and not _all_types(impl::can_variant_trivially_copy_assign)
            )
        {
            other.visit_index([&](auto index) {
                self.assign(index, other.get_unchecked(index));
            });

            return self;
        }

        constexpr auto operator =(const variant &) -> variant & = delete;

        constexpr variant(variant &&)
            requires (_all_types(impl::can_variant_trivially_move_construct))
        = default;

        constexpr variant(variant &&other)
            noexcept(_all_types(
                std::meta::is_nothrow_move_constructible_type
            ))
            requires (
                _all_types(std::meta::is_move_constructible_type)

                and not _all_types(impl::can_variant_trivially_move_construct)
            )
        :
            _values(),
            _index(other._index)
        {
            other.visit_index([&](auto index) {
                this->_construct_nth(index, std::move(other).get_unchecked(index));
            });
        }

        constexpr auto operator =(variant &&) -> variant &
            requires (_all_types(impl::can_variant_trivially_move_assign))
        = default;

        constexpr auto operator =(this variant &self, variant &&other)
            noexcept(_all_types(
                std::meta::is_nothrow_move_constructible_type,
                std::meta::is_nothrow_move_assignable_type
            ))
        -> variant &
            requires (
                _all_types(
                    std::meta::is_move_constructible_type,
                    std::meta::is_move_assignable_type
                )

                and impl::can_variant_recover_throwing_move_constructor(^^variant)

                and not _all_types(impl::can_variant_trivially_move_assign)
            )
        {
            other.visit_index([&](auto index) {
                self.assign(index, std::move(other).get_unchecked(index));
            });

            return self;
        }

        constexpr variant()
            noexcept(std::is_nothrow_default_constructible_v<Types...[0]>)
            requires (std::is_default_constructible_v<Types...[0]>)
        :
            _values(),
            _index(0)
        {
            this->_construct_nth(pak::index<0>);
        }

        template<std::size_t Index, typename... Args>
        requires (Index < sizeof...(Types) and impl::variant_constructible_from<Types...[Index], Args...>)
        constexpr explicit variant(std::in_place_index_t<Index>, Args &&... args)
        :
            _values(),
            _index(Index)
        {
            this->_construct_nth(pak::index<Index>, std::forward<Args>(args)...);
        }

        template<std::size_t Index, typename U, typename... Args>
        requires (
            Index < sizeof...(Types)

            and impl::variant_constructible_from<Types...[Index], std::initializer_list<U>, Args...>
        )
        constexpr explicit variant(std::in_place_index_t<Index>, std::initializer_list<U> ilist, Args &&... args)
        :
            _values(),
            _index(Index)
        {
            this->_construct_nth(pak::index<Index>, std::move(ilist), std::forward<Args>(args)...);
        }

        template<typename T, typename... Args, std::size_t Index = impl::select_variant_index<T, Types...>>
        requires (impl::variant_constructible_from<T, Args...>)
        constexpr explicit variant(std::in_place_type_t<T>, Args &&... args)
        :
            variant(std::in_place_index<Index>, std::forward<Args>(args)...)
        {}

        template<typename T, typename U, typename... Args, std::size_t Index = impl::select_variant_index<T, Types...>>
        requires (impl::variant_constructible_from<T, std::initializer_list<U>, Args...>)
        constexpr explicit variant(std::in_place_type_t<T>, std::initializer_list<U> ilist, Args &&... args)
        :
            variant(std::in_place_index<Index>, std::move(ilist), std::forward<Args>(args)...)
        {}

        template<std::size_t Index, typename F, typename... Args>
        requires (
            requires {
                Types...[Index](std::invoke(std::declval<F>(), std::declval<Args>()...));
            }

            and (
                not std::is_lvalue_reference_v<Types...[Index]>

                or impl::variant_constructible_from<
                    Types...[Index],
                    std::invoke_result_t<F, Args...>
                >
            )
        )
        constexpr variant(impl::in_place_invoke_t, std::in_place_index_t<Index>, F &&f, Args &&...args)
        :
            _values(
                impl::in_place_invoke,
                std::in_place_index<Index>,

                [&]() {
                    if constexpr (std::is_lvalue_reference_v<Types...[Index]>) {
                        auto &reference = Types...[Index](
                            std::invoke(std::forward<F>(f), std::forward<Args>(args)...)
                        );

                        return std::addressof(reference);
                    } else {
                        return std::invoke(std::forward<F>(f), std::forward<Args>(args)...);
                    }
                }
            ),
            _index(Index)
        {}

        template<typename Other, std::size_t Index = conversion_index_of(^^Other)>
        requires (
            impl::variant_constructible_from<Types...[Index], Other>

            and not impl::is_in_place_specialization<std::remove_cvref_t<Other>>

            and not impl::unqualified_same_as<Other, variant>
        )
        constexpr explicit(false) variant(Other &&other) : variant(std::in_place_index<Index>, std::forward<Other>(other)) {}

        template<typename Other, std::size_t Index = conversion_index_of(^^Other)>
        requires (
            impl::variant_assignable_from<Types...[Index], Other>

            and impl::variant_constructible_from<Types...[Index], Other>

            and impl::variant_can_emplace_different<variant, Index, Other>

            and not impl::unqualified_same_as<Other, variant>
        )
        constexpr auto operator =(this variant &self, Other &&other)
            noexcept(impl::variant_nothrow_assignable_from<Types...[Index], Other>)
        -> variant &
        {
            self.assign(pak::index<Index>, std::forward<Other>(other));

            return self;
        }

        constexpr auto index(this const variant &self) noexcept -> std::size_t {
            return self._index;
        }

        template<typename T, std::size_t Index = impl::select_variant_index<T, Types...>>
        constexpr auto holds_alternative(this const variant &self, pak::type_t<T>) noexcept -> bool {
            return self.index() == Index;
        }

        static consteval auto _nth_value_accessor(std::size_t index) -> std::meta::info {
            return substitute(^^impl::recursive_union_accessor, {
                std::meta::reflect_constant(index),

                impl::adapt_for_variant(^^Types)...
            });
        }

        template<std::size_t Index>
        requires (Index < sizeof...(Types))
        constexpr auto _nth_value_ptr(this variant &self, pak::index_t<Index>) -> auto {
            static constexpr auto Accessor = [: _nth_value_accessor(Index) :];

            return std::addressof(Accessor(self._values));
        }

        template<std::size_t Index>
        requires (Index < sizeof...(Types))
        constexpr auto _nth_value_ptr(this const variant &self, pak::index_t<Index>) -> auto {
            static constexpr auto Accessor = [: _nth_value_accessor(Index) :];

            return std::addressof(Accessor(self._values));
        }


        template<std::size_t Index, typename Self>
        requires (Index < sizeof...(Types))
        static constexpr auto _get_unchecked(Self &&self) noexcept -> decltype(auto)
            PAK_PRE(self._index == Index)
        {
            static constexpr auto Accessor = [: _nth_value_accessor(Index) :];

            if constexpr (std::is_lvalue_reference_v<Types...[Index]>) {
                /* For lvalue references, we dereference the stored pointer. */

                return *Accessor(self._values);
            } else {
                return std::forward_like<Self>(Accessor(self._values));
            }
        }

        template<std::size_t Index>
        requires (Index < sizeof...(Types))
        constexpr auto get_unchecked(this variant &self, pak::index_t<Index>) noexcept -> decltype(auto) {
            return _get_unchecked<Index>(self);
        }

        template<std::size_t Index>
        requires (Index < sizeof...(Types))
        constexpr auto get_unchecked(this const variant &self, pak::index_t<Index>) noexcept -> decltype(auto) {
            return _get_unchecked<Index>(self);
        }

        template<std::size_t Index>
        requires (Index < sizeof...(Types))
        constexpr auto get_unchecked(this variant &&self, pak::index_t<Index>) noexcept -> decltype(auto) {
            return _get_unchecked<Index>(std::move(self));
        }

        template<std::size_t Index>
        requires (Index < sizeof...(Types))
        constexpr auto get_unchecked(this const variant &&self, pak::index_t<Index>) noexcept -> decltype(auto) {
            return _get_unchecked<Index>(std::move(self));
        }

        template<typename T, std::size_t Index = impl::select_variant_index<T, Types...>>
        constexpr auto get_unchecked(this variant &self, pak::type_t<T>) noexcept -> decltype(auto) {
            return _get_unchecked<Index>(self);
        }

        template<typename T, std::size_t Index = impl::select_variant_index<T, Types...>>
        constexpr auto get_unchecked(this const variant &self, pak::type_t<T>) noexcept -> decltype(auto) {
            return _get_unchecked<Index>(self);
        }

        template<typename T, std::size_t Index = impl::select_variant_index<T, Types...>>
        constexpr auto get_unchecked(this variant &&self, pak::type_t<T>) noexcept -> decltype(auto) {
            return _get_unchecked<Index>(std::move(self));
        }

        template<typename T, std::size_t Index = impl::select_variant_index<T, Types...>>
        constexpr auto get_unchecked(this const variant &&self, pak::type_t<T>) noexcept -> decltype(auto) {
            return _get_unchecked<Index>(std::move(self));
        }

        template<std::size_t Index>
        requires (Index < sizeof...(Types))
        constexpr auto try_get(this variant &self, pak::index_t<Index> index) noexcept -> std::optional<decltype(self.get_unchecked(index))> {
            if (self.index() != Index) {
                return std::nullopt;
            }

            return self.get_unchecked(index);
        }

        template<std::size_t Index>
        requires (Index < sizeof...(Types))
        constexpr auto try_get(this const variant &self, pak::index_t<Index> index) noexcept -> std::optional<decltype(self.get_unchecked(index))> {
            if (self.index() != Index) {
                return std::nullopt;
            }

            return self.get_unchecked(index);
        }

        template<std::size_t Index>
        requires (Index < sizeof...(Types))
        constexpr auto try_get(this variant &&self, pak::index_t<Index> index) noexcept -> std::optional<Types...[Index]>
            requires (std::is_constructible_v<Types...[Index], decltype(std::move(self).get_unchecked(index))>)
        {
            if (self.index() != Index) {
                return std::nullopt;
            }

            return std::move(self).get_unchecked(index);
        }

        template<std::size_t Index>
        requires (Index < sizeof...(Types))
        constexpr auto try_get(this const variant &&self, pak::index_t<Index> index) noexcept -> std::optional<Types...[Index]>
            requires (std::is_constructible_v<Types...[Index], decltype(std::move(self).get_unchecked(index))>)
        {
            if (self.index() != Index) {
                return std::nullopt;
            }

            return std::move(self).get_unchecked(index);
        }

        template<typename T, std::size_t Index = impl::select_variant_index<T, Types...>>
        constexpr auto try_get(this variant &self, pak::type_t<T>) noexcept -> auto {
            return self.try_get(pak::index<Index>);
        }

        template<typename T, std::size_t Index = impl::select_variant_index<T, Types...>>
        constexpr auto try_get(this const variant &self, pak::type_t<T>) noexcept -> auto {
            return self.try_get(pak::index<Index>);
        }

        template<typename T, std::size_t Index = impl::select_variant_index<T, Types...>>
        constexpr auto try_get(this variant &&self, pak::type_t<T> type) noexcept -> auto
            requires (std::is_constructible_v<T, decltype(std::move(self).get_unchecked(type))>)
        {
            return std::move(self).try_get(pak::index<Index>);
        }

        template<typename T, std::size_t Index = impl::select_variant_index<T, Types...>>
        constexpr auto try_get(this const variant &&self, pak::type_t<T> type) noexcept -> auto
            requires (std::is_constructible_v<T, decltype(std::move(self).get_unchecked(type))>)
        {
            return std::move(self).try_get(pak::index<Index>);
        }

        template<typename Visitor>
        requires (impl::invocable_with_indices<Visitor, sizeof...(Types)>)
        constexpr auto visit_index(this const variant &self, Visitor &&visitor)
            noexcept(
                impl::nothrow_invocable_with_indices<Visitor, sizeof...(Types)>
            )
        -> decltype(auto)
            PAK_PRE(self._index < sizeof...(Types))
        {
            template for (constexpr auto Index : std::views::indices(sizeof...(Types))) {
                if (self._index == Index) {
                    return std::invoke(std::forward<Visitor>(visitor), pak::index<Index>);
                }
            }

            std::unreachable();
        }

        template<typename Self, typename Visitor>
        requires (impl::visitor_for_variant<Visitor, Self>)
        constexpr auto visit(this Self &&self, Visitor &&visitor)
            noexcept(impl::nothrow_visitor_for_variant<Visitor, Self>)
        -> decltype(auto)
        {
            return self.visit_index([&](auto index) {
                return std::invoke(
                    std::forward<Visitor>(visitor),

                    /*
                        NOTE: The standard 'visit' method
                        uses a C-style cast here to allow
                        for classes which privately derive
                        from 'std::variant' to call the method.

                        We don't do that here and instead do
                        what the free function 'std::visit'
                        allows, which is only public derivation.
                    */
                    impl::as_variant(std::forward<Self>(self)).get_unchecked(index)
                );
            });
        }

        /*

            NOTE: Because there are no indices
            and no values to visit for an empty
            variant, we provide these alternative
            interfaces which for non-empty variants
            will defer to 'visit_index' and 'visit',
            and for empty variants will just do nothing.

            They always return 'void', in order
            to keep generic programming consistent.
        */

        template<typename Visitor>
        requires (impl::invocable_with_indices<Visitor, sizeof...(Types)>)
        constexpr auto maybe_visit_index(this const variant &self, Visitor &&visitor)
            noexcept(
                impl::nothrow_invocable_with_indices<Visitor, sizeof...(Types)>
            )
        -> void
        {
            self.visit_index(std::forward<Visitor>(visitor));
        }

        template<typename Self, typename Visitor>
        requires (impl::visitor_for_variant<Visitor, Self>)
        constexpr auto maybe_visit(this Self &&self, Visitor &&visitor)
            noexcept(impl::nothrow_visitor_for_variant<Visitor, Self>)
        -> void
        {
            impl::as_variant(std::forward<Self>(self)).visit(std::forward<Visitor>(visitor));
        }

        template<std::size_t Index, typename... Args>
        requires (
            Index < sizeof...(Types)

            and impl::variant_constructible_from<
                Types...[Index],

                Args...
            >
        )
        constexpr auto _construct_nth(this variant &self, pak::index_t<Index>, Args &&... args)
            PAK_PRE(self._index == Index)
        {
            static constexpr auto Accessor = [: _nth_value_accessor(Index) :];

            if constexpr (std::is_lvalue_reference_v<Types...[Index]>) {
                /* NOTE: 'sizeof...(Args)' is checked to be exactly '1'. */
                auto &converted = Types...[Index](std::forward<Args>(args)...);

                Accessor.construct(self._values, std::addressof(converted));
            } else {
                Accessor.construct(self._values, std::forward<Args>(args)...);
            }
        }

        template<std::size_t Index, typename... Args>
        requires (
            Index < sizeof...(Types)

            and impl::variant_constructible_from<
                Types...[Index],

                Args...
            >

            and impl::variant_can_emplace_different<variant, Index, Args...>
        )
        constexpr auto _emplace_different(this variant &self, pak::index_t<Index> index, Args &&...args) -> Types...[Index] &
            PAK_PRE(self._index != Index)
        {
            /*
                For this function, we need to make sure
                that if constructing the new value throws,
                that we are able to fall back to a valid state.

                Particularly, we have to make sure that the
                variant can still hold an object following
                a thrown exception, so that when our destructor
                runs we don't introduce undefined behavior
                by trying to destroy an already-destroyed object.

                The standard variant solves this by having
                an "invalid" state of 'valueless_by_exception'.

                That felt unsatisfactory to me, and so instead
                here we go the route of 'std::expected' where
                either all types must support no-throw move
                construction, or all types but one must, in
                order for this operation to be supported. That
                allows us to ensure that even when an exception
                is thrown, we can still end up with a valid state
                in which we are holding a value.
            */

            /*
                If exceptions are disabled, then
                we don't have to do anything special.
            */
            #if not defined(__cpp_exceptions)

            self._destroy_current();

            self._index = index;
            self._construct_nth(index, std::forward<Args>(args)...);

            #else

            using Target = Types...[Index];

            if constexpr (std::is_nothrow_constructible_v<Target, Args...>) {
                /*
                    If there's no risk of an exception
                    corrupting the variant, then we
                    don't have to do anything special.
                */

                self._destroy_current();

                self._index = index;
                self._construct_nth(index, std::forward<Args>(args)...);
            } else if constexpr (std::is_lvalue_reference_v<Target>) {
                /*
                    If constructing the lvalue reference
                    could throw an exception, then we
                    first construct the reference before
                    destroying the current value.
                */

                auto &reference = Target(std::forward<Args>(args)...);

                self._destroy_current();

                self._index = index;
                self._construct_nth(index, reference);
            } else if constexpr (std::is_nothrow_move_constructible_v<Target>) {
                /*
                    If constructing the new value could throw,
                    but we can move it into place without risk
                    of an exception, then we first construct
                    the new value before destroying the old one,
                    and then move that new value into place.
                */

                auto tmp = Target(std::forward<Args>(args)...);

                self._destroy_current();

                self._index = index;
                self._construct_nth(index, std::move(tmp));
            } else {
                /*
                    If constructing the new value could throw
                    and it can't be moved into place without
                    risk of an exception, then that means
                    the current type *must* be no-throw move
                    constructible, and so we temporarily
                    move our current value out into a variable,
                    and in the event of an exception when
                    constructing the new value, then we just
                    move that old value back into place.
                */

                self.visit_index([&](auto old_index) {
                    static constexpr auto OldAccessor = [: _nth_value_accessor(old_index) :];

                    auto &old_value = OldAccessor(self._values);

                    auto tmp = std::move(old_value);

                    std::destroy_at(std::addressof(old_value));

                    self._index = index;

                    try {
                        self._construct_nth(index, std::forward<Args>(args)...);
                    } catch (...) {
                        self._index = old_index;
                        std::construct_at(std::addressof(old_value), std::move(tmp));

                        throw;
                    }
                });
            }

            #endif

            return self.get_unchecked(index);
        }

        template<std::size_t Index, typename... Args>
        constexpr auto _emplace_impl(this variant &self, pak::index_t<Index> index, Args &&... args) -> Types...[Index] & {
            using Target = Types...[Index];

            if constexpr (std::is_nothrow_constructible_v<Target, Args...>) {
                self._destroy_current();

                self._index = index;
                self._construct_nth(index, std::forward<Args>(args)...);
            } else if constexpr (std::is_lvalue_reference_v<Target>) {
                auto &reference = Target(std::forward<Args>(args)...);

                self._destroy_current();

                self._index = index;
                self._construct_nth(index, reference);
            } else {
                auto tmp = Target(std::forward<Args>(args)...);

                self._destroy_current();

                self._index = index;
                self._construct_nth(index, std::move(tmp));
            }

            return self.get_unchecked(index);
        }

        template<std::size_t Index, typename... Args>
        requires (
            Index < sizeof...(Types)

            and impl::variant_constructible_from<
                Types...[Index],

                Args...
            >

            and impl::variant_can_emplace<variant, Index, Args...>
        )
        constexpr auto emplace(this variant &self, pak::index_t<Index> index, Args &&... args) -> Types...[Index] & {
            return self._emplace_impl(index, std::forward<Args>(args)...);
        }

        template<std::size_t Index, typename U, typename... Args>
        requires (
            Index < sizeof...(Types)

            and impl::variant_constructible_from<
                Types...[Index],

                std::initializer_list<U>,
                Args...
            >

            and impl::variant_can_emplace<variant, Index, Args...>
        )
        constexpr auto emplace(this variant &self, pak::index_t<Index> index, std::initializer_list<U> ilist, Args &&... args) -> Types...[Index] & {
            return self._emplace_impl(index, std::move(ilist), std::forward<Args>(args)...);
        }

        template<typename T, typename... Args, std::size_t Index = impl::select_variant_index<T, Types...>>
        requires (
            impl::variant_constructible_from<T, Args...>

            and impl::variant_can_emplace<variant, Index, Args...>
        )
        constexpr auto emplace(this variant &self, pak::type_t<T>, Args &&... args) -> T & {
            return self.emplace(pak::index<Index>, std::forward<Args>(args)...);
        }

        template<typename T, typename U, typename... Args, std::size_t Index = impl::select_variant_index<T, Types...>>
        requires (
            impl::variant_constructible_from<T, std::initializer_list<U>, Args...>

            and impl::variant_can_emplace<variant, Index, Args...>
        )
        constexpr auto emplace(this variant &self, pak::type_t<T>, std::initializer_list<U> ilist, Args &&... args) -> T & {
            return self.emplace(pak::index<Index>, std::move(ilist), std::forward<Args>(args)...);
        }

        template<std::size_t Index, typename Other>
        constexpr auto _assign_impl(this variant &self, pak::index_t<Index> index, Other &&other) -> Types...[Index] & {
            static constexpr auto Accessor = [: _nth_value_accessor(index) :];

            if (self.index() == index) {
                if constexpr (std::is_lvalue_reference_v<Types...[Index]>) {
                    auto &converted = Types...[Index](std::forward<Other>(other));

                    Accessor(self._values) = std::addressof(converted);
                } else {
                    Accessor(self._values) = std::forward<Other>(other);
                }
            } else {
                self._emplace_different(index, std::forward<Other>(other));
            }

            return self.get_unchecked(index);
        }

        template<std::size_t Index, typename Other>
        requires (
            impl::variant_assignable_from<Types...[Index], Other>

            and impl::variant_constructible_from<Types...[Index], Other>

            and impl::variant_can_emplace_different<variant, Index, Other>
        )
        constexpr auto assign(this variant &self, pak::index_t<Index> index, Other &&other) -> Types...[Index] & {
            return self._assign_impl(index, std::forward<Other>(other));
        }

        template<std::size_t Index, typename U>
        requires (
            impl::variant_assignable_from<Types...[Index], std::initializer_list<U>>

            and impl::variant_constructible_from<Types...[Index], std::initializer_list<U>>

            and impl::variant_can_emplace_different<variant, Index, std::initializer_list<U>>
        )
        constexpr auto assign(this variant &self, pak::index_t<Index> index, std::initializer_list<U> ilist) -> Types...[Index] & {
            return self._assign_impl(index, std::move(ilist));
        }

        template<typename T, typename Other, std::size_t Index = impl::select_variant_index<T, Types...>>
        requires (
            impl::variant_assignable_from<T, Other>

            and impl::variant_constructible_from<T, Other>

            and impl::variant_can_emplace_different<variant, Index, Other>
        )
        constexpr auto assign(this variant &self, pak::type_t<T>, Other &&other) -> T & {
            return self._assign_impl(pak::index<Index>, std::forward<Other>(other));
        }

        template<typename T, typename U, std::size_t Index = impl::select_variant_index<T, Types...>>
        requires (
            impl::variant_assignable_from<T, std::initializer_list<U>>

            and impl::variant_constructible_from<T, std::initializer_list<U>>

            and impl::variant_can_emplace_different<variant, Index, std::initializer_list<U>>
        )
        constexpr auto assign(this variant &self, pak::type_t<T>, std::initializer_list<U> ilist) -> T & {
            return self._assign_impl(pak::index<Index>, std::move(ilist));
        }

        template<std::size_t SelfIndex, std::size_t OtherIndex>
        constexpr auto _swap_different(this variant &self, variant &other) -> void {
            if constexpr (std::is_lvalue_reference_v<Types...[SelfIndex]>) {
                auto &tmp = self.get_unchecked(pak::index<SelfIndex>);

                self._emplace_different(pak::index<OtherIndex>, std::move(other).get_unchecked(pak::index<OtherIndex>));
                other._emplace_different(pak::index<SelfIndex>, tmp);
            } else {
                auto tmp = std::move(self).get_unchecked(pak::index<SelfIndex>);

                self._emplace_different(pak::index<OtherIndex>, std::move(other).get_unchecked(pak::index<OtherIndex>));
                other._emplace_different(pak::index<SelfIndex>, std::move(tmp));
            }
        }

        constexpr auto swap(this variant &self, variant &other)
            noexcept(_all_types(
                std::meta::is_nothrow_move_constructible_type,
                std::meta::is_nothrow_swappable_type
            ))
        -> void
            requires (
                _all_types(
                    std::meta::is_move_constructible_type,
                    std::meta::is_swappable_type
                )

                and impl::can_variant_recover_throwing_move_constructor(^^variant)
            )
        {
            self.visit_index([&](auto self_index) {
                if (self_index == other._index) {
                    static constexpr auto Accessor = [: _nth_value_accessor(self_index) :];

                    using std::swap;

                    swap(Accessor(self._values), Accessor(other._values));

                    return;
                }

                other.visit_index([&](auto other_index) {
                    self._swap_different<self_index, other_index>(other);
                });
            });
        }

        friend constexpr auto swap(variant &lhs, variant &rhs)
            noexcept(noexcept(lhs.swap(rhs)))
        -> void
            requires (
                _all_types(
                    std::meta::is_move_constructible_type,
                    std::meta::is_swappable_type
                )

                and impl::can_variant_recover_throwing_move_constructor(^^variant)
            )
        {
            lhs.swap(rhs);
        }

        friend constexpr auto operator ==(const variant &lhs, const variant &rhs) -> bool
            requires (impl::compares_equal<Types> and ...)
        {
            if (lhs.index() != rhs.index()) {
                return false;
            }

            return lhs.visit_index([&](auto index) -> bool {
                return std::as_const(lhs.get_unchecked(index)) == std::as_const(rhs.get_unchecked(index));
            });
        }

        friend constexpr auto operator !=(const variant &lhs, const variant &rhs) -> bool
            requires (impl::compares_not_equal<Types> and ...)
        {
            if (lhs.index() != rhs.index()) {
                return true;
            }

            return lhs.visit_index([&](auto index) -> bool {
                return std::as_const(lhs.get_unchecked(index)) != std::as_const(rhs.get_unchecked(index));
            });
        }

        friend constexpr auto operator <(const variant &lhs, const variant &rhs) -> bool
            requires (impl::compares_less<Types> and ...)
        {
            if (lhs.index() < rhs.index()) {
                return true;
            }

            if (lhs.index() > rhs.index()) {
                return false;
            }

            return lhs.visit_index([&](auto index) -> bool {
                return std::as_const(lhs.get_unchecked(index)) < std::as_const(rhs.get_unchecked(index));
            });
        }

        friend constexpr auto operator >(const variant &lhs, const variant &rhs) -> bool
            requires (impl::compares_greater<Types> and ...)
        {
            if (lhs.index() > rhs.index()) {
                return true;
            }

            if (lhs.index() < rhs.index()) {
                return false;
            }

            return lhs.visit_index([&](auto index) -> bool {
                return std::as_const(lhs.get_unchecked(index)) > std::as_const(rhs.get_unchecked(index));
            });
        }

        friend constexpr auto operator <=(const variant &lhs, const variant &rhs) -> bool
            requires (impl::compares_less_equal<Types> and ...)
        {
            if (lhs.index() < rhs.index()) {
                return true;
            }

            if (lhs.index() > rhs.index()) {
                return false;
            }

            return lhs.visit_index([&](auto index) -> bool {
                return std::as_const(lhs.get_unchecked(index)) <= std::as_const(rhs.get_unchecked(index));
            });
        }

        friend constexpr auto operator >=(const variant &lhs, const variant &rhs) -> bool
            requires (impl::compares_greater_equal<Types> and ...)
        {
            if (lhs.index() > rhs.index()) {
                return true;
            }

            if (lhs.index() < rhs.index()) {
                return false;
            }

            return lhs.visit_index([&](auto index) {
                return std::as_const(lhs.get_unchecked(index)) >= std::as_const(rhs.get_unchecked(index));
            });
        }

        friend constexpr auto operator <=>(const variant &lhs, const variant &rhs) -> auto
            requires (std::three_way_comparable<Types> and ...)
        {
            using Result = std::common_comparison_category_t<
                std::compare_three_way_result_t<Types>...
            >;

            const auto index_cmp = (lhs.index() <=> rhs.index());
            if (index_cmp != 0) {
                return Result{index_cmp};
            }

            return lhs.visit_index([&](auto index) -> Result {
                return std::as_const(lhs.get_unchecked(index)) <=> std::as_const(rhs.get_unchecked(index));
            });
        }
    };

    /*
        Partial specialization for a single alternative.

        We *could* roll this into the primary template
        with some trickery with the index type, but
        ultimately I think things just end up clearer
        with it being separated like this, and it
        becomes super easy to provide slightly divergent
        behavior from the primary template, like when
        it's possible to trivially copy and whatnot.
    */
    template<typename T>
    struct variant<T> {
        using _value_type = [: impl::adapt_for_variant(^^T) :];

        static consteval auto has_conversion_index(std::meta::info other_type) -> bool {
            if (not is_type(other_type)) {
                pak::const_error(
                    "Provided reflection is not a type",

                    {other_type}
                );
            }

            return impl::satisfies(^^impl::variant_convertible_to, {other_type, ^^T});
        }

        static consteval auto conversion_index_of(std::meta::info other_type) -> std::size_t {
            if (not has_conversion_index(other_type)) {
                pak::const_error(
                    "Provided type has no conversion index for the variant",

                    {^^variant, other_type}
                );
            }

            return 0;
        }

        _value_type _value;

        constexpr ~variant() = default;

        constexpr variant(const variant &) = default;
        constexpr auto operator =(const variant &) -> variant & = default;

        constexpr variant(variant &&) = default;
        constexpr auto operator =(variant &&) -> variant & = default;

        constexpr variant()
            noexcept(std::is_nothrow_default_constructible_v<T>)
            requires (std::is_default_constructible_v<T>)
        :
            _value()
        {}

        template<typename... Args>
        requires (
            impl::variant_constructible_from<T, Args...>

            and not std::is_lvalue_reference_v<T>
        )
        constexpr explicit variant(std::in_place_index_t<0>, Args &&... args)
        :
            _value(std::forward<Args>(args)...)
        {}

        template<typename... Args>
        requires (
            impl::variant_constructible_from<T, Args...>

            and std::is_lvalue_reference_v<T>
        )
        constexpr explicit variant(std::in_place_index_t<0>, Args &&... args)
        :
            _value(std::addressof(
                T(std::forward<Args>(args)...)
            ))
        {}

        template<typename U, typename... Args>
        requires (
            impl::variant_constructible_from<T, std::initializer_list<U>, Args...>

            and not std::is_lvalue_reference_v<T>
        )
        constexpr explicit variant(std::in_place_index_t<0>, std::initializer_list<U> ilist, Args &&... args)
        :
            _value(std::move(ilist), std::forward<Args>(args)...)
        {}

        template<typename U, typename... Args>
        requires (
            impl::variant_constructible_from<T, std::initializer_list<U>, Args...>

            and std::is_lvalue_reference_v<T>
        )
        constexpr explicit variant(std::in_place_index_t<0>, std::initializer_list<U> ilist, Args &&... args)
        :
            _value(std::addressof(
                T(std::move(ilist), std::forward<Args>(args)...)
            ))
        {}

        template<typename... Args>
        requires (impl::variant_constructible_from<T, Args...>)
        constexpr explicit variant(std::in_place_type_t<T>, Args &&... args)
        :
            variant(std::in_place_index<0>, std::forward<Args>(args)...)
        {}

        template<typename U, typename... Args>
        requires (impl::variant_constructible_from<T, std::initializer_list<U>, Args...>)
        constexpr explicit variant(std::in_place_type_t<T>, std::initializer_list<U> ilist, Args &&... args)
        :
            variant(std::in_place_index<0>, std::move(ilist), std::forward<Args>(args)...)
        {}

        template<typename F, typename... Args>
        requires (
            requires {
                T(std::invoke(std::declval<F>(), std::declval<Args>()...));
            }

            and (
                not std::is_lvalue_reference_v<T>

                or impl::variant_constructible_from<
                    T, std::invoke_result_t<F, Args...>
                >
            )
        )
        constexpr variant(impl::in_place_invoke_t, std::in_place_index_t<0>, F &&f, Args &&... args)
        :
            _value([&]() {
                if constexpr (std::is_lvalue_reference_v<T>) {
                    auto &reference = T(
                        std::invoke(std::forward<F>(f), std::forward<Args>(args)...)
                    );

                    return std::addressof(reference);
                } else {
                    return std::invoke(std::forward<F>(f), std::forward<Args>(args)...);
                }
            }())
        {}

        template<impl::variant_convertible_to<T> Other>
        requires (
            impl::variant_constructible_from<T, Other>

            and not impl::is_in_place_specialization<std::remove_cvref_t<Other>>

            and not impl::unqualified_same_as<Other, variant>
        )
        constexpr explicit(false) variant(Other &&other)
        :
            variant(std::in_place_index<0>, std::forward<Other>(other))
        {}

        template<typename Other>
        requires (
            impl::variant_assignable_from<T, Other>

            and not impl::unqualified_same_as<Other, variant>
        )
        constexpr auto operator =(this variant &self, Other &&other)
            noexcept(impl::variant_nothrow_assignable_from<T, Other>)
        -> variant &
        {
            self.assign(pak::index<0>, std::forward<Other>(other));

            return self;
        }

        constexpr auto index(this const variant &) noexcept -> std::size_t {
            return 0;
        }

        constexpr auto holds_alternative(this const variant &, pak::type_t<T>) noexcept -> bool {
            return true;
        }

        template<typename Self>
        static constexpr auto _get_unchecked(Self &&self) noexcept -> decltype(auto) {
            if constexpr (std::is_lvalue_reference_v<T>) {
                /* For lvalue references, we dereference the stored pointer. */

                return *self._value;
            } else {
                return std::forward_like<Self>(self._value);
            }
        }

        constexpr auto get_unchecked(this variant &self, pak::index_t<0>) noexcept -> decltype(auto) {
            return _get_unchecked(self);
        }

        constexpr auto get_unchecked(this const variant &self, pak::index_t<0>) noexcept -> decltype(auto) {
            return _get_unchecked(self);
        }

        constexpr auto get_unchecked(this variant &&self, pak::index_t<0>) noexcept -> decltype(auto) {
            return _get_unchecked(std::move(self));
        }

        constexpr auto get_unchecked(this const variant &&self, pak::index_t<0>) noexcept -> decltype(auto) {
            return _get_unchecked(std::move(self));
        }

        constexpr auto get_unchecked(this variant &self, pak::type_t<T>) noexcept -> decltype(auto) {
            return _get_unchecked(self);
        }

        constexpr auto get_unchecked(this const variant &self, pak::type_t<T>) noexcept -> decltype(auto) {
            return _get_unchecked(self);
        }

        constexpr auto get_unchecked(this variant &&self, pak::type_t<T>) noexcept -> decltype(auto) {
            return _get_unchecked(std::move(self));
        }

        constexpr auto get_unchecked(this const variant &&self, pak::type_t<T>) noexcept -> decltype(auto) {
            return _get_unchecked(std::move(self));
        }

        constexpr auto try_get(this variant &self, pak::index_t<0> index) noexcept -> auto {
            return std::optional<decltype(self.get_unchecked(index))>(
                self.get_unchecked(index)
            );
        }

        constexpr auto try_get(this const variant &self, pak::index_t<0> index) noexcept -> auto {
            return std::optional<decltype(self.get_unchecked(index))>(
                self.get_unchecked(index)
            );
        }

        constexpr auto try_get(this variant &&self, pak::index_t<0> index) noexcept -> auto
            requires (std::is_constructible_v<T, decltype(std::move(self).get_unchecked(index))>)
        {
            return std::optional<T>(
                std::move(self).get_unchecked(index)
            );
        }

        constexpr auto try_get(this const variant &&self, pak::index_t<0> index) noexcept -> auto
            requires (std::is_constructible_v<T, decltype(std::move(self).get_unchecked(index))>)
        {
            return std::optional<T>(
                std::move(self).get_unchecked(index)
            );
        }

        constexpr auto try_get(this variant &self, pak::type_t<T>) noexcept -> auto {
            return self.try_get(pak::index<0>);
        }

        constexpr auto try_get(this const variant &self, pak::type_t<T>) noexcept -> auto {
            return self.try_get(pak::index<0>);
        }

        constexpr auto try_get(this variant &&self, pak::type_t<T> type) noexcept -> auto
            requires (std::is_constructible_v<T, decltype(std::move(self).get_unchecked(type))>)
        {
            return std::move(self).try_get(pak::index<0>);
        }

        constexpr auto try_get(this const variant &&self, pak::type_t<T> type) noexcept -> auto
            requires (std::is_constructible_v<T, decltype(std::move(self).get_unchecked(type))>)
        {
            return std::move(self).try_get(pak::index<0>);
        }

        template<typename Visitor>
        requires (impl::invocable_with_indices<Visitor, 1>)
        constexpr auto visit_index(this const variant &, Visitor &&visitor)
            noexcept(
                impl::nothrow_invocable_with_indices<Visitor, 1>
            )
        -> decltype(auto)
        {
            return std::invoke(std::forward<Visitor>(visitor), pak::index<0>);
        }

        template<typename Self, typename Visitor>
        requires (impl::visitor_for_variant<Visitor, Self>)
        constexpr auto visit(this Self &&self, Visitor &&visitor)
            noexcept(impl::nothrow_visitor_for_variant<Visitor, Self>)
        -> decltype(auto)
        {
            return std::invoke(
                std::forward<Visitor>(visitor),

                impl::as_variant(std::forward<Self>(self)).get_unchecked(pak::index<0>)
            );
        }

        template<typename Visitor>
        requires (impl::invocable_with_indices<Visitor, 1>)
        constexpr auto maybe_visit_index(this const variant &self, Visitor &&visitor)
            noexcept(
                impl::nothrow_invocable_with_indices<Visitor, 1>
            )
        -> void
        {
            self.visit_index(std::forward<Visitor>(visitor));
        }

        template<typename Self, typename Visitor>
        requires (impl::visitor_for_variant<Visitor, Self>)
        constexpr auto maybe_visit(this Self &&self, Visitor &&visitor)
            noexcept(impl::nothrow_visitor_for_variant<Visitor, Self>)
        -> void
        {
            impl::as_variant(std::forward<Self>(self)).visit(std::forward<Visitor>(visitor));
        }

        template<typename... Args>
        requires (impl::variant_constructible_from<T, Args...>)
        constexpr auto _construct(this variant &self, Args &&... args) -> void {
            if constexpr (std::is_lvalue_reference_v<T>) {
                auto &converted = T(std::forward<Args>(args)...);

                self._value = std::addressof(converted);
            } else {
                std::construct_at(std::addressof(self._value), std::forward<Args>(args)...);
            }
        }

        template<typename... Args>
        constexpr auto _emplace_impl(this variant &self, Args &&... args) -> T & {
            if constexpr (std::is_nothrow_constructible_v<T, Args...>) {
                std::destroy_at(std::addressof(self._value));

                self._construct(std::forward<Args>(args)...);
            } else if constexpr (std::is_lvalue_reference_v<T>) {
                auto &reference = T(std::forward<Args>(args)...);

                std::destroy_at(std::addressof(self._value));

                self._construct(reference);
            } else {
                auto tmp = T(std::forward<Args>(args)...);

                std::destroy_at(std::addressof(self._value));

                self._construct(std::move(tmp));
            }

            return self.get_unchecked(pak::index<0>);
        }

        template<typename... Args>
        requires (
            impl::variant_constructible_from<T, Args...>

            and impl::variant_can_emplace<variant, 0, Args...>
        )
        constexpr auto emplace(this variant &self, pak::index_t<0>, Args &&... args) -> T & {
            return self._emplace_impl(std::forward<Args>(args)...);
        }

        template<typename U, typename... Args>
        requires (
            impl::variant_constructible_from<T, std::initializer_list<U>, Args...>

            and impl::variant_can_emplace<variant, 0, Args...>
        )
        constexpr auto emplace(this variant &self, pak::index_t<0>, std::initializer_list<U> ilist, Args &&... args) -> T & {
            return self._emplace_impl(std::move(ilist), std::forward<Args>(args)...);
        }

        template<typename... Args>
        requires (
            impl::variant_constructible_from<T, Args...>

            and impl::variant_can_emplace<variant, 0, Args...>
        )
        constexpr auto emplace(this variant &self, pak::type_t<T>, Args &&... args) -> T & {
            return self._emplace_impl(std::forward<Args>(args)...);
        }

        template<typename U, typename... Args>
        requires (
            impl::variant_constructible_from<T, std::initializer_list<U>, Args...>

            and impl::variant_can_emplace<variant, 0, Args...>
        )
        constexpr auto emplace(this variant &self, pak::type_t<T>, std::initializer_list<U> ilist, Args &&... args) -> T & {
            return self._emplace_impl(std::move(ilist), std::forward<Args>(args)...);
        }

        template<typename Other>
        constexpr auto _assign_impl(this variant &self, Other &&other) -> T & {
            if constexpr (std::is_lvalue_reference_v<T>) {
                auto &converted = T(std::forward<Other>(other));

                self._value = std::addressof(converted);
            } else {
                self._value = std::forward<Other>(other);
            }

            return self.get_unchecked(pak::index<0>);
        }

        template<typename Other>
        requires (impl::variant_assignable_from<T, Other>)
        constexpr auto assign(this variant &self, pak::index_t<0>, Other &&other) -> T & {
            return self._assign_impl(std::forward<Other>(other));
        }

        template<typename U>
        requires (impl::variant_assignable_from<T, std::initializer_list<U>>)
        constexpr auto assign(this variant &self, pak::index_t<0>, std::initializer_list<U> ilist) -> T & {
            return self._assign_impl(std::move(ilist));
        }

        template<typename Other>
        requires (impl::variant_assignable_from<T, Other>)
        constexpr auto assign(this variant &self, pak::type_t<T>, Other &&other) -> T & {
            return self._assign_impl(std::forward<Other>(other));
        }

        template<typename U>
        requires (impl::variant_assignable_from<T, std::initializer_list<U>>)
        constexpr auto assign(this variant &self, pak::type_t<T>, std::initializer_list<U> ilist) -> T & {
            return self._assign_impl(std::move(ilist));
        }

        constexpr auto swap(this variant &self, variant &other)
            noexcept(std::is_nothrow_swappable_v<_value_type>)
        -> void
            requires (std::is_swappable_v<_value_type>)
        {
            using std::swap;

            swap(self._value, other._value);
        }

        friend constexpr auto swap(variant &lhs, variant &rhs)
            noexcept(noexcept(lhs.swap(rhs)))
        -> void
            requires (std::is_swappable_v<_value_type>)
        {
            lhs.swap(rhs);
        }

        friend constexpr auto operator ==(const variant &lhs, const variant &rhs) -> bool
            requires (impl::compares_equal<T>)
        {
            return std::as_const(lhs.get_unchecked(pak::index<0>)) == std::as_const(rhs.get_unchecked(pak::index<0>));
        }

        friend constexpr auto operator !=(const variant &lhs, const variant &rhs) -> bool
            requires (impl::compares_not_equal<T>)
        {
            return std::as_const(lhs.get_unchecked(pak::index<0>)) != std::as_const(rhs.get_unchecked(pak::index<0>));
        }

        friend constexpr auto operator <(const variant &lhs, const variant &rhs) -> bool
            requires (impl::compares_less<T>)
        {
            return std::as_const(lhs.get_unchecked(pak::index<0>)) < std::as_const(rhs.get_unchecked(pak::index<0>));
        }

        friend constexpr auto operator >(const variant &lhs, const variant &rhs) -> bool
            requires (impl::compares_greater<T>)
        {
            return std::as_const(lhs.get_unchecked(pak::index<0>)) > std::as_const(rhs.get_unchecked(pak::index<0>));
        }

        friend constexpr auto operator <=(const variant &lhs, const variant &rhs) -> bool
            requires (impl::compares_less_equal<T>)
        {
            return std::as_const(lhs.get_unchecked(pak::index<0>)) <= std::as_const(rhs.get_unchecked(pak::index<0>));
        }

        friend constexpr auto operator >=(const variant &lhs, const variant &rhs) -> bool
            requires (impl::compares_greater_equal<T>)
        {
            return std::as_const(lhs.get_unchecked(pak::index<0>)) >= std::as_const(rhs.get_unchecked(pak::index<0>));
        }

        friend constexpr auto operator <=>(const variant &lhs, const variant &rhs) -> auto
            requires (std::three_way_comparable<T>)
        {
            return std::as_const(lhs.get_unchecked(pak::index<0>)) <=> std::as_const(rhs.get_unchecked(pak::index<0>));
        }
    };

    /*
        Empty specialization.

        This is separated from the primary template
        so that we can just explicitly 'delete' most
        of the 'variant' interface, which also allows
        us to give a reason why the functions are deleted.

        I think it just also makes the implementation simpler.
    */
    template<>
    struct variant<> {
        static consteval auto has_conversion_index(std::meta::info other_type) -> bool {
            if (not is_type(other_type)) {
                pak::const_error(
                    "Provided reflection is not a type",

                    {other_type}
                );
            }

            return false;
        }

        static consteval auto conversion_index_of(std::meta::info other_type) -> std::size_t {
            pak::const_error(
                "An empty variant has no index to convert to",

                {other_type}
            );
        }

        constexpr ~variant() = default;

        constexpr variant(const variant &) = default;
        constexpr auto operator =(const variant &) -> variant & = default;

        constexpr variant(variant &&) = default;
        constexpr auto operator =(variant &&) -> variant & = default;

        constexpr variant() = default;

        template<std::size_t Index, typename... Args>
        explicit variant(std::in_place_index_t<Index>, Args &&...) = delete("An empty variant can only be default-constructed");

        template<std::size_t Index, typename U, typename... Args>
        explicit variant(std::in_place_index_t<Index>, std::initializer_list<U>, Args &&...) = delete("An empty variant can only be default-constructed");

        template<typename T, typename... Args>
        explicit variant(std::in_place_type_t<T>, Args &&...) = delete("An empty variant can only be default-constructed");

        template<typename T, typename U, typename... Args>
        explicit variant(std::in_place_type_t<T>, std::initializer_list<U>, Args &&...) = delete("An empty variant can only be default-constructed");

        template<typename Other>
        requires (
            not impl::is_in_place_specialization<std::remove_cvref_t<Other>>

            and not impl::unqualified_same_as<Other, variant>
        )
        variant(Other &&) = delete("An empty variant can only be default-constructed");

        template<typename Other>
        requires (not impl::unqualified_same_as<Other, variant>)
        auto operator =(this variant &self, Other &&) -> variant & = delete("An empty variant cannot store a value");

        auto index(this const variant &) -> std::size_t = delete("An empty variant has no index");

        template<typename T>
        auto holds_alternative(this const variant &, pak::type_t<T>) = delete("An empty variant holds no alternative");

        template<std::size_t Index>
        auto get_unchecked(this const variant &, pak::index_t<Index>) -> void = delete("An empty variant has no value to get");

        template<typename T>
        auto get_unchecked(this const variant &, pak::type_t<T>) -> void = delete("An empty variant has no value to get");

        template<std::size_t Index>
        auto try_get(this const variant &, pak::index_t<Index>) -> void = delete("An empty variant has no value to get");

        template<typename T>
        auto try_get(this const variant &, pak::type_t<T>) -> void = delete("An empty variant has no value to get");

        auto visit_index(this const variant &, auto &&) -> void = delete("An empty variant has no index to visit");

        auto visit(this const variant &, auto &&) -> void = delete("An empty variant has no value to visit");

        constexpr auto maybe_visit_index(this const variant &, auto &&) noexcept -> void {}

        constexpr auto maybe_visit(this const variant &, auto &&) noexcept -> void {}

        template<std::size_t Index, typename... Args>
        auto emplace(this variant &, pak::index_t<Index>, Args &&...) -> void = delete("An empty variant cannot emplace a value");

        template<std::size_t Index, typename U, typename... Args>
        auto emplace(this variant &, pak::index_t<Index>, std::initializer_list<U>, Args &&...) -> void = delete("An empty variant cannot emplace a value");

        template<typename T, typename... Args>
        auto emplace(this variant &, pak::type_t<T>, Args &&...) -> void = delete("An empty variant cannot emplace a value");

        template<typename T, typename U, typename... Args>
        auto emplace(this variant &, pak::type_t<T>, std::initializer_list<U>, Args &&...) -> void = delete("An empty variant cannot emplace a value");

        template<std::size_t Index, typename Other>
        auto assign(this variant &, pak::index_t<Index>, Other &&) -> void = delete("An empty variant cannot assign a value");

        template<std::size_t Index, typename U>
        auto assign(this variant &, pak::index_t<Index>, std::initializer_list<U>) -> void = delete("An empty variant cannot assign a value");

        template<typename T, typename Other>
        auto assign(this variant &, pak::type_t<T>, Other &&) -> void = delete("An empty variant cannot assign a value");

        template<typename T, typename U>
        auto assign(this variant &, pak::type_t<T>, std::initializer_list<U>) -> void = delete("An empty variant cannot assign a value");

        /* Swap of an empty variant is a no-op. */
        constexpr auto swap(this variant &, variant &) noexcept {}

        friend constexpr auto swap(variant &, variant &) noexcept {}

        /* This will synthesize all the other comparison operators as well. */
        constexpr auto operator <=>(const variant &) const -> auto = default;
    };

}
