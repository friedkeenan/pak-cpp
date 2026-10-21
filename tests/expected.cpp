import pak.test;

[[=pak::test]]
constexpr auto test_default_constructor() -> void {
    const pak::expected<int, char> result;

    pak::expect(result.has_value());
    pak::expect(*result == 0);

    static_assert(not std::is_default_constructible_v<pak::expected<int &, char>>);
}

[[=pak::test]]
constexpr auto test_default_constructor_void() -> void {
    const pak::expected<void, char> result;

    pak::expect(result.has_value());
}

[[=pak::test]]
constexpr auto test_in_place_constructor() -> void {
    const auto result = pak::expected<char, int>(std::in_place, 'a');

    pak::expect(result.has_value());
    pak::expect(*result == 'a');
}

[[=pak::test]]
constexpr auto test_in_place_constructor_void() -> void {
    const auto result = pak::expected<void, char>(std::in_place);

    pak::expect(result.has_value());
}

struct initializer_list_constructor {
    std::vector<int> list;
    int tail;
};

[[=pak::test]]
constexpr auto test_in_place_constructor_initializer_list() -> void {
    const auto result = pak::expected<initializer_list_constructor, int>(
        std::in_place, {1, 2, 3}, 4
    );

    pak::expect(result.has_value());

    const auto value = *result;

    pak::expect(value.list.size() == 3);

    pak::expect(value.list[0] == 1);
    pak::expect(value.list[1] == 2);
    pak::expect(value.list[2] == 3);

    pak::expect(value.tail == 4);
}

[[=pak::test]]
constexpr auto test_unexpect_constructor() -> void {
    const auto result_1 = pak::expected<int, char, int>(
        std::unexpect, std::in_place_index<1>, 42
    );

    pak::expect(result_1.has_error());
    pak::expect(result_1.error_unchecked().try_get(pak::index<1>) == 42);

    const auto result_2 = pak::expected<int, char, int>(
        std::unexpect, std::in_place_index<0>, 'a'
    );

    pak::expect(result_2.has_error());
    pak::expect(result_2.error_unchecked().try_get(pak::index<0>) == 'a');

    static_assert(not std::constructible_from<pak::expected<int>, std::unexpect_t>);
}

[[=pak::test]]
constexpr auto test_unexpect_constructor_initializer_list() -> void {
    const auto result = pak::expected<int, initializer_list_constructor>(
        std::unexpect, std::in_place_index<0>, {1, 2, 3}, 4
    );

    pak::expect(result.has_error());

    const auto error = result.error_unchecked().try_get(pak::index<0>);

    pak::expect(error.has_value());

    pak::expect(error->list.size() == 3);

    pak::expect(error->list[0] == 1);
    pak::expect(error->list[1] == 2);
    pak::expect(error->list[2] == 3);

    pak::expect(error->tail == 4);
}

[[=pak::test]]
constexpr auto test_unexpect_constructor_void() -> void {
    const auto result_1 = pak::expected<void, char, int>(
        std::unexpect, std::in_place_index<1>, 42
    );

    pak::expect(result_1.has_error());
    pak::expect(result_1.error_unchecked().try_get(pak::index<1>) == 42);

    const auto result_2 = pak::expected<void, char, int>(
        std::unexpect, std::in_place_index<0>, 'a'
    );

    pak::expect(result_2.has_error());
    pak::expect(result_2.error_unchecked().try_get(pak::index<0>) == 'a');

    static_assert(not std::constructible_from<pak::expected<void>, std::unexpect_t>);
}

[[=pak::test]]
constexpr auto test_unexpect_constructor_initializer_list_void() -> void {
    const auto result = pak::expected<int, initializer_list_constructor>(
        std::unexpect, std::in_place_index<0>, {1, 2, 3}, 4
    );

    pak::expect(result.has_error());

    const auto error = result.error_unchecked().try_get(pak::index<0>);

    pak::expect(error.has_value());

    pak::expect(error->list.size() == 3);

    pak::expect(error->list[0] == 1);
    pak::expect(error->list[1] == 2);
    pak::expect(error->list[2] == 3);

    pak::expect(error->tail == 4);
}

struct dummy_t {
    int value;

    /* Implicit constructor only when directly from an 'int'. */
    template<std::convertible_to<int> Other>
    constexpr explicit(not std::same_as<std::remove_cvref_t<Other>, int>) dummy_t(Other &&other)
    :
        value(std::forward<Other>(other))
    {}

    friend constexpr auto operator ==(const dummy_t lhs, const int rhs) -> bool {
        return lhs.value == rhs;
    }

    friend constexpr auto operator <=>(const dummy_t lhs, const int rhs) -> auto {
        return lhs.value <=> rhs;
    }
};

[[=pak::test]]
constexpr auto test_converting_constructor() -> void {
    const pak::expected<dummy_t, char> result_1 = 42;

    pak::expect(result_1.has_value());
    pak::expect(*result_1 == 42);

    const auto result_2 = pak::expected<dummy_t, char>('a');

    pak::expect(result_2.has_value());
    pak::expect(*result_2 == int{'a'});
}

[[=pak::test]]
constexpr auto test_converting_assignment() -> void {
    pak::expected<int, char> result_1 = 42;

    result_1 = 666;

    pak::expect(result_1.has_value());
    pak::expect(*result_1 == 666);

    result_1 = char{'a'};

    pak::expect(result_1.has_value());
    pak::expect(*result_1 == int{'a'});

    pak::expected<int, char> result_2 = std::unexpected('a');

    result_2 = 42;

    pak::expect(result_2.has_value());
    pak::expect(*result_2 == 42);
}

[[=pak::test]]
constexpr auto test_error_converting_constructor() -> void {
    const pak::expected<dummy_t, char, int> result_1 = std::unexpected('a');

    pak::expect(result_1.has_error());
    pak::expect(result_1.error_unchecked().try_get(pak::index<0>) == 'a');

    const pak::expected<dummy_t, char, int> result_2 = std::unexpected(42);

    pak::expect(result_2.has_error());
    pak::expect(result_2.error_unchecked().try_get(pak::index<1>) == 42);

    /*
        A short is convertible to both 'char' and 'int',
        but here it should defer to the 'int' error because
        the conversion to 'char' would be narrowing.
    */
    const pak::expected<dummy_t, char, int> result_3 = std::unexpected(short{666});

    pak::expect(result_3.has_error());
    pak::expect(result_3.error_unchecked().try_get(pak::index<1>) == 666);

    static_assert(not std::constructible_from<pak::expected<dummy_t>, std::unexpected<char>>);
}

[[=pak::test]]
constexpr auto test_error_converting_assignment() -> void {
    pak::expected<int, char, int> result = 42;

    result = std::unexpected('a');

    pak::expect(result.has_error());
    pak::expect(result.error_unchecked().try_get(pak::index<0>) == 'a');

    result = std::unexpected(666);

    pak::expect(result.has_error());
    pak::expect(result.error_unchecked().try_get(pak::index<1>) == 666);

    static_assert(not std::assignable_from<pak::expected<int> &, std::unexpected<char>>);
}

[[=pak::test]]
constexpr auto test_error_converting_constructor_void() -> void {
    const pak::expected<void, char, int> result_1 = std::unexpected('a');

    pak::expect(result_1.has_error());
    pak::expect(result_1.error_unchecked().try_get(pak::index<0>) == 'a');

    const pak::expected<void, char, int> result_2 = std::unexpected(42);

    pak::expect(result_2.has_error());
    pak::expect(result_2.error_unchecked().try_get(pak::index<1>) == 42);

    /*
        A short is convertible to both 'char' and 'int',
        but here it should defer to the 'int' error because
        the conversion to 'char' would be narrowing.
    */
    const pak::expected<void, char, int> result_3 = std::unexpected(short{666});

    pak::expect(result_3.has_error());
    pak::expect(result_3.error_unchecked().try_get(pak::index<1>) == 666);

    static_assert(not std::constructible_from<pak::expected<void>, std::unexpected<char>>);
}

[[=pak::test]]
constexpr auto test_error_converting_assignment_void() -> void {
    pak::expected<void, char, int> result;

    result = std::unexpected('a');

    pak::expect(result.has_error());
    pak::expect(result.error_unchecked().try_get(pak::index<0>) == 'a');

    result = std::unexpected(666);

    pak::expect(result.has_error());
    pak::expect(result.error_unchecked().try_get(pak::index<1>) == 666);

    static_assert(not std::assignable_from<pak::expected<void> &, std::unexpected<char>>);
}

[[=pak::test]]
constexpr auto test_bool_conversion() -> void {
    const pak::expected<dummy_t, char, int> result_1 = 42;

    pak::expect(static_cast<bool>(result_1));

    const pak::expected<dummy_t, char, int> result_2 = std::unexpected('a');

    pak::expect(not result_2);
}

[[=pak::test]]
constexpr auto test_bool_conversion_void() -> void {
    const pak::expected<void, char, int> result_1;

    pak::expect(static_cast<bool>(result_1));

    const pak::expected<void, char, int> result_2 = std::unexpected('a');

    pak::expect(not result_2);
}

[[=pak::test]]
constexpr auto test_dereference() -> void {
    pak::expected<dummy_t, char, int> result = 42;

    static_assert(std::same_as<
        decltype(*result),

        dummy_t &
    >);

    static_assert(std::same_as<
        decltype(*std::as_const(result)),

        const dummy_t &
    >);

    static_assert(std::same_as<
        decltype(*std::move(result)),

        dummy_t &&
    >);

    static_assert(std::same_as<
        decltype(*std::move(std::as_const(result))),

        const dummy_t &&
    >);

    static_assert(std::same_as<
        decltype((result->value)),

        int &
    >);

    static_assert(std::same_as<
        decltype((std::as_const(result)->value)),

        const int &
    >);

    pak::expect(*result == 42);
    pak::expect(*std::as_const(result) == 42);
    pak::expect(*std::move(result) == 42);
    pak::expect(*std::move(std::as_const(result)) == 42);

    pak::expect(result->value == 42);
    pak::expect(std::as_const(result)->value == 42);

    dummy_t value = 666;

    pak::expected<dummy_t &, char, int> result_ref = value;

    static_assert(std::same_as<
        decltype(*result_ref),

        dummy_t &
    >);

    static_assert(std::same_as<
        decltype(*std::as_const(result_ref)),

        dummy_t &
    >);

    static_assert(std::same_as<
        decltype(*std::move(result_ref)),

        dummy_t &
    >);

    static_assert(std::same_as<
        decltype(*std::move(std::as_const(result_ref))),

        dummy_t &
    >);

    static_assert(std::same_as<
        decltype((result_ref->value)),

        int &
    >);

    static_assert(std::same_as<
        decltype((std::as_const(result_ref)->value)),

        int &
    >);

    pak::expect(std::addressof(*result_ref) == &value);
    pak::expect(std::addressof(*std::as_const(result_ref)) == &value);
    pak::expect(std::addressof(*std::move(result_ref)) == &value);
    pak::expect(std::addressof(*std::move(std::as_const(result_ref))) == &value);

    pak::expect(&result_ref->value == &value.value);
    pak::expect(&std::as_const(result_ref)->value == &value.value);
}

[[=pak::test]]
constexpr auto test_dereference_void() -> void {
    pak::expected<void, char, int> result;

    static_assert(std::same_as<
        decltype(*result),

        void
    >);

    static_assert(std::same_as<
        decltype(*std::as_const(result)),

        void
    >);

    static_assert(std::same_as<
        decltype(*std::move(result)),

        void
    >);

    static_assert(std::same_as<
        decltype(*std::move(std::as_const(result))),

        void
    >);

    *result;
}

[[=pak::test]]
constexpr auto test_value_unchecked() -> void {
    pak::expected<dummy_t, char, int> result = 42;

    static_assert(std::same_as<
        decltype(result.value_unchecked()),

        dummy_t &
    >);

    static_assert(std::same_as<
        decltype(std::as_const(result).value_unchecked()),

        const dummy_t &
    >);

    static_assert(std::same_as<
        decltype(std::move(result).value_unchecked()),

        dummy_t &&
    >);

    static_assert(std::same_as<
        decltype(std::move(std::as_const(result)).value_unchecked()),

        const dummy_t &&
    >);

    pak::expect(result.value_unchecked() == 42);
    pak::expect(std::as_const(result).value_unchecked() == 42);
    pak::expect(std::move(result).value_unchecked() == 42);
    pak::expect(std::move(std::as_const(result)).value_unchecked() == 42);

    dummy_t value = 666;

    pak::expected<dummy_t &, char, int> result_ref = value;

    static_assert(std::same_as<
        decltype(result_ref.value_unchecked()),

        dummy_t &
    >);

    static_assert(std::same_as<
        decltype(std::as_const(result_ref).value_unchecked()),

        dummy_t &
    >);

    static_assert(std::same_as<
        decltype(std::move(result_ref).value_unchecked()),

        dummy_t &
    >);

    static_assert(std::same_as<
        decltype(std::move(std::as_const(result_ref)).value_unchecked()),

        dummy_t &
    >);

    pak::expect(&result_ref.value_unchecked() == &value);
    pak::expect(&std::as_const(result_ref).value_unchecked() == &value);
    pak::expect(&std::move(result_ref).value_unchecked() == &value);
    pak::expect(&std::move(std::as_const(result_ref)).value_unchecked() == &value);
}

[[=pak::test]]
constexpr auto test_value_unchecked_void() -> void {
    pak::expected<void, char, int> result;

    static_assert(std::same_as<
        decltype(result.value_unchecked()),

        void
    >);

    static_assert(std::same_as<
        decltype(std::as_const(result).value_unchecked()),

        void
    >);

    static_assert(std::same_as<
        decltype(std::move(result).value_unchecked()),

        void
    >);

    static_assert(std::same_as<
        decltype(std::move(std::as_const(result)).value_unchecked()),

        void
    >);

    result.value_unchecked();
}

[[=pak::test]]
constexpr auto test_error_unchecked() -> void {
    pak::expected<dummy_t, char, int> result_1 = std::unexpected(42);

    static_assert(std::same_as<
        decltype(result_1.error_unchecked()),

        pak::variant<char &, int &>
    >);

    static_assert(std::same_as<
        decltype(std::as_const(result_1).error_unchecked()),

        pak::variant<const char &, const int &>
    >);

    static_assert(std::same_as<
        decltype(std::move(result_1).error_unchecked()),

        pak::variant<char, int>
    >);

    static_assert(std::same_as<
        decltype(std::move(std::as_const(result_1)).error_unchecked()),

        pak::variant<char, int>
    >);

    pak::expect(result_1.error_unchecked().get_unchecked(pak::index<1>) == 42);
    pak::expect(std::as_const(result_1).error_unchecked().get_unchecked(pak::index<1>) == 42);
    pak::expect(std::move(result_1).error_unchecked().get_unchecked(pak::index<1>) == 42);
    pak::expect(std::move(std::as_const(result_1)).error_unchecked().get_unchecked(pak::index<1>) == 42);

    pak::expected<dummy_t> result_2 = 666;

    static_assert(std::same_as<
        decltype(result_2.error_unchecked()),

        pak::variant<>
    >);

    static_assert(std::same_as<
        decltype(std::as_const(result_2).error_unchecked()),

        pak::variant<>
    >);

    static_assert(std::same_as<
        decltype(std::move(result_2).error_unchecked()),

        pak::variant<>
    >);

    static_assert(std::same_as<
        decltype(std::move(std::as_const(result_2)).error_unchecked()),

        pak::variant<>
    >);
}

[[=pak::test]]
constexpr auto test_error_unchecked_void() -> void {
    pak::expected<void, char, int> result_1 = std::unexpected(42);

    static_assert(std::same_as<
        decltype(result_1.error_unchecked()),

        pak::variant<char &, int &>
    >);

    static_assert(std::same_as<
        decltype(std::as_const(result_1).error_unchecked()),

        pak::variant<const char &, const int &>
    >);

    static_assert(std::same_as<
        decltype(std::move(result_1).error_unchecked()),

        pak::variant<char, int>
    >);

    static_assert(std::same_as<
        decltype(std::move(std::as_const(result_1)).error_unchecked()),

        pak::variant<char, int>
    >);

    pak::expect(result_1.error_unchecked().get_unchecked(pak::index<1>) == 42);
    pak::expect(std::as_const(result_1).error_unchecked().get_unchecked(pak::index<1>) == 42);
    pak::expect(std::move(result_1).error_unchecked().get_unchecked(pak::index<1>) == 42);
    pak::expect(std::move(std::as_const(result_1)).error_unchecked().get_unchecked(pak::index<1>) == 42);

    pak::expected<void> result_2;

    static_assert(std::same_as<
        decltype(result_2.error_unchecked()),

        pak::variant<>
    >);

    static_assert(std::same_as<
        decltype(std::as_const(result_2).error_unchecked()),

        pak::variant<>
    >);

    static_assert(std::same_as<
        decltype(std::move(result_2).error_unchecked()),

        pak::variant<>
    >);

    static_assert(std::same_as<
        decltype(std::move(std::as_const(result_2)).error_unchecked()),

        pak::variant<>
    >);
}

[[=pak::test]]
constexpr auto test_value_or() -> void {
    pak::expected<int, char, int> result_1 = 42;

    static_assert(std::same_as<
        decltype(result_1.value_or(666)),

        int
    >);

    static_assert(std::same_as<
        decltype(std::move(result_1).value_or(666)),

        int
    >);

    pak::expect(result_1.value_or(666) == 42);
    pak::expect(std::move(result_1).value_or(666) == 42);

    pak::expected<int, char, int> result_2 = std::unexpected('a');

    pak::expect(result_2.value_or(666) == 666);
    pak::expect(std::move(result_2).value_or(666) == 666);

    int value = 42;

    const pak::expected<int &, char, int> result_ref_1 = value;

    static_assert(std::same_as<
        decltype(result_ref_1.value_or(666)),

        int
    >);

    static_assert(std::same_as<
        decltype(std::move(result_ref_1).value_or(666)),

        int
    >);

    pak::expect(result_ref_1.value_or(666) == 42);
    pak::expect(std::move(result_ref_1).value_or(666) == 42);

    const pak::expected<int &, char, int> result_ref_2 = std::unexpected('a');

    pak::expect(result_ref_2.value_or(666) == 666);
    pak::expect(std::move(result_ref_2).value_or(666) == 666);
}

[[=pak::test]]
constexpr auto test_error_or() -> void {
    pak::expected<int, char, int> result_1 = std::unexpected(42);

    static_assert(std::same_as<
        decltype(result_1.error_or('a')),

        pak::variant<char, int>
    >);

    static_assert(std::same_as<
        decltype(result_1.error_or(666)),

        pak::variant<char, int>
    >);

    static_assert(std::same_as<
        decltype(std::move(result_1).error_or('a')),

        pak::variant<char, int>
    >);

    static_assert(std::same_as<
        decltype(std::move(result_1).error_or(666)),

        pak::variant<char, int>
    >);

    pak::expect(result_1.error_or('a').try_get(pak::index<1>) == 42);
    pak::expect(result_1.error_or(666).try_get(pak::index<1>) == 42);
    pak::expect(std::move(result_1).error_or('a').try_get(pak::index<1>) == 42);
    pak::expect(std::move(result_1).error_or(666).try_get(pak::index<1>) == 42);

    pak::expected<int, char, int> result_2 = 42;

    pak::expect(result_2.error_or('a').try_get(pak::index<0>) == 'a');
    pak::expect(result_2.error_or(666).try_get(pak::index<1>) == 666);
    pak::expect(std::move(result_2).error_or('a').try_get(pak::index<0>) == 'a');
    pak::expect(std::move(result_2).error_or(666).try_get(pak::index<1>) == 666);
}

[[=pak::test]]
constexpr auto test_error_or_void() -> void {
    pak::expected<void, char, int> result_1 = std::unexpected(42);

    static_assert(std::same_as<
        decltype(result_1.error_or('a')),

        pak::variant<char, int>
    >);

    static_assert(std::same_as<
        decltype(result_1.error_or(666)),

        pak::variant<char, int>
    >);

    static_assert(std::same_as<
        decltype(std::move(result_1).error_or('a')),

        pak::variant<char, int>
    >);

    static_assert(std::same_as<
        decltype(std::move(result_1).error_or(666)),

        pak::variant<char, int>
    >);

    pak::expect(result_1.error_or('a').try_get(pak::index<1>) == 42);
    pak::expect(result_1.error_or(666).try_get(pak::index<1>) == 42);
    pak::expect(std::move(result_1).error_or('a').try_get(pak::index<1>) == 42);
    pak::expect(std::move(result_1).error_or(666).try_get(pak::index<1>) == 42);

    pak::expected<void, char, int> result_2;

    pak::expect(result_2.error_or('a').try_get(pak::index<0>) == 'a');
    pak::expect(result_2.error_or(666).try_get(pak::index<1>) == 666);
    pak::expect(std::move(result_2).error_or('a').try_get(pak::index<0>) == 'a');
    pak::expect(std::move(result_2).error_or(666).try_get(pak::index<1>) == 666);
}

[[=pak::test]]
constexpr auto test_emplace() -> void {
    pak::expected<int, char> result = 42;

    result.emplace(666);

    pak::expect(result.has_value());
    pak::expect(*result == 666);

    result = std::unexpected('a');

    result.emplace(42);

    pak::expect(result.has_value());
    pak::expect(*result == 42);
}

[[=pak::test]]
constexpr auto test_emplace_initializer_list() -> void {
    pak::expected<initializer_list_constructor, char> result;

    result.emplace({1, 2, 3}, 4);

    pak::expect(result.has_value());

    const auto value = *result;

    pak::expect(value.list.size() == 3);

    pak::expect(value.list[0] == 1);
    pak::expect(value.list[1] == 2);
    pak::expect(value.list[2] == 3);

    pak::expect(value.tail == 4);
}

[[=pak::test]]
constexpr auto test_emplace_void() -> void {
    pak::expected<void, char> result;

    result.emplace();

    pak::expect(result.has_value());

    result = std::unexpected('a');

    result.emplace();

    pak::expect(result.has_value());
}

[[=pak::test]]
constexpr auto test_swap() -> void {
    pak::expected<int, char> result_1 = 42;
    pak::expected<int, char> result_2 = std::unexpected('a');

    result_1.swap(result_2);

    pak::expect(result_1.has_error());
    pak::expect(result_2.has_value());

    pak::expect(result_1.error_unchecked().try_get(pak::index<0>) == 'a');
    pak::expect(*result_2 == 42);

    swap(result_1, result_2);

    pak::expect(result_1.has_value());
    pak::expect(result_2.has_error());

    pak::expect(*result_1 == 42);
    pak::expect(result_2.error_unchecked().try_get(pak::index<0>) == 'a');
}

[[=pak::test]]
constexpr auto test_swap_void() -> void {
    pak::expected<void, char> result_1;
    pak::expected<void, char> result_2 = std::unexpected('a');

    result_1.swap(result_2);

    pak::expect(result_1.has_error());
    pak::expect(result_2.has_value());

    pak::expect(result_1.error_unchecked().try_get(pak::index<0>) == 'a');

    swap(result_1, result_2);

    pak::expect(result_1.has_value());
    pak::expect(result_2.has_error());

    pak::expect(result_2.error_unchecked().try_get(pak::index<0>) == 'a');
}

[[=pak::test]]
constexpr auto test_and_then() -> void {
    pak::expected<char, int> result = 'a';

    const auto f = pak::overloaded{
        [](char &) {
            return pak::expected<short, int>(short{42});
        },

        [](const char &) {
            return pak::expected<int, int>(43);
        },

        [](char &&) {
            return pak::expected<long, int>(44);
        },

        [](const char &&) {
            return pak::expected<long long, int>(45);
        }
    };

    static_assert(std::same_as<
        decltype(result.and_then(f)),

        pak::expected<short, int>
    >);

    static_assert(std::same_as<
        decltype(std::as_const(result).and_then(f)),

        pak::expected<int, int>
    >);

    static_assert(std::same_as<
        decltype(std::move(result).and_then(f)),

        pak::expected<long, int>
    >);

    static_assert(std::same_as<
        decltype(std::move(std::as_const(result)).and_then(f)),

        pak::expected<long long, int>
    >);

    pak::expect(result.and_then(f).value_or(short{-1}) == 42);
    pak::expect(std::as_const(result).and_then(f).value_or(-1) == 43);
    pak::expect(std::move(result).and_then(f).value_or(-1) == 44);
    pak::expect(std::move(std::as_const(result)).and_then(f).value_or(-1) == 45);

    result = std::unexpected(666);

    pak::expect(
        result.and_then(f)
            .error_or(-1)
            .try_get(pak::index<0>)
        == 666
    );

    pak::expect(
        std::as_const(result).and_then(f)
            .error_or(-1)
            .try_get(pak::index<0>)
        == 666
    );

    pak::expect(
        std::move(result).and_then(f)
            .error_or(-1)
            .try_get(pak::index<0>)
        == 666
    );

    pak::expect(
        std::move(std::as_const(result)).and_then(f)
            .error_or(-1)
            .try_get(pak::index<0>)
        == 666
    );
}

[[=pak::test]]
constexpr auto test_and_then_void() -> void {
    pak::expected<void, int> result;

    const auto f = []() {
        return pak::expected<char, int>('a');
    };

    static_assert(std::same_as<
        decltype(result.and_then(f)),

        pak::expected<char, int>
    >);

    static_assert(std::same_as<
        decltype(std::as_const(result).and_then(f)),

        pak::expected<char, int>
    >);

    static_assert(std::same_as<
        decltype(std::move(result).and_then(f)),

        pak::expected<char, int>
    >);

    static_assert(std::same_as<
        decltype(std::move(std::as_const(result)).and_then(f)),

        pak::expected<char, int>
    >);

    pak::expect(result.and_then(f).value_or('b') == 'a');
    pak::expect(std::as_const(result).and_then(f).value_or('b') == 'a');
    pak::expect(std::move(result).and_then(f).value_or('b') == 'a');
    pak::expect(std::move(std::as_const(result)).and_then(f).value_or('b') == 'a');

    result = std::unexpected(666);

    pak::expect(
        result.and_then(f)
            .error_or(-1)
            .try_get(pak::index<0>)
        == 666
    );

    pak::expect(
        std::as_const(result).and_then(f)
            .error_or(-1)
            .try_get(pak::index<0>)
        == 666
    );

    pak::expect(
        std::move(result).and_then(f)
            .error_or(-1)
            .try_get(pak::index<0>)
        == 666
    );

    pak::expect(
        std::move(std::as_const(result)).and_then(f)
            .error_or(-1)
            .try_get(pak::index<0>)
        == 666
    );
}

[[=pak::test]]
constexpr auto test_or_else() -> void {
    pak::expected<int, char, short> result = std::unexpected('a');

    const auto f = pak::overloaded{
        [](char &) {
            return pak::expected<int, short>(42);
        },

        [](const char &) {
            return pak::expected<int, int>(43);
        },

        [](char &&) {
            return pak::expected<int, long>(44);
        },

        [](const char &&) {
            return pak::expected<int, long long>(45);
        },

        [](short &) {
            return pak::expected<int, short>(46);
        },

        [](const short &) {
            return pak::expected<int, int>(47);
        },

        [](short &&) {
            return pak::expected<int, long>(48);
        },

        [](const short &&) {
            return pak::expected<int, long long>(49);
        }
    };

    static_assert(std::same_as<
        decltype(result.or_else(f)),

        pak::expected<int, short>
    >);

    static_assert(std::same_as<
        decltype(std::as_const(result).or_else(f)),

        pak::expected<int, int>
    >);

    static_assert(std::same_as<
        decltype(std::move(result).or_else(f)),

        pak::expected<int, long>
    >);

    static_assert(std::same_as<
        decltype(std::move(std::as_const(result)).or_else(f)),

        pak::expected<int, long long>
    >);

    pak::expect(result.or_else(f).value_or(-1) == 42);
    pak::expect(std::as_const(result).or_else(f).value_or(-1) == 43);
    pak::expect(std::move(result).or_else(f).value_or(-1) == 44);
    pak::expect(std::move(std::as_const(result)).or_else(f).value_or(-1) == 45);

    result = std::unexpected(short{666});

    pak::expect(result.or_else(f).value_or(-1) == 46);
    pak::expect(std::as_const(result).or_else(f).value_or(-1) == 47);
    pak::expect(std::move(result).or_else(f).value_or(-1) == 48);
    pak::expect(std::move(std::as_const(result)).or_else(f).value_or(-1) == 49);

    result = 2048;

    pak::expect(result.or_else(f).value_or(-1) == 2048);
    pak::expect(std::as_const(result).or_else(f).value_or(-1) == 2048);
    pak::expect(std::move(result).or_else(f).value_or(-1) == 2048);
    pak::expect(std::move(std::as_const(result)).or_else(f).value_or(-1) == 2048);
}

[[=pak::test]]
constexpr auto test_or_else_void() -> void {
    pak::expected<void, char, short> result = std::unexpected('a');

    const auto f = pak::overloaded{
        [](char &) -> pak::expected<void, short> {
            return std::unexpected(short{42});
        },

        [](const char &) -> pak::expected<void, int> {
            return std::unexpected(43);
        },

        [](char &&) -> pak::expected<void, long> {
            return std::unexpected(44);
        },

        [](const char &&) -> pak::expected<void, long long> {
            return std::unexpected(45);
        },

        [](short &) -> pak::expected<void, short> {
            return std::unexpected(short{46});
        },

        [](const short &) -> pak::expected<void, int> {
            return std::unexpected(47);
        },

        [](short &&) -> pak::expected<void, long> {
            return std::unexpected(48);
        },

        [](const short &&) -> pak::expected<void, long long> {
            return std::unexpected(49);
        }
    };

    static_assert(std::same_as<
        decltype(result.or_else(f)),

        pak::expected<void, short>
    >);

    static_assert(std::same_as<
        decltype(std::as_const(result).or_else(f)),

        pak::expected<void, int>
    >);

    static_assert(std::same_as<
        decltype(std::move(result).or_else(f)),

        pak::expected<void, long>
    >);

    static_assert(std::same_as<
        decltype(std::move(std::as_const(result)).or_else(f)),

        pak::expected<void, long long>
    >);

    pak::expect(
        result.or_else(f)
            .error_or(short{-1})
            .try_get(pak::index<0>)
        == 42
    );

    pak::expect(
        std::as_const(result).or_else(f)
            .error_or(-1)
            .try_get(pak::index<0>)
        == 43
    );

    pak::expect(
        std::move(result).or_else(f)
            .error_or(-1)
            .try_get(pak::index<0>)
        == 44
    );

    pak::expect(
        std::move(std::as_const(result)).or_else(f)
            .error_or(-1)
            .try_get(pak::index<0>)
        == 45
    );

    result = std::unexpected(short{666});

    pak::expect(
        result.or_else(f)
            .error_or(short{-1})
            .try_get(pak::index<0>)
        == 46
    );

    pak::expect(
        std::as_const(result).or_else(f)
            .error_or(-1)
            .try_get(pak::index<0>)
        == 47
    );

    pak::expect(
        std::move(result).or_else(f)
            .error_or(-1)
            .try_get(pak::index<0>)
        == 48
    );

    pak::expect(
        std::move(std::as_const(result)).or_else(f)
            .error_or(-1)
            .try_get(pak::index<0>)
        == 49
    );

    result.emplace();

    pak::expect(result.or_else(f).has_value());
    pak::expect(std::as_const(result).or_else(f).has_value());
    pak::expect(std::move(result).or_else(f).has_value());
    pak::expect(std::move(std::as_const(result)).or_else(f).has_value());
}

[[=pak::test]]
constexpr auto test_transform() -> void {
    pak::expected<short, char> result = short{42};

    const auto f = pak::overloaded{
        [](short &value) {
            return int{value + 1};
        },

        [](const short &value) {
            return int{value + 2};
        },

        [](short &&value) {
            return int{value + 3};
        },

        [](const short &&value) {
            return int{value + 4};
        }
    };

    static_assert(std::same_as<
        decltype(result.transform(f)),

        pak::expected<int, char>
    >);

    static_assert(std::same_as<
        decltype(std::as_const(result).transform(f)),

        pak::expected<int, char>
    >);

    static_assert(std::same_as<
        decltype(std::move(result).transform(f)),

        pak::expected<int, char>
    >);

    static_assert(std::same_as<
        decltype(std::move(std::as_const(result)).transform(f)),

        pak::expected<int, char>
    >);

    auto transformed = result.transform(f);

    pak::expect(transformed.has_value());
    pak::expect(*transformed == 43);

    transformed = std::as_const(result).transform(f);

    pak::expect(transformed.has_value());
    pak::expect(*transformed == 44);

    transformed = std::move(result).transform(f);

    pak::expect(transformed.has_value());
    pak::expect(*transformed == 45);

    transformed = std::move(std::as_const(result)).transform(f);

    pak::expect(transformed.has_value());
    pak::expect(*transformed == 46);

    /* Test when there is no value to transform. */
    result = std::unexpected('a');

    transformed = result.transform(f);

    pak::expect(result.has_error());
    pak::expect(transformed.error_unchecked().try_get(pak::index<0>) == 'a');

    transformed = std::as_const(result).transform(f);

    pak::expect(result.has_error());
    pak::expect(transformed.error_unchecked().try_get(pak::index<0>) == 'a');

    transformed = std::move(result).transform(f);

    pak::expect(result.has_error());
    pak::expect(transformed.error_unchecked().try_get(pak::index<0>) == 'a');

    transformed = std::move(std::as_const(result)).transform(f);

    pak::expect(result.has_error());
    pak::expect(transformed.error_unchecked().try_get(pak::index<0>) == 'a');
}

[[=pak::test]]
constexpr auto test_transform_to_reference() -> void {
    int value_1 = 43;
    int value_2 = 44;
    int value_3 = 45;
    int value_4 = 46;

    pak::expected<short, char> result = short{42};

    const auto f = pak::overloaded{
        [&](short &) -> int & {
            return value_1;
        },

        [&](const short &) -> int & {
            return value_2;
        },

        [&](short &&) -> int & {
            return value_3;
        },

        [&](const short &&) -> int & {
            return value_4;
        },
    };

    static_assert(std::same_as<
        decltype(result.transform(f)),

        pak::expected<int &, char>
    >);

    static_assert(std::same_as<
        decltype(std::as_const(result).transform(f)),

        pak::expected<int &, char>
    >);

    static_assert(std::same_as<
        decltype(std::move(result).transform(f)),

        pak::expected<int &, char>
    >);

    static_assert(std::same_as<
        decltype(std::move(std::as_const(result)).transform(f)),

        pak::expected<int &, char>
    >);

    auto transformed = result.transform(f);

    pak::expect(transformed.has_value());
    pak::expect(std::addressof(*transformed) == &value_1);

    transformed = std::as_const(result).transform(f);

    pak::expect(transformed.has_value());
    pak::expect(std::addressof(*transformed) == &value_2);

    transformed = std::move(result).transform(f);

    pak::expect(transformed.has_value());
    pak::expect(std::addressof(*transformed) == &value_3);

    transformed = std::move(std::as_const(result)).transform(f);

    pak::expect(transformed.has_value());
    pak::expect(std::addressof(*transformed) == &value_4);
}

struct immovable_value {
    int value;

    constexpr explicit immovable_value(int value)
    :
        value(value)
    {}

    immovable_value(immovable_value &&) = delete;
    auto operator =(this immovable_value &, immovable_value &&) -> immovable_value & = delete;

    immovable_value(const immovable_value &) = delete;
    auto operator =(this immovable_value &, const immovable_value &) -> immovable_value & = delete;
};

[[=pak::test]]
constexpr auto test_transform_to_immovable() -> void {
    const pak::expected<int, char> result = 42;

    const auto transformed = result.transform([](auto value) {
        return immovable_value(value);
    });

    pak::expect(transformed.has_value());
    pak::expect(transformed->value == 42);
}

[[=pak::test]]
constexpr auto test_transform_infallible() -> void {
    const pak::expected<int> result = 42;

    const auto transformed = result.transform([](auto value) {
        return value + 1;
    });

    pak::expect(transformed.has_value());
    pak::expect(*transformed == 43);
}

[[=pak::test]]
constexpr auto test_transform_to_void() -> void {
    pak::expected<int, char> result = 42;

    int transformed = -1;

    const auto f = pak::overloaded{
        [&](int &value) {
            transformed = value + 1;
        },

        [&](const int &value) {
            transformed = value + 2;
        },

        [&](int &&value) {
            transformed = value + 3;
        },

        [&](const int &&value) {
            transformed = value + 4;
        }
    };

    static_assert(std::same_as<
        decltype(result.transform(f)),

        pak::expected<void, char>
    >);

    static_assert(std::same_as<
        decltype(std::as_const(result).transform(f)),

        pak::expected<void, char>
    >);

    static_assert(std::same_as<
        decltype(std::move(result).transform(f)),

        pak::expected<void, char>
    >);

    static_assert(std::same_as<
        decltype(std::move(std::as_const(result)).transform(f)),

        pak::expected<void, char>
    >);

    pak::expect(result.transform(f).has_value());
    pak::expect(transformed == 43);

    pak::expect(std::as_const(result).transform(f).has_value());
    pak::expect(transformed == 44);

    pak::expect(std::move(result).transform(f).has_value());
    pak::expect(transformed == 45);

    pak::expect(std::move(std::as_const(result)).transform(f).has_value());
    pak::expect(transformed == 46);

    result = std::unexpected('a');

    pak::expect(result.transform(f).error_or('b').try_get(pak::index<0>) == 'a');
    pak::expect(result.transform(f).error_or('b').try_get(pak::index<0>) == 'a');
    pak::expect(result.transform(f).error_or('b').try_get(pak::index<0>) == 'a');
    pak::expect(result.transform(f).error_or('b').try_get(pak::index<0>) == 'a');
}

[[=pak::test]]
constexpr auto test_transform_infallible_to_void() -> void {
    const pak::expected<int> result = 42;

    const auto transformed = result.transform([](auto) {
        /* ... */
    });

    pak::expect(transformed.has_value());
}

[[=pak::test]]
constexpr auto test_transform_void() -> void {
    pak::expected<void, char> result;

    const auto f = []() {
        return 42;
    };

    static_assert(std::same_as<
        decltype(result.transform(f)),

        pak::expected<int, char>
    >);

    static_assert(std::same_as<
        decltype(std::as_const(result).transform(f)),

        pak::expected<int, char>
    >);

    static_assert(std::same_as<
        decltype(std::move(result).transform(f)),

        pak::expected<int, char>
    >);

    static_assert(std::same_as<
        decltype(std::move(std::as_const(result)).transform(f)),

        pak::expected<int, char>
    >);

    auto transformed = result.transform(f);

    pak::expect(transformed.has_value());
    pak::expect(*transformed == 42);

    transformed = std::as_const(result).transform(f);

    pak::expect(transformed.has_value());
    pak::expect(*transformed == 42);

    transformed = std::move(result).transform(f);

    pak::expect(transformed.has_value());
    pak::expect(*transformed == 42);

    transformed = std::move(std::as_const(result)).transform(f);

    pak::expect(transformed.has_value());
    pak::expect(*transformed == 42);

    /* Test when there is no value to transform. */
    result = std::unexpected('a');

    transformed = result.transform(f);

    pak::expect(result.has_error());
    pak::expect(transformed.error_unchecked().try_get(pak::index<0>) == 'a');

    transformed = std::as_const(result).transform(f);

    pak::expect(result.has_error());
    pak::expect(transformed.error_unchecked().try_get(pak::index<0>) == 'a');

    transformed = std::move(result).transform(f);

    pak::expect(result.has_error());
    pak::expect(transformed.error_unchecked().try_get(pak::index<0>) == 'a');

    transformed = std::move(std::as_const(result)).transform(f);

    pak::expect(result.has_error());
    pak::expect(transformed.error_unchecked().try_get(pak::index<0>) == 'a');
}

[[=pak::test]]
constexpr auto test_transform_void_to_reference() -> void {
    int value = 42;

    pak::expected<void, char> result;

    const auto f = [&]() -> int & {
        return value;
    };

    static_assert(std::same_as<
        decltype(result.transform(f)),

        pak::expected<int &, char>
    >);

    static_assert(std::same_as<
        decltype(std::as_const(result).transform(f)),

        pak::expected<int &, char>
    >);

    static_assert(std::same_as<
        decltype(std::move(result).transform(f)),

        pak::expected<int &, char>
    >);

    static_assert(std::same_as<
        decltype(std::move(std::as_const(result)).transform(f)),

        pak::expected<int &, char>
    >);

    auto transformed = result.transform(f);

    pak::expect(transformed.has_value());
    pak::expect(std::addressof(*transformed) == &value);

    transformed = std::as_const(result).transform(f);

    pak::expect(transformed.has_value());
    pak::expect(std::addressof(*transformed) == &value);

    transformed = std::move(result).transform(f);

    pak::expect(transformed.has_value());
    pak::expect(std::addressof(*transformed) == &value);

    transformed = std::move(std::as_const(result)).transform(f);

    pak::expect(transformed.has_value());
    pak::expect(std::addressof(*transformed) == &value);
}

[[=pak::test]]
constexpr auto test_transform_void_to_immovable() -> void {
    const pak::expected<void, char> result;

    const auto transformed = result.transform([]() {
        return immovable_value(42);
    });

    pak::expect(transformed.has_value());
    pak::expect(transformed->value == 42);
}

[[=pak::test]]
constexpr auto test_transform_void_infallible() -> void {
    const pak::expected<void> result;

    const auto transformed = result.transform([]() {
        return 42;
    });

    pak::expect(transformed.has_value());
    pak::expect(*transformed == 42);
}

[[=pak::test]]
constexpr auto test_transform_void_to_void() -> void {
    pak::expected<void, char> result;

    int transformed = 42;

    const auto f = [&]() {
        transformed += 1;
    };

    static_assert(std::same_as<
        decltype(result.transform(f)),

        pak::expected<void, char>
    >);

    static_assert(std::same_as<
        decltype(std::as_const(result).transform(f)),

        pak::expected<void, char>
    >);

    static_assert(std::same_as<
        decltype(std::move(result).transform(f)),

        pak::expected<void, char>
    >);

    static_assert(std::same_as<
        decltype(std::move(std::as_const(result)).transform(f)),

        pak::expected<void, char>
    >);

    pak::expect(result.transform(f).has_value());
    pak::expect(transformed == 43);

    pak::expect(std::as_const(result).transform(f).has_value());
    pak::expect(transformed == 44);

    pak::expect(std::move(result).transform(f).has_value());
    pak::expect(transformed == 45);

    pak::expect(std::move(std::as_const(result)).transform(f).has_value());
    pak::expect(transformed == 46);

    result = std::unexpected('a');

    pak::expect(result.transform(f).error_or('b').try_get(pak::index<0>) == 'a');
    pak::expect(result.transform(f).error_or('b').try_get(pak::index<0>) == 'a');
    pak::expect(result.transform(f).error_or('b').try_get(pak::index<0>) == 'a');
    pak::expect(result.transform(f).error_or('b').try_get(pak::index<0>) == 'a');
}

[[=pak::test]]
constexpr auto test_transform_void_infallible_to_void() -> void {
    const pak::expected<void> result;

    const auto transformed = result.transform([]() {
        /* ... */
    });

    pak::expect(transformed.has_value());
}

[[=pak::test]]
constexpr auto test_equal_expected() -> void {
    pak::expected<int, char, short> result_1 = 42;
    pak::expected<char, short, int> result_2 = char{42};
    pak::expected<short, int, char> result_3 = short{42};

    pak::expect(result_1 == result_1);
    pak::expect(result_1 == result_2);
    pak::expect(result_1 == result_3);

    result_1 = 666;

    pak::expect(result_1 != result_2);
    pak::expect(result_1 != result_3);

    result_1 = std::unexpected(char{42});

    pak::expect(result_1 != result_2);
    pak::expect(result_1 != result_3);

    result_2 = std::unexpected(short{42});
    result_3 = std::unexpected(42);

    pak::expect(result_1 == result_1);
    pak::expect(result_1 == result_2);
    pak::expect(result_1 == result_3);

    result_1 = std::unexpected(short{42});

    pak::expect(result_1 != result_2);
    pak::expect(result_1 != result_3);

    result_2 = std::unexpected(42);
    result_3 = std::unexpected(char{42});

    pak::expect(result_1 == result_1);
    pak::expect(result_1 == result_2);
    pak::expect(result_1 == result_3);

    result_1 = std::unexpected(short{666});

    pak::expect(result_1 != result_2);
    pak::expect(result_1 != result_3);

    int   value_1 = 42;
    short value_2 = 42;

    pak::expected<int &>   result_ref_1 = value_1;
    pak::expected<short &> result_ref_2 = value_2;

    pak::expect(result_ref_1 == result_ref_1);
    pak::expect(result_ref_1 == result_ref_2);

    *result_ref_1 = 666;

    pak::expect(result_ref_1 != result_ref_2);
}

[[=pak::test]]
constexpr auto test_equal_value() -> void {
    pak::expected<int, int> result = 42;

    pak::expect(result == 42);
    pak::expect(result != 666);

    result = std::unexpected(666);

    pak::expect(result != 666);
}

[[=pak::test]]
constexpr auto test_equal_expected_void() -> void {
    pak::expected<void, char, short> result_1;
    pak::expected<void, short, int>  result_2;
    pak::expected<void, int, char>   result_3;

    pak::expect(result_1 == result_1);
    pak::expect(result_1 == result_2);
    pak::expect(result_1 == result_3);

    result_1 = std::unexpected(char{42});

    pak::expect(result_1 != result_2);
    pak::expect(result_1 != result_3);

    result_2 = std::unexpected(short{42});
    result_3 = std::unexpected(42);

    pak::expect(result_1 == result_1);
    pak::expect(result_1 == result_2);
    pak::expect(result_1 == result_3);

    result_1 = std::unexpected(short{42});

    pak::expect(result_1 != result_2);
    pak::expect(result_1 != result_3);

    result_2 = std::unexpected(42);
    result_3 = std::unexpected(char{42});

    pak::expect(result_1 == result_1);
    pak::expect(result_1 == result_2);
    pak::expect(result_1 == result_3);

    result_1 = std::unexpected(short{666});

    pak::expect(result_1 != result_2);
    pak::expect(result_1 != result_3);
}

[[=pak::test]]
constexpr auto test_subsuming_constructor() -> void {
    using NewResult = pak::expected<int, char, int>;

    pak::expected<char, char> source_1 = 'a';

    auto subsumed = NewResult(source_1);

    pak::expect(subsumed == 'a');

    subsumed = NewResult(std::move(source_1));

    pak::expect(subsumed == 'a');

    source_1 = std::unexpected('b');

    subsumed = NewResult(source_1);

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<0>) == 'b');

    subsumed = NewResult(std::move(source_1));

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<0>) == 'b');

    pak::expected<int, int> source_2 = 42;

    subsumed = NewResult(source_2);

    pak::expect(subsumed == 42);

    subsumed = NewResult(std::move(source_2));

    pak::expect(subsumed == 42);

    source_2 = std::unexpected(666);

    subsumed = NewResult(source_2);

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<1>) == 666);

    subsumed = NewResult(std::move(source_2));

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<1>) == 666);

    pak::expected<char, int, char> source_3 = 'a';

    subsumed = NewResult(source_3);

    pak::expect(subsumed == 'a');

    subsumed = NewResult(std::move(source_3));

    pak::expect(subsumed == 'a');

    source_3 = std::unexpected('b');

    subsumed = NewResult(source_3);

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<0>) == 'b');

    subsumed = NewResult(std::move(source_3));

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<0>) == 'b');

    source_3 = std::unexpected(42);

    subsumed = NewResult(source_3);

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<1>) == 42);

    subsumed = NewResult(std::move(source_3));

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<1>) == 42);
}

[[=pak::test]]
constexpr auto test_subsuming_constructor_void() -> void {
    using NewResult = pak::expected<void, char, int>;

    pak::expected<void, char> source_1;

    auto subsumed = NewResult(source_1);

    pak::expect(subsumed.has_value());

    subsumed = NewResult(std::move(source_1));

    pak::expect(subsumed.has_value());

    source_1 = std::unexpected('b');

    subsumed = NewResult(source_1);

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<0>) == 'b');

    subsumed = NewResult(std::move(source_1));

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<0>) == 'b');

    pak::expected<void, int> source_2;

    subsumed = NewResult(source_2);

    pak::expect(subsumed.has_value());

    subsumed = NewResult(std::move(source_2));

    pak::expect(subsumed.has_value());

    source_2 = std::unexpected(666);

    subsumed = NewResult(source_2);

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<1>) == 666);

    subsumed = NewResult(std::move(source_2));

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<1>) == 666);

    pak::expected<void, int, char> source_3;

    subsumed = NewResult(source_3);

    pak::expect(subsumed.has_value());

    subsumed = NewResult(std::move(source_3));

    pak::expect(subsumed.has_value());

    source_3 = std::unexpected('b');

    subsumed = NewResult(source_3);

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<0>) == 'b');

    subsumed = NewResult(std::move(source_3));

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<0>) == 'b');

    source_3 = std::unexpected(42);

    subsumed = NewResult(source_3);

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<1>) == 42);

    subsumed = NewResult(std::move(source_3));

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<1>) == 42);
}

[[=pak::test]]
constexpr auto test_subsuming_constructor_implicit() -> void {
    pak::expected<char, int> source = 'a';

    pak::expected<int, char, int> subsumed = source;

    pak::expect(subsumed.has_value());
    pak::expect(*subsumed == int{'a'});

    subsumed = std::move(source);

    pak::expect(subsumed.has_value());
    pak::expect(*subsumed == int{'a'});

    source = std::unexpected(666);

    subsumed = source;

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<1>) == 666);

    subsumed = std::move(source);

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<1>) == 666);
}

[[=pak::test]]
constexpr auto test_subsuming_error_constructor() -> void {
    using NewResult = pak::expected<int, char, int>;

    pak::expected<void, char> source_1 = std::unexpected('a');

    auto subsumed = NewResult(pak::subsume_error, std::move(source_1));

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<0>) == 'a');

    pak::expected<int, int> source_2 = std::unexpected(666);

    subsumed = NewResult(pak::subsume_error, std::move(source_2));

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<1>) == 666);

    pak::expected<char, int, char> source_3 = std::unexpected('b');

    subsumed = NewResult(pak::subsume_error, std::move(source_3));

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<0>) == 'b');

    source_3 = std::unexpected(42);

    subsumed = NewResult(pak::subsume_error, std::move(source_3));

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<1>) == 42);
}

[[=pak::test]]
constexpr auto test_subsuming_error_constructor_implicit() -> void {
    pak::expected<void, char> source = std::unexpected('a');

    pak::expected<int, char, int> subsumed = {pak::subsume_error, std::move(source)};

    pak::expect(subsumed.has_error());
    pak::expect(subsumed.error_unchecked().try_get(pak::index<0>) == 'a');
}

namespace error_namespace {

    struct error {};

    constexpr int not_an_error = 0;

    using duplicate = error;

}

struct error_type {
    struct error {};

    int not_an_error = 0;
};

[[=pak::test.exclude_runtime()]]
consteval auto test_expected_rebinder() -> void {
    const auto result = pak::expected_rebinder(^^pak::expected<int, char>)
        .with_value(^^short)
        .with_added_errors({
            ^^int,
            ^^char,
            ^^short
        })
        .without_errors([](auto type) {
            return type == ^^char;
        })
        .with_added_errors_if(false, {
            ^^unsigned int
        })
        .with_added_errors_if(true, {
            ^^unsigned char
        })
        .with_added_errors_from(^^pak::expected<void, unsigned int, short>)
        .with_added_errors_from({
            ^^pak::expected<void, unsigned long>,
            ^^pak::expected<void, int>,
            ^^pak::expected<void, unsigned int, long>
        })
        .with_added_errors_in(^^error_namespace)
        .with_added_errors_in({
            ^^error_namespace,
            ^^error_type
        })
        .build();

    pak::expect(result == ^^pak::expected<short,
        int,
        short,
        unsigned char,
        unsigned int,
        unsigned long,
        long,
        error_namespace::error,
        error_type::error
    >);
}

int main() {
    pak::test_all();
}
