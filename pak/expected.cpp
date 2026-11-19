module;

#include <pak/impl/defines.hpp>

export module pak:expected;

/*
    This file provides a custom 'expected'
    implementation, one which allows an
    lvalue-reference as its value type,
    and which as well allows multiple
    error types which encode different
    error categories.
*/

import std;

import :const_error;
import :variant;

import :impl.concepts;
import :impl.meta;

namespace pak {

    namespace impl {

        template<std::meta::reflection_range R = std::initializer_list<std::meta::info>>
        requires (std::ranges::forward_range<R>)
        consteval auto contains_duplicates(R &&rng) -> bool {
            const auto begin = std::ranges::begin(rng);
            const auto end   = std::ranges::end(rng);

            if (begin == end) {
                return false;
            }

            auto it = std::ranges::next(begin);

            while (it != end) {
                if (std::ranges::contains(begin, it, *it)) {
                    return true;
                }

                ++it;
            }

            return false;
        }

        template<typename... Types>
        concept contains_duplicate_types = impl::contains_duplicates({^^Types...});

        /* NOTE: References are okay as values. */
        template<typename T>
        concept value_for_expected = std::is_void_v<T> or pak::variant_alternative<T>;

        /* NOTE: References are not okay as errors. */
        template<typename T>
        concept error_for_expected = (
            not std::is_array_v<T>

            and std::is_object_v<T>

            and std::destructible<T>
        );

        template<typename Value, typename... Errors>
        concept expectable = (
            impl::value_for_expected<Value>

            and (impl::error_for_expected<Errors> and ...)

            and not impl::contains_duplicate_types<Errors...>
        );

    }

    /* Forward declare. */
    export template<typename Value, typename... Errors>
    requires (impl::expectable<Value, Errors...>)
    struct [[nodiscard]] expected;

    namespace impl {

        consteval auto is_expected_specialization(std::meta::info type) -> bool {
            type = dealias(type);

            if (not has_template_arguments(type)) {
                return false;
            }

            return template_of(type) == ^^pak::expected;
        }

        template<typename T>
        concept expected_specialization = impl::is_expected_specialization(^^T);

        template<typename T, typename Value>
        concept value_expected = impl::expected_specialization<T> and std::same_as<typename T::value_type, Value>;

        template<typename T>
        concept void_expected = impl::expected_specialization<T> and std::is_void_v<typename T::value_type>;

        template<typename T, typename Value>
        concept movable_value_expected = impl::value_expected<T, Value> and std::movable<T>;

        template<typename T>
        concept movable_void_expected = impl::void_expected<T> and std::movable<T>;

        template<typename T>
        constexpr inline bool is_unexpected_specialization = false;

        template<typename T>
        constexpr inline bool is_unexpected_specialization<std::unexpected<T>> = true;

        template<typename To, typename From>
        concept constructible_from_any_value_category = (
            std::is_constructible_v<To, From &>

            or std::is_constructible_v<To, const From &>

            or std::is_constructible_v<To, From>

            or std::is_constructible_v<To, const From>
        );

        template<typename To, typename From>
        concept convertible_from_any_value_category = (
            impl::constructible_from_any_value_category<To, From>

            or std::convertible_to<From &, To>

            or std::convertible_to<const From &, To>

            or std::convertible_to<From, To>

            or std::convertible_to<const From, To>
        );

        template<typename Expected, typename F>
        concept expected_invocable_with_value = (
            (
                std::is_void_v<typename std::remove_cvref_t<Expected>::value_type>

                and std::invocable<F>
            )

            or (
                not std::is_void_v<typename std::remove_cvref_t<Expected>::value_type>

                and std::invocable<F, decltype(*std::declval<Expected>())>
            )
        );

        /*
            NOTE: This is a function instead of a type alias
            with an immediately-invoked lambda into a splice
            because otherwise GCC yells at us for exposing a
            TU-local entity with the lambda.
        */
        template<typename Expected, typename F>
        consteval auto expected_invoke_with_value_result() -> std::meta::info {
            if (std::is_void_v<typename std::remove_cvref_t<Expected>::value_type>) {
                return invoke_result(^^F, {});
            }

            return invoke_result(^^F, {^^decltype(*std::declval<Expected>())});
        }

        template<typename Expected, typename F>
        concept expected_can_and_then_value = (
            impl::expected_invocable_with_value<Expected, F>

            and []() {
                using NewResult = [:
                    remove_cvref(
                        impl::expected_invoke_with_value_result<
                            Expected, F
                        >()
                    )
                :];

                if (not impl::expected_specialization<NewResult>) {
                    return false;
                }

                /* The error types are the same. */
                return std::ranges::equal(
                    template_arguments_of(dealias(^^NewResult))
                        | std::views::drop(1),

                    template_arguments_of(remove_cvref(^^Expected))
                        | std::views::drop(1)
                );
            }()
        );

        template<typename Expected, typename F>
        concept expected_can_transform_value = (
            impl::expected_invocable_with_value<Expected, F>

            and []() {
                using NewValue = [:
                    impl::expected_invoke_with_value_result<
                        Expected, F
                    >()
                :];

                if (not impl::value_for_expected<NewValue>) {
                    return false;
                }

                if (not std::is_void_v<NewValue>) {
                    if (std::is_void_v<typename std::remove_cvref_t<Expected>::value_type>) {
                        if (not requires {
                            typename std::remove_cvref_t<Expected>::template rebind<NewValue>(
                                impl::in_place_invoke,
                                std::declval<F>()
                            );
                        }) {
                            return false;
                        }
                    } else {
                        if (not requires {
                            typename std::remove_cvref_t<Expected>::template rebind<NewValue>(
                                impl::in_place_invoke,
                                std::declval<F>(),
                                *std::declval<Expected>()
                            );
                        }) {
                            return false;
                        }
                    }
                }

                return true;
            }()
        );

        /* Used to signify the 'void' alternative of an 'expected'. */
        struct void_tag {};

        consteval auto adapt_value_for_expected(std::meta::info value_type) -> std::meta::info {
            if (is_void_type(value_type)) {
                return ^^impl::void_tag;
            }

            return value_type;
        }

        /*
            This concept is modeled if 'T' is
            a specialization of 'pak::expected'
            and has a "similar" value to 'Value'.

            That is, a void type is similar to
            other void types, and non-void types
            are similar to other non-void types.
        */
        template<typename T, typename Value>
        concept similar_expected = (
            impl::expected_specialization<T>

            and (std::is_void_v<Value> == std::is_void_v<typename T::value_type>)
        );

        template<typename Expected, std::meta::reflection_range R = std::initializer_list<std::meta::info>>
        consteval auto can_subsume_errors(R &&other_errors) -> bool {
            auto conversion_indices = std::vector<std::size_t>();

            for (const auto error : std::forward<R>(other_errors)) {
                if (not Expected::_errors_t::has_conversion_index(error)) {
                    return false;
                }

                const auto index = Expected::_errors_t::conversion_index_of(error);

                /*
                    If two errors would convert to
                    the same alternative, then the
                    errors cannot be subsumed.
                */
                if (std::ranges::contains(conversion_indices, index)) {
                    return false;
                }

                conversion_indices.push_back(index);
            }

            return true;
        }

        template<typename Expected, typename OtherExpected>
        concept expected_can_subsume = []() {
            using Value = Expected::value_type;

            using UnqualifiedOtherExpected = std::remove_cvref_t<OtherExpected>;

            using OtherValue = decltype(*std::declval<OtherExpected>());

            const auto other_errors = template_arguments_of(dealias(^^UnqualifiedOtherExpected))
                | std::views::drop(1)
                | std::views::transform([](std::meta::info error) {
                    return impl::copy_cvref(^^OtherExpected, error);
                });

            if (not impl::can_subsume_errors<Expected>(other_errors)) {
                return false;
            }

            if (std::is_void_v<Value>) {
                if (not std::is_void_v<OtherValue>) {
                    return false;
                }
            } else {
                if (not std::is_constructible_v<
                    typename Expected::_storage_t,

                    const std::in_place_index_t<0> &,

                    OtherValue
                >) {
                    return false;
                }

                if (
                    not std::same_as<std::remove_cv_t<Value>, bool>

                    and impl::convertible_from_any_value_category<
                        Value,
                        UnqualifiedOtherExpected
                    >
                ) {
                    return false;
                }
            }

            /*
                NOTE: GCC has a bug and can emit
                a warning for an unused structured
                binding declaration in the case
                that there are zero errors.
            */
            [[maybe_unused]]
            static constexpr auto [...Errors] = [:
                std::meta::reflect_constant_array(
                    template_arguments_of(^^Expected)
                        | std::views::drop(1)
                )
            :];

            return not (
                impl::constructible_from_any_value_category<
                    std::unexpected<typename[: Errors :]>,
                    UnqualifiedOtherExpected
                >

                or ...
            );
        }();

    }

    /*
        A tag for a constructor which subsumes
        the errors of one 'expected' to another's.
    */
    export struct subsume_error_t {};

    export constexpr inline auto subsume_error = pak::subsume_error_t{};

    /*
        NOTE: We roll the 'void' value specialization
        into the primary template, instead
        of using a partial specialization.

        This reduces code duplication *a lot*,
        and so it is a great benefit to our code.
    */
    export template<typename Value, typename... Errors>
    requires (impl::expectable<Value, Errors...>)
    struct [[nodiscard]] expected {
        using value_type = Value;

        template<impl::value_for_expected Other>
        using rebind = expected<Other, Errors...>;

        using _errors_t = pak::variant<Errors...>;

        using _storage_t = pak::variant<
            typename[: impl::adapt_value_for_expected(^^Value) :],

            Errors...
        >;

        _storage_t _storage;

        /* NOTE: Will properly forward on noexcept-ness. */
        constexpr expected() = default;

        template<typename... Args>
        requires (
            not std::is_void_v<Value>

            and std::is_constructible_v<
                _storage_t,

                const std::in_place_index_t<0> &,

                Args...
            >
        )
        constexpr explicit expected(std::in_place_t, Args &&... args)
        :
            _storage(std::in_place_index<0>, std::forward<Args>(args)...)
        {}

        template<typename U, typename... Args>
        requires (
            not std::is_void_v<Value>

            and std::is_constructible_v<
                _storage_t,

                const std::in_place_index_t<0> &,

                std::initializer_list<U>,
                Args...
            >
        )
        constexpr explicit expected(std::in_place_t, std::initializer_list<U> ilist, Args &&... args)
        :
            _storage(std::in_place_index<0>, std::move(ilist), std::forward<Args>(args)...)
        {}

        constexpr explicit expected(std::in_place_t) noexcept
            requires (std::is_void_v<Value>)
        :
            expected()
        {}

        template<typename F, typename... Args>
        requires (
            not std::is_void_v<Value>

            and std::is_constructible_v<
                _storage_t,

                const impl::in_place_invoke_t &,
                const std::in_place_index_t<0> &,

                F, Args...
            >
        )
        constexpr expected(impl::in_place_invoke_t, F &&f, Args &&... args)
        :
            _storage(
                impl::in_place_invoke,
                std::in_place_index<0>,

                std::forward<F>(f), std::forward<Args>(args)...
            )
        {}

        template<std::size_t ErrorIndex, typename... Args>
        requires (
            std::is_constructible_v<
                _storage_t,

                const std::in_place_index_t<ErrorIndex + 1> &,

                Args...
            >
        )
        constexpr explicit expected(std::unexpect_t, std::in_place_index_t<ErrorIndex>, Args &&...args)
        :
            _storage(std::in_place_index<ErrorIndex + 1>, std::forward<Args>(args)...)
        {}

        template<std::size_t ErrorIndex, typename U, typename... Args>
        requires (
            std::is_constructible_v<
                _storage_t,

                const std::in_place_index_t<ErrorIndex + 1> &,

                std::initializer_list<U>,
                Args...
            >
        )
        constexpr explicit expected(std::unexpect_t, std::in_place_index_t<ErrorIndex>, std::initializer_list<U> ilist, Args &&... args)
        :
            _storage(std::in_place_index<ErrorIndex + 1>, std::move(ilist), std::forward<Args>(args)...)
        {}

        template<typename Other = std::remove_cvref_t<Value>>
        requires (
            not std::is_void_v<Value>

            and std::is_constructible_v<_storage_t, const std::in_place_index_t<0> &, Other>

            and not impl::is_unexpected_specialization<std::remove_cvref_t<Other>>

            and not impl::unqualified_same_as<Other, std::in_place_t>

            and not impl::unqualified_same_as<Other, expected>

            and (
                not std::same_as<std::remove_cv_t<Value>, bool>

                or not impl::expected_specialization<std::remove_cvref_t<Other>>
            )
        )
        constexpr explicit(not std::convertible_to<Other, Value>) expected(Other &&other)
        :
            _storage(std::in_place_index<0>, std::forward<Other>(other))
        {}

        template<typename Other = std::remove_cvref_t<Value>>
        requires (
            not std::is_void_v<Value>

            and not impl::unqualified_same_as<Other, expected>
        )
        constexpr auto operator =(this expected &self, Other &&other) -> expected &
            requires (requires {
                self._storage.assign(pak::index<0>, std::forward<Other>(other));
            })
        {
            self._storage.assign(pak::index<0>, std::forward<Other>(other));

            return self;
        }

        template<typename Other, std::size_t ErrorIndex = _errors_t::conversion_index_of(^^const Other &)>
        constexpr explicit(false) expected(const std::unexpected<Other> &error)
        :
            _storage(std::in_place_index<ErrorIndex + 1>, error.error())
        {}

        template<typename Other, std::size_t ErrorIndex = _errors_t::conversion_index_of(^^Other)>
        constexpr explicit(false) expected(std::unexpected<Other> &&error)
        :
            _storage(std::in_place_index<ErrorIndex + 1>, std::move(error).error())
        {}

        template<typename Other, std::size_t ErrorIndex = _errors_t::conversion_index_of(^^const Other &)>
        constexpr auto operator =(this expected &self, const std::unexpected<Other> &error) -> expected &
            requires (requires {
                self._storage.assign(pak::index<ErrorIndex + 1>, error.error());
            })
        {
            self._storage.assign(pak::index<ErrorIndex + 1>, error.error());

            return self;
        }

        template<typename Other, std::size_t ErrorIndex = _errors_t::conversion_index_of(^^Other)>
        constexpr auto operator =(this expected &self, std::unexpected<Other> &&error) -> expected &
            requires (requires {
                self._storage.assign(pak::index<ErrorIndex + 1>, std::move(error).error());
            })
        {
            self._storage.assign(pak::index<ErrorIndex + 1>, std::move(error).error());

            return self;
        }

        /*
            The constructor from another 'expected'
            is the "subsuming" constructor, which
            subsumes the value and the errors of
            the source-expected to those of the
            destination-expected.

            The errors in the source-expected
            must all convert to distinct error
            alternatives in the destination-expected,
            since if the errors are oroiginally
            two different alternatives, then it's
            presumably for a reason and should
            persist into the destination-expected.

            We have the subsumption operation as
            a constructor so that when the
            destination-expected is the same type
            as the source-expected, then it will
            instead use the copy/move constructor,
            or, if the source-expected is a prvalue,
            then no move is performed at all.
        */
        template<typename OtherValue, typename... OtherErrors>
        requires (
            impl::expected_can_subsume<
                expected,

                const expected<OtherValue, OtherErrors...> &
            >

            and not std::same_as<
                expected<OtherValue, OtherErrors...>,

                expected
            >
        )
        constexpr
        explicit(
            not std::convertible_to<
                Value,
                decltype(*std::declval<const expected<OtherValue, OtherErrors...> &>())
            >
        )
        expected(const expected<OtherValue, OtherErrors...> &other)
        :
            _storage(other._storage.visit_index([&](auto index) {
                if constexpr (index == 0) {
                    return _storage_t(
                        std::in_place_index<0>,

                        other._storage.get_unchecked(index)
                    );
                } else {
                    static constexpr auto ConversionIndex = _errors_t::conversion_index_of(
                        ^^const OtherErrors...[index - 1] &
                    );

                    return _storage_t(
                        std::in_place_index<ConversionIndex + 1>,

                        other._storage.get_unchecked(index)
                    );
                }
            }))
        {}

        template<typename OtherValue, typename... OtherErrors>
        requires (
            impl::expected_can_subsume<
                expected,

                expected<OtherValue, OtherErrors...>
            >

            and not std::same_as<
                expected<OtherValue, OtherErrors...>,

                expected
            >
        )
        constexpr
        explicit(
            not std::convertible_to<
                Value,
                decltype(*std::declval<expected<OtherValue, OtherErrors...>>())
            >
        )
        expected(expected<OtherValue, OtherErrors...> &&other)
        :
            _storage(other._storage.visit_index([&](auto index) {
                if constexpr (index == 0) {
                    return _storage_t(
                        std::in_place_index<0>,

                        std::move(other)._storage.get_unchecked(index)
                    );
                } else {
                    static constexpr auto ConversionIndex = _errors_t::conversion_index_of(
                        ^^OtherErrors...[index - 1] &&
                    );

                    return _storage_t(
                        std::in_place_index<ConversionIndex + 1>,

                        std::move(other)._storage.get_unchecked(index)
                    );
                }
            }))
        {}

        /*
            This is the same as the normal subsuming
            constructor, except that it will not
            subsume the value, only the errors.

            Accordingly, it has a precondition that
            the source-expected holds an error.

            NOTE: We only accept an rvalue source-expected,
            since I only anticipate this being useful
            when the source-expected is no longer useful.

            The normal subsuming constructor would
            do this as well, except that it's intended
            for it to have the same API as the special
            member constructors, so it seems sensible for
            it to accept an lvalue source-expected too.
        */
        template<typename OtherValue, typename... OtherErrors>
        requires (impl::can_subsume_errors<expected>({^^OtherErrors...}))
        constexpr expected(pak::subsume_error_t, expected<OtherValue, OtherErrors...> &&other)
            PAK_PRE(other.has_error())
        :
            _storage(other._storage.visit_index([&](auto index) -> _storage_t {
                if constexpr (index == 0) {
                    std::unreachable();
                } else {
                    static constexpr auto ConversionIndex = _errors_t::conversion_index_of(
                        ^^OtherErrors...[index - 1] &&
                    );

                    return _storage_t(
                        std::in_place_index<ConversionIndex + 1>,

                        std::move(other)._storage.get_unchecked(index)
                    );
                }
            }))
        {}

        constexpr auto has_value(this const expected &self) noexcept -> bool {
            return self._storage.index() == 0;
        }

        constexpr explicit operator bool(this const expected &self) noexcept {
            return self.has_value();
        }

        constexpr auto has_error(this const expected &self) noexcept -> bool {
            return not self.has_value();
        }

        constexpr auto operator *(this expected &self) noexcept -> auto &&
            requires (not std::is_void_v<Value>)
            PAK_PRE(self.has_value())
        {
            return self._storage.get_unchecked(pak::index<0>);
        }

        constexpr auto operator *(this const expected &self) noexcept -> auto &&
            requires (not std::is_void_v<Value>)
            PAK_PRE(self.has_value())
        {
            return self._storage.get_unchecked(pak::index<0>);
        }

        constexpr auto operator *(this expected &&self) noexcept -> auto &&
            requires (not std::is_void_v<Value>)
            PAK_PRE(self.has_value())
        {
            return std::move(self._storage).get_unchecked(pak::index<0>);
        }

        constexpr auto operator *(this const expected &&self) noexcept -> auto &&
            requires (not std::is_void_v<Value>)
            PAK_PRE(self.has_value())
        {
            return std::move(self._storage).get_unchecked(pak::index<0>);
        }

        constexpr auto operator *(this const expected &self) noexcept -> void
            requires (std::is_void_v<Value>)
            PAK_PRE(self.has_value())
        {
            if (self.has_error()) {
                std::unreachable();
            }
        }

        constexpr auto operator ->(this expected &self) noexcept -> auto
            requires (not std::is_void_v<Value>)
            PAK_PRE(self.has_value())
        {
            return std::addressof(*self);
        }

        constexpr auto operator ->(this const expected &self) noexcept -> auto
            requires (not std::is_void_v<Value>)
            PAK_PRE(self.has_value())
        {
            return std::addressof(*self);
        }

        constexpr auto value_unchecked(this expected &self) noexcept -> auto &&
            requires (not std::is_void_v<Value>)
            PAK_PRE(self.has_value())
        {
            return *self;
        }

        constexpr auto value_unchecked(this const expected &self) noexcept -> auto &&
            requires (not std::is_void_v<Value>)
            PAK_PRE(self.has_value())
        {
            return *self;
        }

        constexpr auto value_unchecked(this expected &&self) noexcept -> auto &&
            requires (not std::is_void_v<Value>)
            PAK_PRE(self.has_value())
        {
            return *std::move(self);
        }

        constexpr auto value_unchecked(this const expected &&self) noexcept -> auto &&
            requires (not std::is_void_v<Value>)
            PAK_PRE(self.has_value())
        {
            return *std::move(self);
        }

        constexpr auto value_unchecked(this const expected &self) noexcept -> void
            requires (std::is_void_v<Value>)
            PAK_PRE(self.has_value())
        {
            return *self;
        }

        constexpr auto error_unchecked(this expected &self) noexcept -> auto
            PAK_PRE(self.has_error())
        {
            return self._storage.visit_index([&](auto index) -> pak::variant<Errors &...> {
                if constexpr (index == 0) {
                    std::unreachable();
                } else {
                    return pak::variant<Errors &...>(
                        std::in_place_index<index - 1>,

                        self._storage.get_unchecked(index)
                    );
                }
            });
        }

        constexpr auto error_unchecked(this const expected &self) noexcept -> auto
            PAK_PRE(self.has_error())
        {
            return self._storage.visit_index([&](auto index) -> pak::variant<const Errors &...> {
                if constexpr (index == 0) {
                    std::unreachable();
                } else {
                    return pak::variant<const Errors &...>(
                        std::in_place_index<index - 1>,

                        self._storage.get_unchecked(index)
                    );
                }
            });
        }

        constexpr auto error_unchecked(this expected &&self) noexcept -> auto
            requires (std::is_constructible_v<Errors, Errors> and ...)
            PAK_PRE(self.has_error())
        {
            return self._storage.visit_index([&](auto index) -> pak::variant<Errors...> {
                if constexpr (index == 0) {
                    std::unreachable();
                } else {
                    return pak::variant<Errors...>(
                        std::in_place_index<index - 1>,

                        std::move(self._storage).get_unchecked(index)
                    );
                }
            });
        }

        constexpr auto error_unchecked(this const expected &&self) noexcept -> auto
            requires (std::is_constructible_v<Errors, const Errors> and ...)
            PAK_PRE(self.has_error())
        {
            return self._storage.visit_index([&](auto index) -> pak::variant<Errors...> {
                if constexpr (index == 0) {
                    std::unreachable();
                } else {
                    return pak::variant<Errors...>(
                        std::in_place_index<index - 1>,

                        std::move(self._storage).get_unchecked(index)
                    );
                }
            });
        }

        template<std::convertible_to<std::remove_cvref_t<Value>> Other = std::remove_cvref_t<Value>>
        requires (not std::is_void_v<Value>)
        constexpr auto value_or(this const expected &self, Other &&other) -> std::remove_cvref_t<Value>
            requires (
                std::is_constructible_v<std::remove_cvref_t<Value>, decltype(*self)>
            )
        {
            if (self.has_value()) {
                return *self;
            }

            return std::forward<Other>(other);
        }

        template<std::convertible_to<std::remove_cvref_t<Value>> Other = std::remove_cvref_t<Value>>
        requires (not std::is_void_v<Value>)
        constexpr auto value_or(this expected &&self, Other &&other) -> std::remove_cvref_t<Value>
            requires (
                std::is_constructible_v<std::remove_cvref_t<Value>, decltype(*std::move(self))>
            )
        {
            if (self.has_value()) {
                return *std::move(self);
            }

            return std::forward<Other>(other);
        }

        template<typename Other, std::size_t ErrorIndex = _errors_t::conversion_index_of(^^Other)>
        constexpr auto error_or(this const expected &self, Other &&other) -> pak::variant<Errors...>
            requires (std::is_constructible_v<Errors, const Errors &> and ...)
        {
            return self._storage.visit_index([&](auto index) {
                if constexpr (index == 0) {
                    return pak::variant<Errors...>(
                        std::in_place_index<ErrorIndex>,

                        std::forward<Other>(other)
                    );
                } else {
                    return pak::variant<Errors...>(
                        std::in_place_index<index - 1>,

                        self._storage.get_unchecked(index)
                    );
                }
            });
        }

        template<typename Other, std::size_t ErrorIndex = _errors_t::conversion_index_of(^^Other)>
        constexpr auto error_or(this expected &&self, Other &&other) -> pak::variant<Errors...>
            requires (std::is_constructible_v<Errors, Errors> and ...)
        {
            return self._storage.visit_index([&](auto index) {
                if constexpr (index == 0) {
                    return pak::variant<Errors...>(
                        std::in_place_index<ErrorIndex>,

                        std::forward<Other>(other)
                    );
                } else {
                    return pak::variant<Errors...>(
                        std::in_place_index<index - 1>,

                        std::move(self._storage).get_unchecked(index)
                    );
                }
            });
        }

        template<typename... Args>
        requires (not std::is_void_v<Value>)
        constexpr auto emplace(this expected &self, Args &&... args) -> std::add_lvalue_reference_t<Value>
            requires (requires {
                self._storage.emplace(pak::index<0>, std::forward<Args>(args)...);
            })
        {
            return self._storage.emplace(pak::index<0>, std::forward<Args>(args)...);
        }

        template<typename U, typename... Args>
        requires (not std::is_void_v<Value>)
        constexpr auto emplace(this expected &self, std::initializer_list<U> ilist, Args &&... args) -> std::add_lvalue_reference_t<Value>
            requires (requires {
                self._storage.emplace(pak::index<0>, std::move(ilist), std::forward<Args>(args)...);
            })
        {
            return self._storage.emplace(pak::index<0>, std::move(ilist), std::forward<Args>(args)...);
        }

        constexpr auto emplace(this expected &self) noexcept -> void
            requires (std::is_void_v<Value>)
        {
            self._storage.emplace(pak::index<0>);
        }

        constexpr auto swap(this expected &self, expected &other)
            noexcept(noexcept(self._storage.swap(other._storage)))
        -> void
            requires (requires {
                self._storage.swap(other._storage);
            })
        {
            self._storage.swap(other._storage);
        }

        friend constexpr auto swap(expected &lhs, expected &rhs)
            noexcept(noexcept(lhs.swap(rhs)))
        -> void
            requires (requires {
                lhs.swap(rhs);
            })
        {
            lhs.swap(rhs);
        }

        template<typename Self, typename F>
        static constexpr auto _and_then_impl(Self &&self, F &&f) -> auto {
            using NewResult = [:
                remove_cvref(
                    impl::expected_invoke_with_value_result<
                        Self, F
                    >()
                )
            :];

            return self._storage.visit_index([&](auto index) {
                if constexpr (index == 0) {
                    if constexpr (std::is_void_v<Value>) {
                        return std::invoke(std::forward<F>(f));
                    } else {
                        return std::invoke(
                            std::forward<F>(f),
                            *std::forward<Self>(self)
                        );
                    }
                } else {
                    return NewResult(
                        std::unexpect,
                        std::in_place_index<index - 1>,

                        std::forward<Self>(self)._storage.get_unchecked(index)
                    );
                }
            });
        }

        template<typename F>
        requires (
            impl::expected_can_and_then_value<expected &, F>

            and (
                std::is_constructible_v<Errors, Errors &>

                and ...
            )
        )
        constexpr auto and_then(this expected &self, F &&f) -> auto {
            return _and_then_impl(self, std::forward<F>(f));
        }

        template<typename F>
        requires (
            impl::expected_can_and_then_value<const expected &, F>

            and (
                std::is_constructible_v<Errors, const Errors &>

                and ...
            )
        )
        constexpr auto and_then(this const expected &self, F &&f) -> auto {
            return _and_then_impl(self, std::forward<F>(f));
        }

        template<typename F>
        requires (
            impl::expected_can_and_then_value<expected &&, F>

            and (
                std::is_constructible_v<Errors, Errors &&>

                and ...
            )
        )
        constexpr auto and_then(this expected &&self, F &&f) -> auto {
            return _and_then_impl(std::move(self), std::forward<F>(f));
        }

        template<typename F>
        requires (
            impl::expected_can_and_then_value<const expected &&, F>

            and (
                std::is_constructible_v<Errors, const Errors &&>

                and ...
            )
        )
        constexpr auto and_then(this const expected &&self, F &&f) -> auto {
            return _and_then_impl(std::move(self), std::forward<F>(f));
        }

        template<typename Self, typename F>
        static constexpr auto _or_else_impl(Self &&self, F &&f) -> auto {
            using NewResult = std::remove_cvref_t<
                std::invoke_result_t<
                    F, decltype(
                        std::forward<Self>(self)._storage.get_unchecked(pak::index<1>)
                    )
                >
            >;

            return self._storage.visit_index([&](auto index) {
                if constexpr (index == 0) {
                    if constexpr (std::is_void_v<Value>) {
                        return NewResult();
                    } else {
                        return NewResult(
                            std::in_place,

                            *std::forward<Self>(self)
                        );
                    }

                } else {
                    return std::invoke(
                        std::forward<F>(f),
                        std::forward<Self>(self)._storage.get_unchecked(index)
                    );
                }
            });
        }

        template<typename F>
        requires (
            sizeof...(Errors) > 0

            and (
                std::invocable<F, Errors &>

                and ...
            )
        )
        constexpr auto or_else(this expected &self, F &&f) -> impl::similar_expected<Value> auto
            requires (
                std::is_void_v<Value>

                or std::is_constructible_v<
                    Value, decltype(*self)
                >
            )
        {
            return _or_else_impl(self, std::forward<F>(f));
        }

        template<typename F>
        requires (
            sizeof...(Errors) > 0

            and (
                std::invocable<F, const Errors &>

                and ...
            )
        )
        constexpr auto or_else(this const expected &self, F &&f) -> impl::similar_expected<Value> auto
            requires (
                std::is_void_v<Value>

                or std::is_constructible_v<
                    Value, decltype(*self)
                >
            )
        {
            return _or_else_impl(self, std::forward<F>(f));
        }

        template<typename F>
        requires (
            sizeof...(Errors) > 0

            and (
                std::invocable<F, Errors &&>

                and ...
            )
        )
        constexpr auto or_else(this expected &&self, F &&f) -> impl::similar_expected<Value> auto
            requires (
                std::is_void_v<Value>

                or std::is_constructible_v<
                    Value, decltype(*std::move(self))
                >
            )
        {
            return _or_else_impl(std::move(self), std::forward<F>(f));
        }

        template<typename F>
        requires (
            sizeof...(Errors) > 0

            and (
                std::invocable<F, const Errors &&>

                and ...
            )
        )
        constexpr auto or_else(this const expected &&self, F &&f) -> impl::similar_expected<Value> auto
            requires (
                std::is_void_v<Value>

                or std::is_constructible_v<
                    Value, decltype(*std::move(self))
                >
            )
        {
            return _or_else_impl(std::move(self), std::forward<F>(f));
        }

        template<typename Self, typename F>
        static constexpr auto _transform_impl(Self &&self, F &&f) -> auto {
            using NewValue = [:
                impl::expected_invoke_with_value_result<
                    Self, F
                >()
            :];

            return self._storage.visit_index([&](auto index) {
                if constexpr (index == 0) {
                    if constexpr (std::is_void_v<Value>) {
                        if constexpr (std::is_void_v<NewValue>) {
                            std::invoke(std::forward<F>(f));

                            return expected<NewValue, Errors...>();
                        } else {
                            return expected<NewValue, Errors...>(
                                impl::in_place_invoke,

                                std::forward<F>(f)
                            );
                        }
                    } else {
                        if constexpr (std::is_void_v<NewValue>) {
                            std::invoke(
                                std::forward<F>(f),
                                *std::forward<Self>(self)
                            );

                            return expected<NewValue, Errors...>();
                        } else {
                            return expected<NewValue, Errors...>(
                                impl::in_place_invoke,

                                std::forward<F>(f),
                                *std::forward<Self>(self)
                            );
                        }
                    }
                } else {
                    return expected<NewValue, Errors...>(
                        std::unexpect,
                        std::in_place_index<index - 1>,

                        std::forward<Self>(self)._storage.get_unchecked(index)
                    );
                }
            });
        }

        template<typename F>
        requires (
            impl::expected_can_transform_value<expected &, F>

            and (
                std::is_constructible_v<Errors, Errors &>

                and ...
            )
        )
        constexpr auto transform(this expected &self, F &&f) -> auto {
            return _transform_impl(self, std::forward<F>(f));
        }

        template<typename F>
        requires (
            impl::expected_can_transform_value<const expected &, F>

            and (
                std::is_constructible_v<Errors, const Errors &>

                and ...
            )
        )
        constexpr auto transform(this const expected &self, F &&f) -> auto {
            return _transform_impl(self, std::forward<F>(f));
        }

        template<typename F>
        requires (
            impl::expected_can_transform_value<expected &&, F>

            and (
                std::is_constructible_v<Errors, Errors &&>

                and ...
            )
        )
        constexpr auto transform(this expected &&self, F &&f) -> auto {
            return _transform_impl(std::move(self), std::forward<F>(f));
        }

        template<typename F>
        requires (
            impl::expected_can_transform_value<const expected &&, F>

            and (
                std::is_constructible_v<Errors, const Errors &&>

                and ...
            )
        )
        constexpr auto transform(this const expected &&self, F &&f) -> auto {
            return _transform_impl(std::move(self), std::forward<F>(f));
        }

        /*
            NOTE: I don't think a 'transform_error' makes
            overmuch sense for a multi-error expected, since
            it's not clear what the transforming function
            should return.

            It could return the new error outright, but then
            what should the resulting 'expected' type be? It
            could keep the same number of errors, but then
            one needs to take care to not return the same
            error type for two different source-error types.

            It could instead return a variant representing
            the new error, but that feels clunky and not
            very intuitive, defeating the point of the interface.

            And I'm not sure how useful in truth it would
            be anyways, so we decline to provide it at all.
        */

        template<typename OtherValue, typename... OtherErrors>
        requires (
            not std::is_void_v<Value>

            and sizeof...(Errors) == sizeof...(OtherErrors)

            and not std::is_void_v<OtherValue>

            and impl::compares_equal<Value, OtherValue>

            and (
                impl::compares_equal<Errors, OtherErrors>

                and ...
            )
        )
        friend constexpr auto operator ==(const expected &lhs, const expected<OtherValue, OtherErrors...> &rhs) -> bool {
            if (lhs._storage.index() != rhs._storage.index()) {
                return false;
            }

            return lhs._storage.visit_index([&](auto index) {
                return std::as_const(lhs._storage.get_unchecked(index)) == std::as_const(rhs._storage.get_unchecked(index));
            });
        }

        template<typename OtherValue, typename... OtherErrors>
        requires (
            std::is_void_v<Value>

            and sizeof...(Errors) == sizeof...(OtherErrors)

            and std::is_void_v<OtherValue>

            and (
                impl::compares_equal<Errors, OtherErrors>

                and ...
            )
        )
        friend constexpr auto operator ==(const expected &lhs, const expected<OtherValue, OtherErrors...> &rhs) -> bool {
            if (lhs._storage.index() != rhs._storage.index()) {
                return false;
            }

            return lhs._storage.visit_index([&](auto index) {
                if constexpr (index == 0) {
                    return true;
                } else {
                    return std::as_const(lhs._storage.get_unchecked(index)) == std::as_const(rhs._storage.get_unchecked(index));
                }
            });
        }

        template<typename OtherValue>
        requires (
            not std::is_void_v<Value>

            and not impl::expected_specialization<OtherValue>

            and impl::compares_equal<Value, OtherValue>
        )
        friend constexpr auto operator ==(const expected &lhs, const OtherValue &other) -> bool {
            if (lhs.has_error()) {
                return false;
            }

            return std::as_const(*lhs) == other;
        }

        /*
            NOTE: Unfortunaately, I don't think that
            testing equality between our 'expected'
            and 'std::unexpected' makes sense, since
            it's not clear which error it should
            actually be compared against.
        */
    };

    export struct expected_rebinder {
        std::meta::info              _value_type;
        std::vector<std::meta::info> _error_types;

        consteval explicit expected_rebinder(std::meta::info expected_type) {
            expected_type = dealias(expected_type);

            if (not impl::is_expected_specialization(expected_type)) {
                pak::const_error(
                    "Provided type is not a specialization of 'pak::expected'",

                    {expected_type}
                );
            }

            /* NOTE: These will all already be dealiased. */
            this->_error_types = template_arguments_of(expected_type);

            /* Pull out the value type from the template arguments. */
            this->_value_type = this->_error_types.front();
            this->_error_types.erase(this->_error_types.begin());
        }

        consteval auto with_value(this expected_rebinder &&self, std::meta::info value_type) -> expected_rebinder && {
            if (not impl::satisfies(^^impl::value_for_expected, {value_type})) {
                pak::const_error(
                    "Provided type cannot be a value for 'pak::expected'",

                    {value_type}
                );
            }

            /* We always hold dealiased types. */
            self._value_type = dealias(value_type);

            return std::move(self);
        }

        template<std::meta::reflection_range R = std::initializer_list<std::meta::info>>
        consteval auto with_added_errors(this expected_rebinder &&self, R &&errors) -> expected_rebinder && {
            for (auto error_type : std::forward<R>(errors)) {
                if (not impl::satisfies(^^impl::error_for_expected, {error_type})) {
                    pak::const_error(
                        "Provided type cannot be an error for 'pak::expected'",

                        {error_type}
                    );
                }

                /* We always hold dealiased types. */
                error_type = dealias(error_type);

                if (not std::ranges::contains(self._error_types, error_type)) {
                    self._error_types.push_back(error_type);
                }
            }

            return std::move(self);
        }

        template<std::meta::reflection_range R = std::initializer_list<std::meta::info>>
        consteval auto with_added_errors_if(this expected_rebinder &&self, const bool condition, R &&errors) -> expected_rebinder && {
            if (condition) {
                return std::move(self)
                    .with_added_errors(std::forward<R>(errors));
            }

            return std::move(self);
        }

        template<std::meta::reflection_range R = std::initializer_list<std::meta::info>>
        consteval auto with_added_errors_from(this expected_rebinder &&self, R &&expected_types) -> expected_rebinder && {
            for (auto type : std::forward<R>(expected_types)) {
                type = dealias(type);

                if (not impl::is_expected_specialization(type)) {
                    pak::const_error(
                        "Provided type is not a specialization of 'pak::expected'",

                        {type}
                    );
                }

                for (auto error_type : template_arguments_of(type) | std::views::drop(1)) {
                    error_type = dealias(error_type);

                    if (not std::ranges::contains(self._error_types, error_type)) {
                        self._error_types.push_back(error_type);
                    }
                }
            }

            return std::move(self);
        }

        consteval auto with_added_errors_from(this expected_rebinder &&self, const std::meta::info expected_type) -> expected_rebinder && {
            return std::move(self).with_added_errors_from({expected_type});
        }

        template<std::meta::reflection_range R = std::initializer_list<std::meta::info>>
        consteval auto with_added_errors_in(this expected_rebinder &&self, R &&scopes) -> expected_rebinder && {
            return std::move(self)
                .with_added_errors(
                    scopes
                        | std::views::transform([](auto scope) {
                            if (not is_namespace(scope) and not is_class_type(scope) and not is_union_type(scope)) {
                                pak::const_error(
                                    "Provided reflection is not a scope",

                                    {scope}
                                );
                            }

                            return members_of(scope, std::meta::access_context::unprivileged());
                        })
                        | std::views::join
                        | std::views::filter([](auto entity) {
                            return is_type(entity) and impl::satisfies(^^impl::error_for_expected, {entity});
                        })
                );
        }

        consteval auto with_added_errors_in(this expected_rebinder &&self, const std::meta::info scope) -> expected_rebinder && {
            return std::move(self).with_added_errors_in({scope});
        }

        template<std::predicate<const std::meta::info &> Predicate>
        requires (std::movable<Predicate>)
        consteval auto without_errors(this expected_rebinder &&self, Predicate predicate) -> expected_rebinder && {
            std::erase_if(self._error_types, std::move(predicate));

            return std::move(self);
        }

        consteval auto build(this expected_rebinder &&self) -> std::meta::info {
            /* We reuse our already-held vector to hold the template arguments. */
            self._error_types.insert(self._error_types.begin(), self._value_type);

            return substitute(^^pak::expected, std::move(self._error_types));
        }
    };

}
