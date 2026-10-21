import pak.test;

[[=pak::test]]
constexpr auto test_variant_alternative() -> void {
    static_assert(pak::variant_alternative<int>);

    static_assert(pak::variant_alternative<int &>);

    static_assert(not pak::variant_alternative<int &&>);
    static_assert(not pak::variant_alternative<const int &&>);

    static_assert(not pak::variant_alternative<int[5]>);

    static_assert(pak::variant_alternative<int (&)[5]>);

    static_assert(not pak::variant_alternative<void>);
}

struct nontrivial_destructor {
    constexpr ~nontrivial_destructor() {}

    nontrivial_destructor() = default;

    nontrivial_destructor(const nontrivial_destructor &) = default;
    auto operator =(const nontrivial_destructor &) -> nontrivial_destructor & = default;

    nontrivial_destructor(nontrivial_destructor &&) = default;
    auto operator =(nontrivial_destructor &&) -> nontrivial_destructor & = default;
};

struct nontrivial_copy_constructor {
    constexpr nontrivial_copy_constructor(const nontrivial_copy_constructor &) {}

    nontrivial_copy_constructor() = default;

    ~nontrivial_copy_constructor() = default;

    auto operator =(const nontrivial_copy_constructor &) -> nontrivial_copy_constructor & = default;

    nontrivial_copy_constructor(nontrivial_copy_constructor &&) = default;
    auto operator =(nontrivial_copy_constructor &&) -> nontrivial_copy_constructor & = default;
};

struct nontrivial_copy_assignment {
    constexpr auto operator =(const nontrivial_copy_assignment &) -> nontrivial_copy_assignment & {
        return *this;
    }

    nontrivial_copy_assignment() = default;

    ~nontrivial_copy_assignment() = default;

    nontrivial_copy_assignment(const nontrivial_copy_assignment &) = default;

    nontrivial_copy_assignment(nontrivial_copy_assignment &&) = default;
    auto operator =(nontrivial_copy_assignment &&) -> nontrivial_copy_assignment & = default;
};

struct nontrivial_move_constructor {
    constexpr nontrivial_move_constructor(nontrivial_move_constructor &&) noexcept {}

    nontrivial_move_constructor() = default;

    ~nontrivial_move_constructor() = default;

    nontrivial_move_constructor(const nontrivial_move_constructor &) = default;
    auto operator =(const nontrivial_move_constructor &) -> nontrivial_move_constructor & = default;

    auto operator =(nontrivial_move_constructor &&) -> nontrivial_move_constructor & = default;
};

struct nontrivial_move_assignment {
    constexpr auto operator =(nontrivial_move_assignment &&) noexcept -> nontrivial_move_assignment & {
        return *this;
    }

    nontrivial_move_assignment() = default;

    ~nontrivial_move_assignment() = default;

    nontrivial_move_assignment(const nontrivial_move_assignment &) = default;
    auto operator =(const nontrivial_move_assignment &) -> nontrivial_move_assignment & = default;

    nontrivial_move_assignment(nontrivial_move_assignment &&) = default;
};

[[=pak::test]]
constexpr auto test_triviality() -> void {
    static constexpr auto multi = ^^pak::variant<int, char>;

    static_assert(is_trivially_destructible_type(multi));
    static_assert(is_trivially_copy_constructible_type(multi));
    static_assert(is_trivially_copy_assignable_type(multi));
    static_assert(is_trivially_move_constructible_type(multi));
    static_assert(is_trivially_move_assignable_type(multi));

    static constexpr auto single = ^^pak::variant<int>;

    static_assert(is_trivially_destructible_type(single));
    static_assert(is_trivially_copy_constructible_type(single));
    static_assert(is_trivially_copy_assignable_type(single));
    static_assert(is_trivially_move_constructible_type(single));
    static_assert(is_trivially_move_assignable_type(single));

    static constexpr auto empty = ^^pak::variant<>;

    static_assert(is_trivially_destructible_type(empty));
    static_assert(is_trivially_copy_constructible_type(empty));
    static_assert(is_trivially_copy_assignable_type(empty));
    static_assert(is_trivially_move_constructible_type(empty));
    static_assert(is_trivially_move_assignable_type(empty));

    static constexpr auto multi_ref = ^^pak::variant<int &, char &>;

    static_assert(is_trivially_destructible_type(multi_ref));
    static_assert(is_trivially_copy_constructible_type(multi_ref));
    static_assert(is_trivially_copy_assignable_type(multi_ref));
    static_assert(is_trivially_move_constructible_type(multi_ref));
    static_assert(is_trivially_move_assignable_type(multi_ref));

    static constexpr auto single_ref = ^^pak::variant<int &>;

    static_assert(is_trivially_destructible_type(single_ref));
    static_assert(is_trivially_copy_constructible_type(single_ref));
    static_assert(is_trivially_copy_assignable_type(single_ref));
    static_assert(is_trivially_move_constructible_type(single_ref));
    static_assert(is_trivially_move_assignable_type(single_ref));
}

[[=pak::test]]
constexpr auto test_destructor_triviality() -> void {
    static constexpr auto multi = ^^pak::variant<int, nontrivial_destructor>;

    static_assert(not is_trivially_destructible_type(multi));
    static_assert(not is_trivially_copy_constructible_type(multi));
    static_assert(not is_trivially_copy_assignable_type(multi));
    static_assert(not is_trivially_move_constructible_type(multi));
    static_assert(not is_trivially_move_assignable_type(multi));

    static constexpr auto single = ^^pak::variant<nontrivial_destructor>;

    static_assert(not is_trivially_destructible_type(single));
    static_assert(not is_trivially_copy_constructible_type(single));
    static_assert(is_trivially_copy_assignable_type(single));
    static_assert(not is_trivially_move_constructible_type(single));
    static_assert(is_trivially_move_assignable_type(single));
}

[[=pak::test]]
constexpr auto test_copy_constructor_triviality() -> void {
    static constexpr auto multi = ^^pak::variant<int, nontrivial_copy_constructor>;

    static_assert(is_trivially_destructible_type(multi));
    static_assert(not is_trivially_copy_constructible_type(multi));
    static_assert(not is_trivially_copy_assignable_type(multi));
    static_assert(is_trivially_move_constructible_type(multi));
    static_assert(is_trivially_move_assignable_type(multi));

    static constexpr auto single = ^^pak::variant<nontrivial_copy_constructor>;

    static_assert(is_trivially_destructible_type(single));
    static_assert(not is_trivially_copy_constructible_type(single));
    static_assert(is_trivially_copy_assignable_type(single));
    static_assert(is_trivially_move_constructible_type(single));
    static_assert(is_trivially_move_assignable_type(single));
}

[[=pak::test]]
constexpr auto test_move_constructor_triviality() -> void {
    static constexpr auto multi = ^^pak::variant<int, nontrivial_move_constructor>;

    static_assert(is_trivially_destructible_type(multi));
    static_assert(is_trivially_copy_constructible_type(multi));
    static_assert(is_trivially_copy_assignable_type(multi));
    static_assert(not is_trivially_move_constructible_type(multi));
    static_assert(not is_trivially_move_assignable_type(multi));

    static constexpr auto single = ^^pak::variant<nontrivial_move_constructor>;

    static_assert(is_trivially_destructible_type(single));
    static_assert(is_trivially_copy_constructible_type(single));
    static_assert(is_trivially_copy_assignable_type(single));
    static_assert(not is_trivially_move_constructible_type(single));
    static_assert(is_trivially_move_assignable_type(single));
}

[[=pak::test]]
constexpr auto test_move_assignment_triviality() -> void {
    static constexpr auto multi = ^^pak::variant<int, nontrivial_move_assignment>;

    static_assert(is_trivially_destructible_type(multi));
    static_assert(is_trivially_copy_constructible_type(multi));
    static_assert(is_trivially_copy_assignable_type(multi));
    static_assert(is_trivially_move_constructible_type(multi));
    static_assert(not is_trivially_move_assignable_type(multi));

    static constexpr auto single = ^^pak::variant<nontrivial_move_assignment>;

    static_assert(is_trivially_destructible_type(single));
    static_assert(is_trivially_copy_constructible_type(single));
    static_assert(is_trivially_copy_assignable_type(single));
    static_assert(is_trivially_move_constructible_type(single));
    static_assert(not is_trivially_move_assignable_type(single));
}

struct deleted_copy_constructor {
    deleted_copy_constructor(const deleted_copy_constructor &) = delete;

    ~deleted_copy_constructor();

    auto operator =(const deleted_copy_constructor &) -> deleted_copy_constructor &;

    deleted_copy_constructor(deleted_copy_constructor &&) noexcept;
    auto operator =(deleted_copy_constructor &&) noexcept -> deleted_copy_constructor &;
};

struct deleted_copy_assignment {
    auto operator =(const deleted_copy_assignment &) -> deleted_copy_assignment & = delete;

    ~deleted_copy_assignment();

    deleted_copy_assignment(const deleted_copy_assignment &);

    deleted_copy_assignment(deleted_copy_assignment &&) noexcept;
    auto operator =(deleted_copy_assignment &&) noexcept -> deleted_copy_assignment &;
};

struct deleted_move_constructor {
    deleted_move_constructor(deleted_move_constructor &&) = delete;

    ~deleted_move_constructor();

    deleted_move_constructor(const deleted_move_constructor &);
    auto operator =(const deleted_move_constructor &) -> deleted_move_constructor &;

    auto operator =(deleted_move_constructor &&) noexcept -> deleted_move_constructor &;
};

struct deleted_move_assignment {
    auto operator =(deleted_move_assignment &&) -> deleted_move_assignment & = delete;

    ~deleted_move_assignment();

    deleted_move_assignment(const deleted_move_assignment &);
    auto operator =(const deleted_move_assignment &) -> deleted_move_assignment &;

    deleted_move_assignment(deleted_move_assignment &&) noexcept;
};

struct deleted_move_and_copy_constructor {
    deleted_move_constructor _;
    deleted_copy_constructor _;
};

struct deleted_move_and_copy_assignment {
    deleted_move_assignment _;
    deleted_copy_assignment _;
};

[[=pak::test]]
constexpr auto test_deleted_copy_constructor() -> void {
    static constexpr auto multi = ^^pak::variant<int, deleted_copy_constructor>;

    static_assert(not is_copy_constructible_type(multi));
    static_assert(not is_copy_assignable_type(multi));
    static_assert(is_move_constructible_type(multi));
    static_assert(is_move_assignable_type(multi));

    static constexpr auto single = ^^pak::variant<deleted_copy_constructor>;

    static_assert(not is_copy_constructible_type(single));
    static_assert(is_copy_assignable_type(single));
    static_assert(is_move_constructible_type(single));
    static_assert(is_move_assignable_type(single));
}

[[=pak::test]]
constexpr auto test_deleted_copy_assignment() -> void {
    static constexpr auto multi = ^^pak::variant<int, deleted_copy_assignment>;

    static_assert(is_copy_constructible_type(multi));
    static_assert(not is_copy_assignable_type(multi));
    static_assert(is_move_constructible_type(multi));
    static_assert(is_move_assignable_type(multi));

    static constexpr auto single = ^^pak::variant<deleted_copy_assignment>;

    static_assert(is_copy_constructible_type(single));
    static_assert(not is_copy_assignable_type(single));
    static_assert(is_move_constructible_type(single));
    static_assert(is_move_assignable_type(single));
}

[[=pak::test]]
constexpr auto test_deleted_move_constructor() -> void {
    /*
        NOTE: Overload resolution will pass over the
        deleted move operations to the copy operations.
    */

    static constexpr auto multi = ^^pak::variant<int, deleted_move_constructor>;

    static_assert(is_copy_constructible_type(multi));
    static_assert(is_copy_assignable_type(multi));
    static_assert(is_move_constructible_type(multi));
    static_assert(is_move_assignable_type(multi));

    static constexpr auto single = ^^pak::variant<deleted_move_constructor>;

    static_assert(is_copy_constructible_type(single));
    static_assert(is_copy_assignable_type(single));
    static_assert(is_move_constructible_type(single));
    static_assert(is_move_assignable_type(single));
}

[[=pak::test]]
constexpr auto test_deleted_move_assignment() -> void {
    /*
        NOTE: Overload resolution will pass over the
        deleted move operations to the copy operations.
    */

    static constexpr auto multi = ^^pak::variant<int, deleted_move_assignment>;

    static_assert(is_copy_constructible_type(multi));
    static_assert(is_copy_assignable_type(multi));
    static_assert(is_move_constructible_type(multi));
    static_assert(is_move_assignable_type(multi));

    static constexpr auto single = ^^pak::variant<deleted_move_assignment>;

    static_assert(is_copy_constructible_type(single));
    static_assert(is_copy_assignable_type(single));
    static_assert(is_move_constructible_type(single));
    static_assert(is_move_assignable_type(single));
}

[[=pak::test]]
constexpr auto test_deleted_move_and_copy_constructor() -> void {
    static constexpr auto multi = ^^pak::variant<int, deleted_move_and_copy_constructor>;

    static_assert(not is_copy_constructible_type(multi));
    static_assert(not is_copy_assignable_type(multi));
    static_assert(not is_move_constructible_type(multi));
    static_assert(not is_move_assignable_type(multi));

    static constexpr auto single = ^^pak::variant<deleted_move_and_copy_constructor>;

    static_assert(not is_copy_constructible_type(single));
    static_assert(is_copy_assignable_type(single));
    static_assert(not is_move_constructible_type(single));
    static_assert(is_move_assignable_type(single));
}

[[=pak::test]]
constexpr auto test_deleted_move_and_copy_assignment() -> void {
    static constexpr auto multi = ^^pak::variant<int, deleted_move_and_copy_assignment>;

    static_assert(is_copy_constructible_type(multi));
    static_assert(not is_copy_assignable_type(multi));
    static_assert(is_move_constructible_type(multi));
    static_assert(not is_move_assignable_type(multi));

    static constexpr auto single = ^^pak::variant<deleted_move_and_copy_assignment>;

    static_assert(is_copy_constructible_type(single));
    static_assert(not is_copy_assignable_type(single));
    static_assert(is_move_constructible_type(single));
    static_assert(not is_move_assignable_type(single));
}

struct throwing_move_constructor {
    constexpr throwing_move_constructor() {}

    constexpr throwing_move_constructor(throwing_move_constructor &&) noexcept(false) {
        #if defined(__cpp_exceptions)

        throw 666;

        #endif
    }

    constexpr ~throwing_move_constructor() {}

    constexpr throwing_move_constructor(const throwing_move_constructor &) {}
    constexpr auto operator =(const throwing_move_constructor &) -> throwing_move_constructor & {
        return *this;
    }

    constexpr auto operator =(throwing_move_constructor &&) noexcept -> throwing_move_constructor & {
        return *this;
    }
};

[[=pak::test]]
constexpr auto test_throwing_move_constructor_availability() -> void {
    static constexpr auto single = ^^pak::variant<throwing_move_constructor>;

    static_assert(is_copy_constructible_type(single));
    static_assert(is_copy_assignable_type(single));
    static_assert(is_move_constructible_type(single));
    static_assert(is_move_assignable_type(single));

    static constexpr auto multi_only_one = ^^pak::variant<int, throwing_move_constructor>;

    static_assert(is_copy_constructible_type(multi_only_one));
    static_assert(is_copy_assignable_type(multi_only_one));
    static_assert(is_move_constructible_type(multi_only_one));
    static_assert(is_move_assignable_type(multi_only_one));

    static constexpr auto multi_more_than_one = ^^pak::variant<throwing_move_constructor, throwing_move_constructor>;

    static_assert(is_copy_constructible_type(multi_more_than_one));
    static_assert(not is_copy_assignable_type(multi_more_than_one));
    static_assert(is_move_constructible_type(multi_more_than_one));
    static_assert(not is_move_assignable_type(multi_more_than_one));
}

[[=pak::test]]
constexpr auto test_conversion_availability() -> void {
    struct converting_type {
        explicit(false) operator int(this converting_type);
    };

    static_assert(std::convertible_to<converting_type, pak::variant<int>>);
    static_assert(std::assignable_from<pak::variant<int> &, converting_type>);

    static_assert(std::convertible_to<converting_type, pak::variant<int, char>>);
    static_assert(std::assignable_from<pak::variant<int, char> &, converting_type>);

    /* The conversion index would be ambiguous. */
    static_assert(not std::convertible_to<converting_type, pak::variant<int, int>>);
    static_assert(not std::assignable_from<pak::variant<int, int> &, converting_type>);

    /* The conversion would be narrowing. */
    static_assert(not std::convertible_to<int, pak::variant<unsigned int>>);
    static_assert(not std::assignable_from<pak::variant<unsigned int> &, int>);

    /* Either conversion would be narrowing. */
    static_assert(not std::convertible_to<int, pak::variant<unsigned int, unsigned long>>);
    static_assert(not std::assignable_from<pak::variant<unsigned int, unsigned long> &, int>);
}

struct converting_from_temporary {
    explicit(false) operator int(this converting_from_temporary);
};

struct converting_from_nontemporary {
    explicit(false) operator const int &(this converting_from_nontemporary);
};

[[=pak::test]]
constexpr auto test_reference_conversion_availability() -> void {
    static_assert(not std::convertible_to<converting_from_temporary,    pak::variant<const int &>>);
    static_assert(not std::assignable_from<pak::variant<const int &> &, converting_from_temporary>);

    static_assert(std::convertible_to<converting_from_nontemporary, pak::variant<const int &>>);
    static_assert(std::assignable_from<pak::variant<const int &> &, converting_from_nontemporary>);

    static_assert(not std::convertible_to<converting_from_temporary,          pak::variant<const int &, char>>);
    static_assert(not std::assignable_from<pak::variant<const int &, char> &, converting_from_temporary>);

    static_assert(std::convertible_to<converting_from_nontemporary,       pak::variant<const int &, char>>);
    static_assert(std::assignable_from<pak::variant<const int &, char> &, converting_from_nontemporary>);

    static_assert(not std::convertible_to<converting_from_temporary,                 pak::variant<const int &, const int &>>);
    static_assert(not std::assignable_from<pak::variant<const int &, const int &> &, converting_from_temporary>);

    static_assert(not std::convertible_to<converting_from_nontemporary,              pak::variant<const int &, const int &>>);
    static_assert(not std::assignable_from<pak::variant<const int &, const int &> &, converting_from_nontemporary>);

    static_assert(std::convertible_to<converting_from_temporary,         pak::variant<const int &, int>>);
    static_assert(std::assignable_from<pak::variant<const int &, int> &, converting_from_temporary>);

    static_assert(not std::convertible_to<converting_from_nontemporary,      pak::variant<const int &, int>>);
    static_assert(not std::assignable_from<pak::variant<const int &, int> &, converting_from_nontemporary>);
}

[[=pak::test]]
constexpr auto test_default_construct() -> void {
    struct deleted_default_constructor {
        deleted_default_constructor() = delete;
    };

    static_assert(not std::is_default_constructible_v<pak::variant<deleted_default_constructor>>);
    static_assert(not std::is_default_constructible_v<pak::variant<deleted_default_constructor, int>>);

    static_assert(not std::is_default_constructible_v<pak::variant<int &>>);
    static_assert(not std::is_default_constructible_v<pak::variant<int &, int>>);

    const pak::variant<int> single;

    pak::expect(single.index() == 0);
    pak::expect(single.get_unchecked(pak::index<0>) == 0);

    const pak::variant<int, char> multi;

    pak::expect(multi.index() == 0);
    pak::expect(multi.get_unchecked(pak::index<0>) == 0);

    const pak::variant<> empty;

    (void) empty;
}

[[=pak::test]]
constexpr auto test_in_place_index() -> void {
    const auto single = pak::variant<int>(std::in_place_index<0>, 42);

    pak::expect(single.index() == 0);
    pak::expect(single.get_unchecked(pak::index<0>) == 42);

    static_assert(not std::constructible_from<pak::variant<int>, std::in_place_index_t<1>>);

    const auto multi = pak::variant<int, char>(std::in_place_index<1>, 'a');

    pak::expect(multi.index() == 1);
    pak::expect(multi.get_unchecked(pak::index<1>) == 'a');

    static_assert(not std::constructible_from<pak::variant<int, char>, std::in_place_index_t<2>>);
}

struct initializer_list_constructor {
    std::vector<int> list;
    int tail;
};

[[=pak::test]]
constexpr auto test_in_place_index_initializer_list() -> void {
    const auto single = pak::variant<initializer_list_constructor>(
        std::in_place_index<0>, {1, 2, 3}, 4
    );

    pak::expect(single.index() == 0);

    const auto &single_list = single.get_unchecked(pak::index<0>).list;

    pak::expect(single_list.size() == 3);

    pak::expect(single_list[0] == 1);
    pak::expect(single_list[1] == 2);
    pak::expect(single_list[2] == 3);

    pak::expect(single.get_unchecked(pak::index<0>).tail == 4);

    const auto multi = pak::variant<int, initializer_list_constructor>(
        std::in_place_index<1>, {1, 2, 3}, 4
    );

    pak::expect(multi.index() == 1);

    const auto &multi_list = multi.get_unchecked(pak::index<1>).list;

    pak::expect(multi_list.size() == 3);

    pak::expect(multi_list[0] == 1);
    pak::expect(multi_list[1] == 2);
    pak::expect(multi_list[2] == 3);

    pak::expect(multi.get_unchecked(pak::index<1>).tail == 4);
}

[[=pak::test]]
constexpr auto test_in_place_index_reference() -> void {
    int value = 42;

    const auto single = pak::variant<int &>(
        std::in_place_index<0>, value
    );

    pak::expect(single.index() == 0);
    pak::expect(&single.get_unchecked(pak::index<0>) == &value);

    static_assert(not std::constructible_from<
        pak::variant<int &>, std::in_place_index_t<0>, converting_from_temporary
    >);

    const auto multi = pak::variant<char, int &>(
        std::in_place_index<1>, value
    );

    pak::expect(multi.index() == 1);
    pak::expect(&multi.get_unchecked(pak::index<1>) == &value);

    static_assert(not std::constructible_from<
        pak::variant<char, int &>, std::in_place_index_t<1>, converting_from_temporary
    >);
}

[[=pak::test]]
constexpr auto test_in_place_type() -> void {
    const auto single = pak::variant<int>(std::in_place_type<int>, 42);

    pak::expect(single.index() == 0);
    pak::expect(single.get_unchecked(pak::index<0>) == 42);

    static_assert(not std::constructible_from<pak::variant<int>, std::in_place_type_t<char>>);

    const auto multi = pak::variant<int, char>(std::in_place_type<char>, 'a');

    pak::expect(multi.index() == 1);
    pak::expect(multi.get_unchecked(pak::index<1>) == 'a');

    static_assert(not std::constructible_from<pak::variant<int, char>, std::in_place_type_t<short>>);

    static_assert(not std::constructible_from<pak::variant<int, int>, std::in_place_type_t<int>>);
    static_assert(std::constructible_from<pak::variant<int, int, char>, std::in_place_type_t<char>>);
}

[[=pak::test]]
constexpr auto test_in_place_type_initializer_list() -> void {
    const auto single = pak::variant<initializer_list_constructor>(
        std::in_place_type<initializer_list_constructor>, {1, 2, 3}, 4
    );

    pak::expect(single.index() == 0);

    const auto &single_list = single.get_unchecked(pak::index<0>).list;

    pak::expect(single_list.size() == 3);

    pak::expect(single_list[0] == 1);
    pak::expect(single_list[1] == 2);
    pak::expect(single_list[2] == 3);

    const auto multi = pak::variant<int, initializer_list_constructor>(
        std::in_place_type<initializer_list_constructor>, {1, 2, 3}, 4
    );

    pak::expect(multi.index() == 1);

    const auto &multi_list = multi.get_unchecked(pak::index<1>).list;

    pak::expect(multi_list.size() == 3);

    pak::expect(multi_list[0] == 1);
    pak::expect(multi_list[1] == 2);
    pak::expect(multi_list[2] == 3);

    pak::expect(multi.get_unchecked(pak::index<1>).tail == 4);
}

[[=pak::test]]
constexpr auto test_in_place_type_reference() -> void {
    int value = 42;

    const auto single = pak::variant<int &>(
        std::in_place_type<int &>, value
    );

    pak::expect(single.index() == 0);
    pak::expect(&single.get_unchecked(pak::index<0>) == &value);

    static_assert(not std::constructible_from<
        pak::variant<int &>, std::in_place_type_t<int &>, converting_from_temporary
    >);

    const auto multi = pak::variant<char, int &>(
        std::in_place_type<int &>, value
    );

    pak::expect(multi.index() == 1);
    pak::expect(&multi.get_unchecked(pak::index<1>) == &value);

    static_assert(not std::constructible_from<
        pak::variant<char, int &>, std::in_place_type_t<int &>, converting_from_temporary
    >);
}

[[=pak::test]]
constexpr auto test_conversion_index() -> void {
    using single_t = pak::variant<int>;

    static_assert(single_t::has_conversion_index(^^int));
    static_assert(single_t::conversion_index_of(^^int) == 0);

    static_assert(single_t::has_conversion_index(^^short));
    static_assert(single_t::conversion_index_of(^^short) == 0);

    static_assert(not single_t::has_conversion_index(^^int *));

    static_assert(not single_t::has_conversion_index(^^unsigned int));

    using single_ref_t = pak::variant<const int &>;

    static_assert(single_ref_t::has_conversion_index(^^converting_from_nontemporary));
    static_assert(single_ref_t::conversion_index_of(^^converting_from_nontemporary) == 0);

    static_assert(not single_ref_t::has_conversion_index(^^converting_from_temporary));

    using multi_t = pak::variant<int, char>;

    static_assert(multi_t::has_conversion_index(^^int));
    static_assert(multi_t::conversion_index_of(^^int) == 0);

    static_assert(multi_t::has_conversion_index(^^char));
    static_assert(multi_t::conversion_index_of(^^char) == 1);

    static_assert(multi_t::has_conversion_index(^^short));
    static_assert(multi_t::conversion_index_of(^^short) == 0);

    static_assert(not multi_t::has_conversion_index(^^int *));

    static_assert(not multi_t::has_conversion_index(^^unsigned int));

    using multi_ref_t = pak::variant<char, const int &>;

    static_assert(multi_ref_t::has_conversion_index(^^converting_from_nontemporary));
    static_assert(multi_ref_t::conversion_index_of(^^converting_from_nontemporary) == 1);

    static_assert(not multi_ref_t::has_conversion_index(^^converting_from_temporary));

    static_assert(multi_ref_t::has_conversion_index(^^char));
    static_assert(multi_ref_t::conversion_index_of(^^char) == 0);

    using empty_t = pak::variant<>;

    static_assert(not empty_t::has_conversion_index(^^int));
}

[[=pak::test]]
constexpr auto test_converting_constructor() -> void {
    const pak::variant<int> single = 42;

    pak::expect(single.index() == 0);
    pak::expect(single.get_unchecked(pak::index<0>) == 42);

    const pak::variant<int, char> multi = 'a';

    pak::expect(multi.index() == 1);
    pak::expect(multi.get_unchecked(pak::index<1>) == 'a');

    /*
        A 'short' is convertible to a 'char', but only via a
        narrowing conversion, so it should not be considered
        and should instead convert to the 'int' alternative.
    */
    const pak::variant<int, char> multi_from_short = short{42};

    pak::expect(multi_from_short.index() == 0);
    pak::expect(multi_from_short.get_unchecked(pak::index<0>) == 42);
}

[[=pak::test]]
constexpr auto test_copy_constructor() -> void {
    const auto single = pak::variant<nontrivial_copy_constructor>();

    const auto single_copy = single;

    pak::expect(single_copy.index() == 0);

    const auto multi = pak::variant<nontrivial_copy_constructor, int>(42);

    const auto multi_copy = multi;

    pak::expect(multi_copy.index() == 1);
    pak::expect(multi_copy.get_unchecked(pak::index<1>) == 42);

    const auto empty = pak::variant<>();

    const auto empty_copy = empty;
}

[[=pak::test]]
constexpr auto test_move_constructor() -> void {
    auto single = pak::variant<nontrivial_move_constructor>();

    const auto single_move = std::move(single);

    pak::expect(single_move.index() == 0);

    auto multi = pak::variant<nontrivial_move_constructor, int>(42);

    const auto multi_move = std::move(multi);

    pak::expect(multi_move.index() == 1);
    pak::expect(multi_move.get_unchecked(pak::index<1>) == 42);

    auto empty = pak::variant<>();

    const auto empty_move = std::move(empty);
}

[[=pak::test]]
constexpr auto test_copy_assignment() -> void {
    const auto single_source = pak::variant<nontrivial_copy_assignment>();

    auto single_copy = pak::variant<nontrivial_copy_assignment>();

    single_copy = single_source;

    pak::expect(single_copy.index() == 0);

    const auto multi_source = pak::variant<nontrivial_copy_assignment, int>(42);

    auto multi_copy = pak::variant<nontrivial_copy_assignment, int>();

    /* Assign with a different alternative. */
    multi_copy = multi_source;

    pak::expect(multi_copy.index() == 1);
    pak::expect(multi_copy.get_unchecked(pak::index<1>) == 42);

    /* Assign with the same alternative. */
    multi_copy = multi_source;

    pak::expect(multi_copy.index() == 1);
    pak::expect(multi_copy.get_unchecked(pak::index<1>) == 42);

    const auto empty_source = pak::variant<>();

    auto empty_copy = pak::variant<>();

    empty_copy = empty_source;
}

[[=pak::test]]
constexpr auto test_move_assignment() -> void {
    auto single_source = pak::variant<nontrivial_move_assignment>();

    auto single_move = pak::variant<nontrivial_move_assignment>();

    single_move = std::move(single_source);

    pak::expect(single_move.index() == 0);

    auto multi_source = pak::variant<nontrivial_move_assignment, int>(42);

    auto multi_move = pak::variant<nontrivial_move_assignment, int>();

    /* Assign with a different alternative. */
    multi_move = std::move(multi_source);

    pak::expect(multi_move.index() == 1);
    pak::expect(multi_move.get_unchecked(pak::index<1>) == 42);

    /* Assign with the same alternative. */
    multi_move = std::move(multi_source);

    pak::expect(multi_move.index() == 1);
    pak::expect(multi_move.get_unchecked(pak::index<1>) == 42);

    auto empty_source = pak::variant<>();

    auto empty_move = pak::variant<>();

    empty_move = std::move(empty_source);
}

#if defined(__cpp_exceptions)

[[=pak::test]]
constexpr auto test_throwing_move_assignment() -> void {
    auto multi = pak::variant<int, throwing_move_constructor>(42);

    int thrown_value = -1;
    try {
        multi = throwing_move_constructor();
    } catch (const int &error) {
        thrown_value = error;
    }

    /* The exception from the assignment will propagate through. */
    pak::expect(thrown_value == 666);

    /*
        When a throw occurs during type-hopping,
        the previously-held value is retained.
    */
    pak::expect(multi.index() == 0);
    pak::expect(multi.get_unchecked(pak::index<0>) == 42);
}

#endif

[[=pak::test]]
constexpr auto test_converting_assignment() -> void {
    auto single = pak::variant<int>(42);

    single = 666;

    pak::expect(single.index() == 0);
    pak::expect(single.get_unchecked(pak::index<0>) == 666);

    auto multi = pak::variant<int, char>(42);

    /* Assign with the same alternative. */
    multi = 666;

    pak::expect(multi.index() == 0);
    pak::expect(multi.get_unchecked(pak::index<0>) == 666);

    /* Assign with a different alternative. */
    multi = 'a';

    pak::expect(multi.index() == 1);
    pak::expect(multi.get_unchecked(pak::index<1>) == 'a');

    /*
        A 'short' is convertible to a 'char', but only via a
        narrowing conversion, so it should not be considered
        and should instead convert to the 'int' alternative.
    */
    multi = short{42};

    pak::expect(multi.index() == 0);
    pak::expect(multi.get_unchecked(pak::index<0>) == 42);
}

[[=pak::test]]
constexpr auto test_holds_alternative() -> void {
    const auto single = pak::variant<int>(42);

    pak::expect(single.holds_alternative(pak::type<int>));

    const auto multi = pak::variant<int, char>('a');

    pak::expect(multi.holds_alternative(pak::type<char>));
}

[[=pak::test]]
constexpr auto test_get_unchecked_index() -> void {
    using single_t = pak::variant<int>;

    static_assert(std::same_as<
        decltype(std::declval<single_t &>().get_unchecked(pak::index<0>)),
        int &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_t &>().get_unchecked(pak::index<0>)),
        const int &
    >);

    static_assert(std::same_as<
        decltype(std::declval<single_t &&>().get_unchecked(pak::index<0>)),
        int &&
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_t &&>().get_unchecked(pak::index<0>)),
        const int &&
    >);

    single_t single = 42;

    pak::expect(single.get_unchecked(pak::index<0>) == 42);
    pak::expect(std::as_const(single).get_unchecked(pak::index<0>) == 42);
    pak::expect(std::move(single).get_unchecked(pak::index<0>) == 42);
    pak::expect(std::move(std::as_const(single)).get_unchecked(pak::index<0>) == 42);

    using single_ref_t = pak::variant<int &>;

    static_assert(std::same_as<
        decltype(std::declval<single_ref_t &>().get_unchecked(pak::index<0>)),
        int &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_ref_t &>().get_unchecked(pak::index<0>)),
        int &
    >);

    static_assert(std::same_as<
        decltype(std::declval<single_ref_t &&>().get_unchecked(pak::index<0>)),
        int &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_ref_t &&>().get_unchecked(pak::index<0>)),
        int &
    >);

    int single_value = 42;

    single_ref_t single_ref = single_value;

    pak::expect(&single_ref.get_unchecked(pak::index<0>) == &single_value);
    pak::expect(&std::as_const(single_ref).get_unchecked(pak::index<0>) == &single_value);
    pak::expect(&std::move(single_ref).get_unchecked(pak::index<0>) == &single_value);
    pak::expect(&std::move(std::as_const(single_ref)).get_unchecked(pak::index<0>) == &single_value);

    using single_const_ref_t = pak::variant<const int &>;

    static_assert(std::same_as<
        decltype(std::declval<single_const_ref_t &>().get_unchecked(pak::index<0>)),
        const int &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_const_ref_t &>().get_unchecked(pak::index<0>)),
        const int &
    >);

    static_assert(std::same_as<
        decltype(std::declval<single_const_ref_t &&>().get_unchecked(pak::index<0>)),
        const int &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_const_ref_t &&>().get_unchecked(pak::index<0>)),
        const int &
    >);

    single_const_ref_t single_const_ref = single_value;

    pak::expect(&single_const_ref.get_unchecked(pak::index<0>) == &single_value);
    pak::expect(&std::as_const(single_const_ref).get_unchecked(pak::index<0>) == &single_value);
    pak::expect(&std::move(single_const_ref).get_unchecked(pak::index<0>) == &single_value);
    pak::expect(&std::move(std::as_const(single_const_ref)).get_unchecked(pak::index<0>) == &single_value);

    using multi_t = pak::variant<int, char>;

    static_assert(std::same_as<
        decltype(std::declval<multi_t &>().get_unchecked(pak::index<1>)),
        char &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_t &>().get_unchecked(pak::index<1>)),
        const char &
    >);

    static_assert(std::same_as<
        decltype(std::declval<multi_t &&>().get_unchecked(pak::index<1>)),
        char &&
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_t &&>().get_unchecked(pak::index<1>)),
        const char &&
    >);

    multi_t multi = 'a';

    pak::expect(multi.get_unchecked(pak::index<1>) == 'a');
    pak::expect(std::as_const(multi).get_unchecked(pak::index<1>) == 'a');
    pak::expect(std::move(multi).get_unchecked(pak::index<1>) == 'a');
    pak::expect(std::move(std::as_const(multi)).get_unchecked(pak::index<1>) == 'a');

    using multi_ref_t = pak::variant<int, char &>;

    static_assert(std::same_as<
        decltype(std::declval<multi_ref_t &>().get_unchecked(pak::index<1>)),
        char &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_ref_t &>().get_unchecked(pak::index<1>)),
        char &
    >);

    static_assert(std::same_as<
        decltype(std::declval<multi_ref_t &&>().get_unchecked(pak::index<1>)),
        char &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_ref_t &&>().get_unchecked(pak::index<1>)),
        char &
    >);

    char multi_value = 'a';

    multi_ref_t multi_ref = multi_value;

    pak::expect(&multi_ref.get_unchecked(pak::index<1>) == &multi_value);
    pak::expect(&std::as_const(multi_ref).get_unchecked(pak::index<1>) == &multi_value);
    pak::expect(&std::move(multi_ref).get_unchecked(pak::index<1>) == &multi_value);
    pak::expect(&std::move(std::as_const(multi_ref)).get_unchecked(pak::index<1>) == &multi_value);

    using multi_const_ref_t = pak::variant<int, const char &>;

    static_assert(std::same_as<
        decltype(std::declval<multi_const_ref_t &>().get_unchecked(pak::index<1>)),
        const char &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_const_ref_t &>().get_unchecked(pak::index<1>)),
        const char &
    >);

    static_assert(std::same_as<
        decltype(std::declval<multi_const_ref_t &&>().get_unchecked(pak::index<1>)),
        const char &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_const_ref_t &&>().get_unchecked(pak::index<1>)),
        const char &
    >);

    multi_const_ref_t multi_const_ref = multi_value;

    pak::expect(&multi_const_ref.get_unchecked(pak::index<1>) == &multi_value);
    pak::expect(&std::as_const(multi_const_ref).get_unchecked(pak::index<1>) == &multi_value);
    pak::expect(&std::move(multi_const_ref).get_unchecked(pak::index<1>) == &multi_value);
    pak::expect(&std::move(std::as_const(multi_const_ref)).get_unchecked(pak::index<1>) == &multi_value);
}

[[=pak::test]]
constexpr auto test_get_unchecked_type() -> void {
    using single_t = pak::variant<int>;

    static_assert(std::same_as<
        decltype(std::declval<single_t &>().get_unchecked(pak::type<int>)),
        int &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_t &>().get_unchecked(pak::type<int>)),
        const int &
    >);

    static_assert(std::same_as<
        decltype(std::declval<single_t &&>().get_unchecked(pak::type<int>)),
        int &&
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_t &&>().get_unchecked(pak::type<int>)),
        const int &&
    >);

    single_t single = 42;

    pak::expect(single.get_unchecked(pak::type<int>) == 42);
    pak::expect(std::as_const(single).get_unchecked(pak::type<int>) == 42);
    pak::expect(std::move(single).get_unchecked(pak::type<int>) == 42);
    pak::expect(std::move(std::as_const(single)).get_unchecked(pak::type<int>) == 42);

    using single_ref_t = pak::variant<int &>;

    static_assert(std::same_as<
        decltype(std::declval<single_ref_t &>().get_unchecked(pak::type<int &>)),
        int &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_ref_t &>().get_unchecked(pak::type<int &>)),
        int &
    >);

    static_assert(std::same_as<
        decltype(std::declval<single_ref_t &&>().get_unchecked(pak::type<int &>)),
        int &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_ref_t &&>().get_unchecked(pak::type<int &>)),
        int &
    >);

    int single_value = 42;

    single_ref_t single_ref = single_value;

    pak::expect(&single_ref.get_unchecked(pak::type<int &>) == &single_value);
    pak::expect(&std::as_const(single_ref).get_unchecked(pak::type<int &>) == &single_value);
    pak::expect(&std::move(single_ref).get_unchecked(pak::type<int &>) == &single_value);
    pak::expect(&std::move(std::as_const(single_ref)).get_unchecked(pak::type<int &>) == &single_value);

    using single_const_ref_t = pak::variant<const int &>;

    static_assert(std::same_as<
        decltype(std::declval<single_const_ref_t &>().get_unchecked(pak::type<const int &>)),
        const int &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_const_ref_t &>().get_unchecked(pak::type<const int &>)),
        const int &
    >);

    static_assert(std::same_as<
        decltype(std::declval<single_const_ref_t &&>().get_unchecked(pak::type<const int &>)),
        const int &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_const_ref_t &&>().get_unchecked(pak::type<const int &>)),
        const int &
    >);

    single_const_ref_t single_const_ref = single_value;

    pak::expect(&single_const_ref.get_unchecked(pak::type<const int &>) == &single_value);
    pak::expect(&std::as_const(single_const_ref).get_unchecked(pak::type<const int &>) == &single_value);
    pak::expect(&std::move(single_const_ref).get_unchecked(pak::type<const int &>) == &single_value);
    pak::expect(&std::move(std::as_const(single_const_ref)).get_unchecked(pak::type<const int &>) == &single_value);

    using multi_t = pak::variant<int, char>;

    static_assert(std::same_as<
        decltype(std::declval<multi_t &>().get_unchecked(pak::type<char>)),
        char &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_t &>().get_unchecked(pak::type<char>)),
        const char &
    >);

    static_assert(std::same_as<
        decltype(std::declval<multi_t &&>().get_unchecked(pak::type<char>)),
        char &&
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_t &&>().get_unchecked(pak::type<char>)),
        const char &&
    >);

    multi_t multi = 'a';

    pak::expect(multi.get_unchecked(pak::type<char>) == 'a');
    pak::expect(std::as_const(multi).get_unchecked(pak::type<char>) == 'a');
    pak::expect(std::move(multi).get_unchecked(pak::type<char>) == 'a');
    pak::expect(std::move(std::as_const(multi)).get_unchecked(pak::type<char>) == 'a');

    using multi_ref_t = pak::variant<int, char &>;

    static_assert(std::same_as<
        decltype(std::declval<multi_ref_t &>().get_unchecked(pak::type<char &>)),
        char &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_ref_t &>().get_unchecked(pak::type<char &>)),
        char &
    >);

    static_assert(std::same_as<
        decltype(std::declval<multi_ref_t &&>().get_unchecked(pak::type<char &>)),
        char &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_ref_t &&>().get_unchecked(pak::type<char &>)),
        char &
    >);

    char multi_value = 'a';

    multi_ref_t multi_ref = multi_value;

    pak::expect(&multi_ref.get_unchecked(pak::type<char &>) == &multi_value);
    pak::expect(&std::as_const(multi_ref).get_unchecked(pak::type<char &>) == &multi_value);
    pak::expect(&std::move(multi_ref).get_unchecked(pak::type<char &>) == &multi_value);
    pak::expect(&std::move(std::as_const(multi_ref)).get_unchecked(pak::type<char &>) == &multi_value);

    using multi_const_ref_t = pak::variant<int, const char &>;

    static_assert(std::same_as<
        decltype(std::declval<multi_const_ref_t &>().get_unchecked(pak::type<const char &>)),
        const char &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_const_ref_t &>().get_unchecked(pak::type<const char &>)),
        const char &
    >);

    static_assert(std::same_as<
        decltype(std::declval<multi_const_ref_t &&>().get_unchecked(pak::type<const char &>)),
        const char &
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_const_ref_t &&>().get_unchecked(pak::type<const char &>)),
        const char &
    >);

    multi_const_ref_t multi_const_ref = multi_value;

    pak::expect(&multi_const_ref.get_unchecked(pak::type<const char &>) == &multi_value);
    pak::expect(&std::as_const(multi_const_ref).get_unchecked(pak::type<const char &>) == &multi_value);
    pak::expect(&std::move(multi_const_ref).get_unchecked(pak::type<const char &>) == &multi_value);
    pak::expect(&std::move(std::as_const(multi_const_ref)).get_unchecked(pak::type<const char &>) == &multi_value);
}

[[=pak::test]]
constexpr auto test_try_get_index() -> void {
    using single_t = pak::variant<int>;

    static_assert(std::same_as<
        decltype(std::declval<single_t &>().try_get(pak::index<0>)),
        std::optional<int &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_t &>().try_get(pak::index<0>)),
        std::optional<const int &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<single_t &&>().try_get(pak::index<0>)),
        std::optional<int>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_t &&>().try_get(pak::index<0>)),
        std::optional<int>
    >);

    single_t single = 42;

    pak::expect(&single.try_get(pak::index<0>).value() == &single.get_unchecked(pak::index<0>));
    pak::expect(&std::as_const(single).try_get(pak::index<0>).value() == &single.get_unchecked(pak::index<0>));
    pak::expect(std::move(single).try_get(pak::index<0>).value() == 42);
    pak::expect(std::move(std::as_const(single)).try_get(pak::index<0>).value() == 42);

    using single_ref_t = pak::variant<int &>;

    static_assert(std::same_as<
        decltype(std::declval<single_ref_t &>().try_get(pak::index<0>)),
        std::optional<int &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_ref_t &>().try_get(pak::index<0>)),
        std::optional<int &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<single_ref_t &&>().try_get(pak::index<0>)),
        std::optional<int &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_ref_t &&>().try_get(pak::index<0>)),
        std::optional<int &>
    >);

    int single_value = 42;

    single_ref_t single_ref = single_value;

    pak::expect(&single_ref.try_get(pak::index<0>).value() == &single_value);
    pak::expect(&std::as_const(single_ref).try_get(pak::index<0>).value() == &single_value);
    pak::expect(&std::move(single_ref).try_get(pak::index<0>).value() == &single_value);
    pak::expect(&std::move(std::as_const(single_ref)).try_get(pak::index<0>).value() == &single_value);

    using single_const_ref_t = pak::variant<const int &>;

    static_assert(std::same_as<
        decltype(std::declval<single_const_ref_t &>().try_get(pak::index<0>)),
        std::optional<const int &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_const_ref_t &>().try_get(pak::index<0>)),
        std::optional<const int &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<single_const_ref_t &&>().try_get(pak::index<0>)),
        std::optional<const int &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_const_ref_t &&>().try_get(pak::index<0>)),
        std::optional<const int &>
    >);

    single_const_ref_t single_const_ref = single_value;

    pak::expect(&single_const_ref.try_get(pak::index<0>).value() == &single_value);
    pak::expect(&std::as_const(single_const_ref).try_get(pak::index<0>).value() == &single_value);
    pak::expect(&std::move(single_const_ref).try_get(pak::index<0>).value() == &single_value);
    pak::expect(&std::move(std::as_const(single_const_ref)).try_get(pak::index<0>).value() == &single_value);

    using multi_t = pak::variant<int, char>;

    static_assert(std::same_as<
        decltype(std::declval<multi_t &>().try_get(pak::index<1>)),
        std::optional<char &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_t &>().try_get(pak::index<1>)),
        std::optional<const char &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<multi_t &&>().try_get(pak::index<1>)),
        std::optional<char>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_t &&>().try_get(pak::index<1>)),
        std::optional<char>
    >);

    multi_t multi = 'a';

    pak::expect(&multi.try_get(pak::index<1>).value() == &multi.get_unchecked(pak::index<1>));
    pak::expect(&std::as_const(multi).try_get(pak::index<1>).value() == &multi.get_unchecked(pak::index<1>));
    pak::expect(std::move(multi).try_get(pak::index<1>).value() == 'a');
    pak::expect(std::move(std::as_const(multi)).try_get(pak::index<1>) == 'a');

    using multi_ref_t = pak::variant<int, char &>;

    static_assert(std::same_as<
        decltype(std::declval<multi_ref_t &>().try_get(pak::index<1>)),
        std::optional<char &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_ref_t &>().try_get(pak::index<1>)),
        std::optional<char &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<multi_ref_t &&>().try_get(pak::index<1>)),
        std::optional<char &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_ref_t &&>().try_get(pak::index<1>)),
        std::optional<char &>
    >);

    char multi_value = 'a';

    multi_ref_t multi_ref = multi_value;

    pak::expect(&multi_ref.try_get(pak::index<1>).value() == &multi_value);
    pak::expect(&std::as_const(multi_ref).try_get(pak::index<1>).value() == &multi_value);
    pak::expect(&std::move(multi_ref).try_get(pak::index<1>).value() == &multi_value);
    pak::expect(&std::move(std::as_const(multi_ref)).try_get(pak::index<1>).value() == &multi_value);

    using multi_const_ref_t = pak::variant<int, const char &>;

    static_assert(std::same_as<
        decltype(std::declval<multi_const_ref_t &>().try_get(pak::index<1>)),
        std::optional<const char &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_const_ref_t &>().try_get(pak::index<1>)),
        std::optional<const char &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<multi_const_ref_t &&>().try_get(pak::index<1>)),
        std::optional<const char &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_const_ref_t &&>().try_get(pak::index<1>)),
        std::optional<const char &>
    >);

    multi_const_ref_t multi_const_ref = multi_value;

    pak::expect(&multi_const_ref.try_get(pak::index<1>).value() == &multi_value);
    pak::expect(&std::as_const(multi_const_ref).try_get(pak::index<1>).value() == &multi_value);
    pak::expect(&std::move(multi_const_ref).try_get(pak::index<1>).value() == &multi_value);
    pak::expect(&std::move(std::as_const(multi_const_ref)).try_get(pak::index<1>).value() == &multi_value);
}

[[=pak::test]]
constexpr auto test_try_get_type() -> void {
    using single_t = pak::variant<int>;

    static_assert(std::same_as<
        decltype(std::declval<single_t &>().try_get(pak::type<int>)),
        std::optional<int &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_t &>().try_get(pak::type<int>)),
        std::optional<const int &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<single_t &&>().try_get(pak::type<int>)),
        std::optional<int>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_t &&>().try_get(pak::type<int>)),
        std::optional<int>
    >);

    single_t single = 42;

    pak::expect(&single.try_get(pak::type<int>).value() == &single.get_unchecked(pak::type<int>));
    pak::expect(&std::as_const(single).try_get(pak::type<int>).value() == &single.get_unchecked(pak::type<int>));
    pak::expect(std::move(single).try_get(pak::type<int>).value() == 42);
    pak::expect(std::move(std::as_const(single)).try_get(pak::type<int>).value() == 42);

    using single_ref_t = pak::variant<int &>;

    static_assert(std::same_as<
        decltype(std::declval<single_ref_t &>().try_get(pak::type<int &>)),
        std::optional<int &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_ref_t &>().try_get(pak::type<int &>)),
        std::optional<int &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<single_ref_t &&>().try_get(pak::type<int &>)),
        std::optional<int &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_ref_t &&>().try_get(pak::type<int &>)),
        std::optional<int &>
    >);

    int single_value = 42;

    single_ref_t single_ref = single_value;

    pak::expect(&single_ref.try_get(pak::type<int &>).value() == &single_value);
    pak::expect(&std::as_const(single_ref).try_get(pak::type<int &>).value() == &single_value);
    pak::expect(&std::move(single_ref).try_get(pak::type<int &>).value() == &single_value);
    pak::expect(&std::move(std::as_const(single_ref)).try_get(pak::type<int &>).value() == &single_value);

    using single_const_ref_t = pak::variant<const int &>;

    static_assert(std::same_as<
        decltype(std::declval<single_const_ref_t &>().try_get(pak::type<const int &>)),
        std::optional<const int &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_const_ref_t &>().try_get(pak::type<const int &>)),
        std::optional<const int &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<single_const_ref_t &&>().try_get(pak::type<const int &>)),
        std::optional<const int &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const single_const_ref_t &&>().try_get(pak::type<const int &>)),
        std::optional<const int &>
    >);

    single_const_ref_t single_const_ref = single_value;

    pak::expect(&single_const_ref.try_get(pak::type<const int &>).value() == &single_value);
    pak::expect(&std::as_const(single_const_ref).try_get(pak::type<const int &>).value() == &single_value);
    pak::expect(&std::move(single_const_ref).try_get(pak::type<const int &>).value() == &single_value);
    pak::expect(&std::move(std::as_const(single_const_ref)).try_get(pak::type<const int &>).value() == &single_value);

    using multi_t = pak::variant<int, char>;

    static_assert(std::same_as<
        decltype(std::declval<multi_t &>().try_get(pak::type<char>)),
        std::optional<char &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_t &>().try_get(pak::type<char>)),
        std::optional<const char &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<multi_t &&>().try_get(pak::type<char>)),
        std::optional<char>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_t &&>().try_get(pak::type<char>)),
        std::optional<char>
    >);

    multi_t multi = 'a';

    pak::expect(&multi.try_get(pak::type<char>).value() == &multi.get_unchecked(pak::type<char>));
    pak::expect(&std::as_const(multi).try_get(pak::type<char>).value() == &multi.get_unchecked(pak::type<char>));
    pak::expect(std::move(multi).try_get(pak::type<char>).value() == 'a');
    pak::expect(std::move(std::as_const(multi)).try_get(pak::type<char>).value() == 'a');

    using multi_ref_t = pak::variant<int, char &>;

    static_assert(std::same_as<
        decltype(std::declval<multi_ref_t &>().try_get(pak::type<char &>)),
        std::optional<char &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_ref_t &>().try_get(pak::type<char &>)),
        std::optional<char &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<multi_ref_t &&>().try_get(pak::type<char &>)),
        std::optional<char &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_ref_t &&>().try_get(pak::type<char &>)),
        std::optional<char &>
    >);

    char multi_value = 'a';

    multi_ref_t multi_ref = multi_value;

    pak::expect(&multi_ref.try_get(pak::type<char &>).value() == &multi_value);
    pak::expect(&std::as_const(multi_ref).try_get(pak::type<char &>).value() == &multi_value);
    pak::expect(&std::move(multi_ref).try_get(pak::type<char &>).value() == &multi_value);
    pak::expect(&std::move(std::as_const(multi_ref)).try_get(pak::type<char &>).value() == &multi_value);

    using multi_const_ref_t = pak::variant<int, const char &>;

    static_assert(std::same_as<
        decltype(std::declval<multi_const_ref_t &>().try_get(pak::type<const char &>)),
        std::optional<const char &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_const_ref_t &>().try_get(pak::type<const char &>)),
        std::optional<const char &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<multi_const_ref_t &&>().try_get(pak::type<const char &>)),
        std::optional<const char &>
    >);

    static_assert(std::same_as<
        decltype(std::declval<const multi_const_ref_t &&>().try_get(pak::type<const char &>)),
        std::optional<const char &>
    >);

    multi_const_ref_t multi_const_ref = multi_value;

    pak::expect(&multi_const_ref.try_get(pak::type<const char &>).value() == &multi_value);
    pak::expect(&std::as_const(multi_const_ref).try_get(pak::type<const char &>).value() == &multi_value);
    pak::expect(&std::move(multi_const_ref).try_get(pak::type<const char &>).value() == &multi_value);
    pak::expect(&std::move(std::as_const(multi_const_ref)).try_get(pak::type<const char &>).value() == &multi_value);
}

[[=pak::test]]
constexpr auto test_visit_index() -> void {
    const auto single = pak::variant<int>(42);

    const auto single_index = single.visit_index([](auto index) -> std::size_t {
        static_assert(template_of(^^decltype(index)) == ^^pak::index_t);

        return index;
    });

    pak::expect(single_index == 0);

    const auto multi = pak::variant<int, char>('a');

    const auto multi_index = multi.visit_index([](auto index) -> std::size_t {
        static_assert(template_of(^^decltype(index)) == ^^pak::index_t);

        return index;
    });

    pak::expect(multi_index == 1);
}

[[=pak::test]]
constexpr auto test_maybe_visit_index() -> void {
    int sentinel = -1;

    const auto single = pak::variant<int>(42);

    single.maybe_visit_index([&](auto index) {
        static_assert(template_of(^^decltype(index)) == ^^pak::index_t);

        sentinel = index;
    });

    pak::expect(sentinel == 0);

    const auto multi = pak::variant<int, char>('a');

    multi.maybe_visit_index([&](auto index) {
        static_assert(template_of(^^decltype(index)) == ^^pak::index_t);

        sentinel = index;
    });

    pak::expect(sentinel == 1);

    const auto empty = pak::variant<>();

    empty.maybe_visit_index([&](auto) {
        sentinel = -1;
    });

    /*
        The sentinel should retain its previous
        value because the lambda was not called.
    */
    pak::expect(sentinel == 1);
}

[[=pak::test]]
constexpr auto test_visit() -> void {
    auto single = pak::variant<int>(42);

    auto single_value = single.visit([](auto &&value) {
        static_assert(^^decltype(value) == ^^int &);

        return value;
    });

    pak::expect(single_value == 42);

    single_value = std::as_const(single).visit([](auto &&value) {
        static_assert(^^decltype(value) == ^^const int &);

        return value;
    });

    pak::expect(single_value == 42);

    single_value = std::move(single).visit([](auto &&value) {
        static_assert(^^decltype(value) == ^^int &&);

        return value;
    });

    pak::expect(single_value == 42);

    single_value = std::move(std::as_const(single)).visit([](auto &&value) {
        static_assert(^^decltype(value) == ^^const int &&);

        return value;
    });

    pak::expect(single_value == 42);

    auto single_ref = pak::variant<int &>(single_value);

    const auto *single_address = single_ref.visit([](auto &&value) {
        static_assert(^^decltype(value) == ^^int &);

        return &value;
    });

    pak::expect(single_address == &single_value);

    single_address = std::as_const(single_ref).visit([](auto &&value) {
        static_assert(^^decltype(value) == ^^int &);

        return &value;
    });

    pak::expect(single_address == &single_value);

    single_address = std::move(single_ref).visit([](auto &&value) {
        static_assert(^^decltype(value) == ^^int &);

        return &value;
    });

    pak::expect(single_address == &single_value);

    single_address = std::move(std::as_const(single_ref)).visit([](auto &&value) {
        static_assert(^^decltype(value) == ^^int &);

        return &value;
    });

    pak::expect(single_address == &single_value);

    auto single_const_ref = pak::variant<const int &>(single_value);

    single_address = single_const_ref.visit([](auto &&value) {
        static_assert(^^decltype(value) == ^^const int &);

        return &value;
    });

    pak::expect(single_address == &single_value);

    single_address = std::as_const(single_const_ref).visit([](auto &&value) {
        static_assert(^^decltype(value) == ^^const int &);

        return &value;
    });

    pak::expect(single_address == &single_value);

    single_address = std::move(single_const_ref).visit([](auto &&value) {
        static_assert(^^decltype(value) == ^^const int &);

        return &value;
    });

    pak::expect(single_address == &single_value);

    single_address = std::move(std::as_const(single_const_ref)).visit([](auto &&value) {
        static_assert(^^decltype(value) == ^^const int &);

        return &value;
    });

    pak::expect(single_address == &single_value);

    auto multi = pak::variant<int, char>('a');

    auto multi_value = multi.visit([](auto &&value) {
        if constexpr (^^decltype(value) == ^^char &) {
            return value;
        } else {
            static_assert(^^decltype(value) == ^^int &);

            return 'b';
        }
    });

    pak::expect(multi_value == 'a');

    multi_value = std::as_const(multi).visit([](auto &&value) {
        if constexpr (^^decltype(value) == ^^const char &) {
            return value;
        } else {
            static_assert(^^decltype(value) == ^^const int &);

            return 'b';
        }
    });

    pak::expect(multi_value == 'a');

    multi_value = std::move(multi).visit([](auto &&value) {
        if constexpr (^^decltype(value) == ^^char &&) {
            return value;
        } else {
            static_assert(^^decltype(value) == ^^int &&);

            return 'b';
        }
    });

    pak::expect(multi_value == 'a');

    multi_value = std::move(std::as_const(multi)).visit([](auto &&value) {
        if constexpr (^^decltype(value) == ^^const char &&) {
            return value;
        } else {
            static_assert(^^decltype(value) == ^^const int &&);

            return 'b';
        }
    });

    pak::expect(multi_value == 'a');

    auto multi_ref = pak::variant<int, char &>(multi_value);

    auto multi_address = multi_ref.visit([](auto &&value) -> const char * {
        if constexpr (^^decltype(value) == ^^char &) {
            return &value;
        } else {
            static_assert(^^decltype(value) == ^^int &);

            return nullptr;
        }
    });

    pak::expect(multi_address == &multi_value);

    multi_address = std::as_const(multi_ref).visit([](auto &&value) -> const char * {
        if constexpr (^^decltype(value) == ^^char &) {
            return &value;
        } else {
            static_assert(^^decltype(value) == ^^const int &);

            return nullptr;
        }
    });

    pak::expect(multi_address == &multi_value);

    multi_address = std::move(multi_ref).visit([](auto &&value) -> const char * {
        if constexpr (^^decltype(value) == ^^char &) {
            return &value;
        } else {
            static_assert(^^decltype(value) == ^^int &&);

            return nullptr;
        }
    });

    pak::expect(multi_address == &multi_value);

    multi_address = std::move(std::as_const(multi_ref)).visit([](auto &&value) -> const char * {
        if constexpr (^^decltype(value) == ^^char &) {
            return &value;
        } else {
            static_assert(^^decltype(value) == ^^const int &&);

            return nullptr;
        }
    });

    pak::expect(multi_address == &multi_value);

    auto multi_const_ref = pak::variant<int, const char &>(multi_value);

    multi_address = multi_const_ref.visit([](auto &&value) -> const char * {
        if constexpr (^^decltype(value) == ^^const char &) {
            return &value;
        } else {
            static_assert(^^decltype(value) == ^^int &);

            return nullptr;
        }
    });

    pak::expect(multi_address == &multi_value);

    multi_address = std::as_const(multi_const_ref).visit([](auto &&value) -> const char * {
        if constexpr (^^decltype(value) == ^^const char &) {
            return &value;
        } else {
            static_assert(^^decltype(value) == ^^const int &);

            return nullptr;
        }
    });

    pak::expect(multi_address == &multi_value);

    multi_address = std::move(multi_const_ref).visit([](auto &&value) -> const char * {
        if constexpr (^^decltype(value) == ^^const char &) {
            return &value;
        } else {
            static_assert(^^decltype(value) == ^^int &&);

            return nullptr;
        }
    });

    pak::expect(multi_address == &multi_value);

    multi_address = std::move(std::as_const(multi_const_ref)).visit([](auto &&value) -> const char * {
        if constexpr (^^decltype(value) == ^^const char &) {
            return &value;
        } else {
            static_assert(^^decltype(value) == ^^const int &&);

            return nullptr;
        }
    });

    pak::expect(multi_address == &multi_value);
}

[[=pak::test]]
constexpr auto test_maybe_visit() -> void {
    auto single = pak::variant<int>(42);

    int single_value = -1;

    single.maybe_visit([&](auto &&value) {
        static_assert(^^decltype(value) == ^^int &);

        single_value = value + 0;
    });

    pak::expect(single_value == 42);

    std::as_const(single).maybe_visit([&](auto &&value) {
        static_assert(^^decltype(value) == ^^const int &);

        single_value = value + 1;
    });

    pak::expect(single_value == 43);

    std::move(single).maybe_visit([&](auto &&value) {
        static_assert(^^decltype(value) == ^^int &&);

        single_value = value + 2;
    });

    pak::expect(single_value == 44);

    std::move(std::as_const(single)).maybe_visit([&](auto &&value) {
        static_assert(^^decltype(value) == ^^const int &&);

        single_value = value + 3;
    });

    pak::expect(single_value == 45);

    auto single_ref = pak::variant<int &>(single_value);

    const int *single_address = nullptr;

    single_ref.maybe_visit([&](auto &&value) {
        static_assert(^^decltype(value) == ^^int &);

        single_address = &value;
    });

    pak::expect(single_address == &single_value);

    single_address = nullptr;

    std::as_const(single_ref).maybe_visit([&](auto &&value) {
        static_assert(^^decltype(value) == ^^int &);

        single_address = &value;
    });

    pak::expect(single_address == &single_value);

    single_address = nullptr;

    std::move(single_ref).maybe_visit([&](auto &&value) {
        static_assert(^^decltype(value) == ^^int &);

        single_address = &value;
    });

    pak::expect(single_address == &single_value);

    single_address = nullptr;

    std::move(std::as_const(single_ref)).maybe_visit([&](auto &&value) {
        static_assert(^^decltype(value) == ^^int &);

        single_address = &value;
    });

    pak::expect(single_address == &single_value);

    auto single_const_ref = pak::variant<const int &>(single_value);

    single_address = nullptr;

    single_const_ref.maybe_visit([&](auto &&value) {
        static_assert(^^decltype(value) == ^^const int &);

        single_address = &value;
    });

    pak::expect(single_address == &single_value);

    single_address = nullptr;

    std::as_const(single_const_ref).maybe_visit([&](auto &&value) {
        static_assert(^^decltype(value) == ^^const int &);

        single_address = &value;
    });

    pak::expect(single_address == &single_value);

    single_address = nullptr;

    std::move(single_const_ref).maybe_visit([&](auto &&value) {
        static_assert(^^decltype(value) == ^^const int &);

        single_address = &value;
    });

    pak::expect(single_address == &single_value);

    single_address = nullptr;

    std::move(std::as_const(single_const_ref)).maybe_visit([&](auto &&value) {
        static_assert(^^decltype(value) == ^^const int &);

        single_address = &value;
    });

    pak::expect(single_address == &single_value);

    auto multi = pak::variant<int, char>('a');

    char multi_value = 0;

    multi.maybe_visit([&](auto &&value) {
        if constexpr (^^decltype(value) == ^^char &) {
            multi_value = value;
        } else {
            static_assert(^^decltype(value) == ^^int &);

            multi_value = 'b';
        }
    });

    pak::expect(multi_value == 'a');

    multi_value = 0;

    std::as_const(multi).maybe_visit([&](auto &&value) {
        if constexpr (^^decltype(value) == ^^const char &) {
            multi_value = value;
        } else {
            static_assert(^^decltype(value) == ^^const int &);

            multi_value = 'b';
        }
    });

    pak::expect(multi_value == 'a');

    multi_value = 0;

    std::move(multi).maybe_visit([&](auto &&value) {
        if constexpr (^^decltype(value) == ^^char &&) {
            multi_value = value;
        } else {
            static_assert(^^decltype(value) == ^^int &&);

            multi_value = 'b';
        }
    });

    pak::expect(multi_value == 'a');

    multi_value = 0;

    std::move(std::as_const(multi)).maybe_visit([&](auto &&value) {
        if constexpr (^^decltype(value) == ^^const char &&) {
            multi_value = value;
        } else {
            static_assert(^^decltype(value) == ^^const int &&);

            multi_value = 'b';
        }
    });

    pak::expect(multi_value == 'a');

    auto multi_ref = pak::variant<int, char &>(multi_value);

    const char *multi_address = nullptr;

    multi_ref.maybe_visit([&](auto &&value) {
        if constexpr (^^decltype(value) == ^^char &) {
            multi_address = &value;
        } else {
            static_assert(^^decltype(value) == ^^int &);
        }
    });

    pak::expect(multi_address == &multi_value);

    multi_address = nullptr;

    std::as_const(multi_ref).maybe_visit([&](auto &&value) {
        if constexpr (^^decltype(value) == ^^char &) {
            multi_address = &value;
        } else {
            static_assert(^^decltype(value) == ^^const int &);
        }
    });

    pak::expect(multi_address == &multi_value);

    multi_address = nullptr;

    std::move(multi_ref).maybe_visit([&](auto &&value) {
        if constexpr (^^decltype(value) == ^^char &) {
            multi_address = &value;
        } else {
            static_assert(^^decltype(value) == ^^int &&);
        }
    });

    pak::expect(multi_address == &multi_value);

    multi_address = nullptr;

    std::move(std::as_const(multi_ref)).maybe_visit([&](auto &&value) {
        if constexpr (^^decltype(value) == ^^char &) {
            multi_address = &value;
        } else {
            static_assert(^^decltype(value) == ^^const int &&);
        }
    });

    pak::expect(multi_address == &multi_value);

    auto multi_const_ref = pak::variant<int, const char &>(multi_value);

    multi_address = nullptr;

    multi_const_ref.maybe_visit([&](auto &&value) {
        if constexpr (^^decltype(value) == ^^const char &) {
            multi_address = &value;
        } else {
            static_assert(^^decltype(value) == ^^int &);
        }
    });

    pak::expect(multi_address == &multi_value);

    multi_address = nullptr;

    std::as_const(multi_const_ref).maybe_visit([&](auto &&value) {
        if constexpr (^^decltype(value) == ^^const char &) {
            multi_address = &value;
        } else {
            static_assert(^^decltype(value) == ^^const int &);
        }
    });

    pak::expect(multi_address == &multi_value);

    multi_address = nullptr;

    std::move(multi_const_ref).maybe_visit([&](auto &&value) {
        if constexpr (^^decltype(value) == ^^const char &) {
            multi_address = &value;
        } else {
            static_assert(^^decltype(value) == ^^int &&);
        }
    });

    pak::expect(multi_address == &multi_value);

    multi_address = nullptr;

    std::move(std::as_const(multi_const_ref)).maybe_visit([&](auto &&value) {
        if constexpr (^^decltype(value) == ^^const char &) {
            multi_address = &value;
        } else {
            static_assert(^^decltype(value) == ^^const int &&);
        }
    });

    pak::expect(multi_address == &multi_value);

    auto empty = pak::variant<>();

    bool empty_sentinel = false;

    empty.maybe_visit([&](auto &&) {
        empty_sentinel = true;
    });

    pak::expect(not empty_sentinel);

    std::as_const(empty).maybe_visit([&](auto &&) {
        empty_sentinel = true;
    });

    pak::expect(not empty_sentinel);

    std::move(empty).maybe_visit([&](auto &&) {
        empty_sentinel = true;
    });

    pak::expect(not empty_sentinel);

    std::move(std::as_const(empty)).maybe_visit([&](auto &&) {
        empty_sentinel = true;
    });

    pak::expect(not empty_sentinel);
}

[[=pak::test]]
constexpr auto test_emplace_index() -> void {
    auto single = pak::variant<int>(42);

    single.emplace(pak::index<0>, 666);

    pak::expect(single.index() == 0);
    pak::expect(single.get_unchecked(pak::index<0>) == 666);

    single.emplace(pak::index<0>, short{42});

    pak::expect(single.index() == 0);
    pak::expect(single.get_unchecked(pak::index<0>) == 42);

    auto multi = pak::variant<int, char>('a');

    multi.emplace(pak::index<1>, 'b');

    pak::expect(multi.index() == 1);
    pak::expect(multi.get_unchecked(pak::index<1>) == 'b');

    /*
        Narrowing assignments would work, but it gets
        picked up by '-Wconversion', which hits '-Werror'.

        We could disable it for this file, but I don't want to.
    */
    // multi.emplace(pak::index<1>, short{'a'});

    // pak::expect(multi.index() == 1);
    // pak::expect(multi.get_unchecked(pak::index<1>) == 'a');

    multi.emplace(pak::index<0>, 42);

    pak::expect(multi.index() == 0);
    pak::expect(multi.get_unchecked(pak::index<0>) == 42);

    multi.emplace(pak::index<0>, short{666});

    pak::expect(multi.index() == 0);
    pak::expect(multi.get_unchecked(pak::index<0>) == 666);
}

[[=pak::test]]
constexpr auto test_emplace_index_initializer_list() -> void {
    auto single = pak::variant<initializer_list_constructor>();

    single.emplace(pak::index<0>, {1, 2, 3}, 4);

    pak::expect(single.index() == 0);

    const auto single_value = single.get_unchecked(pak::index<0>);

    pak::expect(single_value.list.size() == 3);

    pak::expect(single_value.list[0] == 1);
    pak::expect(single_value.list[1] == 2);
    pak::expect(single_value.list[2] == 3);

    pak::expect(single_value.tail == 4);

    auto multi = pak::variant<int, initializer_list_constructor>();

    multi.emplace(pak::index<1>, {1, 2, 3}, 4);

    pak::expect(multi.index() == 1);

    const auto multi_value = multi.get_unchecked(pak::index<1>);

    pak::expect(multi_value.list.size() == 3);

    pak::expect(multi_value.list[0] == 1);
    pak::expect(multi_value.list[1] == 2);
    pak::expect(multi_value.list[2] == 3);

    pak::expect(multi_value.tail == 4);
}

[[=pak::test]]
constexpr auto test_emplace_index_reference() -> void {
    int value_1 = 42;
    int value_2 = 666;

    auto single = pak::variant<int &>(value_1);

    single.emplace(pak::index<0>, value_2);

    pak::expect(single.index() == 0);
    pak::expect(&single.get_unchecked(pak::index<0>) == &value_2);

    auto multi = pak::variant<char, int &>();

    multi.emplace(pak::index<1>, value_2);

    pak::expect(multi.index() == 1);
    pak::expect(&multi.get_unchecked(pak::index<1>) == &value_2);
}

[[=pak::test]]
constexpr auto test_emplace_type() -> void {
    auto single = pak::variant<int>(42);

    single.emplace(pak::type<int>, 666);

    pak::expect(single.index() == 0);
    pak::expect(single.get_unchecked(pak::index<0>) == 666);

    single.emplace(pak::type<int>, short{42});

    pak::expect(single.index() == 0);
    pak::expect(single.get_unchecked(pak::index<0>) == 42);

    auto multi = pak::variant<int, char>('a');

    multi.emplace(pak::type<char>, 'b');

    pak::expect(multi.index() == 1);
    pak::expect(multi.get_unchecked(pak::index<1>) == 'b');

    /*
        Narrowing assignments would work, but it gets
        picked up by '-Wconversion', which hits '-Werror'.

        We could disable it for this file, but I don't want to.
    */
    // multi.emplace(pak::type<char>, short{'a'});

    // pak::expect(multi.index() == 1);
    // pak::expect(multi.get_unchecked(pak::index<1>) == 'a');

    multi.emplace(pak::type<int>, 42);

    pak::expect(multi.index() == 0);
    pak::expect(multi.get_unchecked(pak::index<0>) == 42);

    multi.emplace(pak::type<int>, short{666});

    pak::expect(multi.index() == 0);
    pak::expect(multi.get_unchecked(pak::index<0>) == 666);
}

[[=pak::test]]
constexpr auto test_emplace_type_initializer_list() -> void {
    auto single = pak::variant<initializer_list_constructor>();

    single.emplace(pak::type<initializer_list_constructor>, {1, 2, 3}, 4);

    pak::expect(single.index() == 0);

    const auto single_value = single.get_unchecked(pak::index<0>);

    pak::expect(single_value.list.size() == 3);

    pak::expect(single_value.list[0] == 1);
    pak::expect(single_value.list[1] == 2);
    pak::expect(single_value.list[2] == 3);

    pak::expect(single_value.tail == 4);

    auto multi = pak::variant<int, initializer_list_constructor>();

    multi.emplace(pak::type<initializer_list_constructor>, {1, 2, 3}, 4);

    pak::expect(multi.index() == 1);

    const auto multi_value = multi.get_unchecked(pak::index<1>);

    pak::expect(multi_value.list.size() == 3);

    pak::expect(multi_value.list[0] == 1);
    pak::expect(multi_value.list[1] == 2);
    pak::expect(multi_value.list[2] == 3);

    pak::expect(multi_value.tail == 4);
}

[[=pak::test]]
constexpr auto test_emplace_type_reference() -> void {
    int value_1 = 42;
    int value_2 = 666;

    auto single = pak::variant<int &>(value_1);

    single.emplace(pak::type<int &>, value_2);

    pak::expect(single.index() == 0);
    pak::expect(&single.get_unchecked(pak::index<0>) == &value_2);

    auto multi = pak::variant<char, int &>();

    multi.emplace(pak::type<int &>, value_2);

    pak::expect(multi.index() == 1);
    pak::expect(&multi.get_unchecked(pak::index<1>) == &value_2);
}

[[=pak::test]]
constexpr auto test_assign_index() -> void {
    auto single = pak::variant<int>(42);

    single.assign(pak::index<0>, 666);

    pak::expect(single.index() == 0);
    pak::expect(single.get_unchecked(pak::index<0>) == 666);

    single.assign(pak::index<0>, short{42});

    pak::expect(single.index() == 0);
    pak::expect(single.get_unchecked(pak::index<0>) == 42);

    auto multi = pak::variant<int, char>('a');

    multi.assign(pak::index<1>, 'b');

    pak::expect(multi.index() == 1);
    pak::expect(multi.get_unchecked(pak::index<1>) == 'b');

    /*
        Narrowing assignments would work, but it gets
        picked up by '-Wconversion', which hits '-Werror'.

        We could disable it for this file, but I don't want to.
    */
    // multi.assign(pak::index<1>, short{'a'});

    // pak::expect(multi.index() == 1);
    // pak::expect(multi.get_unchecked(pak::index<1>) == 'a');

    multi.assign(pak::index<0>, 42);

    pak::expect(multi.index() == 0);
    pak::expect(multi.get_unchecked(pak::index<0>) == 42);

    multi.assign(pak::index<0>, short{666});

    pak::expect(multi.index() == 0);
    pak::expect(multi.get_unchecked(pak::index<0>) == 666);
}

struct initializer_list_assignment {
    std::inplace_vector<int, 3> list;

    constexpr auto operator =(this initializer_list_assignment &self, std::initializer_list<int> ilist) -> initializer_list_assignment & {
        self.list = ilist;

        return self;
    }
};

[[=pak::test]]
constexpr auto test_assign_index_initializer_list() -> void {
    auto single = pak::variant<initializer_list_assignment>();

    single.assign(pak::index<0>, {1, 2, 3});

    pak::expect(single.index() == 0);

    const auto single_value = single.get_unchecked(pak::index<0>);

    pak::expect(single_value.list.size() == 3);

    pak::expect(single_value.list[0] == 1);
    pak::expect(single_value.list[1] == 2);
    pak::expect(single_value.list[2] == 3);

    auto multi = pak::variant<int, initializer_list_assignment>();

    multi.assign(pak::index<1>, {1, 2, 3});

    pak::expect(multi.index() == 1);

    const auto multi_value = multi.get_unchecked(pak::index<1>);

    pak::expect(multi_value.list.size() == 3);

    pak::expect(multi_value.list[0] == 1);
    pak::expect(multi_value.list[1] == 2);
    pak::expect(multi_value.list[2] == 3);
}

[[=pak::test]]
constexpr auto test_assign_index_reference() -> void {
    int value_1 = 42;
    int value_2 = 666;

    auto single = pak::variant<int &>(value_1);

    single.assign(pak::index<0>, value_2);

    pak::expect(single.index() == 0);
    pak::expect(&single.get_unchecked(pak::index<0>) == &value_2);

    auto multi = pak::variant<char, int &>();

    multi.assign(pak::index<1>, value_2);

    pak::expect(multi.index() == 1);
    pak::expect(&multi.get_unchecked(pak::index<1>) == &value_2);
}

[[=pak::test]]
constexpr auto test_assign_type() -> void {
    auto single = pak::variant<int>(42);

    single.assign(pak::type<int>, 666);

    pak::expect(single.index() == 0);
    pak::expect(single.get_unchecked(pak::index<0>) == 666);

    single.assign(pak::type<int>, short{42});

    pak::expect(single.index() == 0);
    pak::expect(single.get_unchecked(pak::index<0>) == 42);

    auto multi = pak::variant<int, char>('a');

    multi.assign(pak::type<char>, 'b');

    pak::expect(multi.index() == 1);
    pak::expect(multi.get_unchecked(pak::index<1>) == 'b');

    /*
        Narrowing assignments would work, but it gets
        picked up by '-Wconversion', which hits '-Werror'.

        We could disable it for this file, but I don't want to.
    */
    // multi.assign(pak::index<1>, short{'a'});

    // pak::expect(multi.index() == 1);
    // pak::expect(multi.get_unchecked(pak::index<1>) == 'a');

    multi.assign(pak::type<int>, 42);

    pak::expect(multi.index() == 0);
    pak::expect(multi.get_unchecked(pak::index<0>) == 42);

    multi.assign(pak::type<int>, short{666});

    pak::expect(multi.index() == 0);
    pak::expect(multi.get_unchecked(pak::index<0>) == 666);
}

[[=pak::test]]
constexpr auto test_assign_type_initializer_list() -> void {
    auto single = pak::variant<initializer_list_assignment>();

    single.assign(pak::type<initializer_list_assignment>, {1, 2, 3});

    pak::expect(single.index() == 0);

    const auto single_value = single.get_unchecked(pak::index<0>);

    pak::expect(single_value.list.size() == 3);

    pak::expect(single_value.list[0] == 1);
    pak::expect(single_value.list[1] == 2);
    pak::expect(single_value.list[2] == 3);

    auto multi = pak::variant<int, initializer_list_assignment>();

    multi.assign(pak::type<initializer_list_assignment>, {1, 2, 3});

    pak::expect(multi.index() == 1);

    const auto multi_value = multi.get_unchecked(pak::index<1>);

    pak::expect(multi_value.list.size() == 3);

    pak::expect(multi_value.list[0] == 1);
    pak::expect(multi_value.list[1] == 2);
    pak::expect(multi_value.list[2] == 3);
}

[[=pak::test]]
constexpr auto test_assign_type_reference() -> void {
    int value_1 = 42;
    int value_2 = 666;

    auto single = pak::variant<int &>(value_1);

    single.assign(pak::type<int &>, value_2);

    pak::expect(single.index() == 0);
    pak::expect(&single.get_unchecked(pak::index<0>) == &value_2);

    auto multi = pak::variant<char, int &>();

    multi.assign(pak::type<int &>, value_2);

    pak::expect(multi.index() == 1);
    pak::expect(&multi.get_unchecked(pak::index<1>) == &value_2);
}

[[=pak::test]]
constexpr auto test_swap_single() -> void {
    auto single_1 = pak::variant<int>(42);
    auto single_2 = pak::variant<int>(666);

    single_1.swap(single_2);

    pak::expect(single_1.index() == 0);
    pak::expect(single_2.index() == 0);

    pak::expect(single_1.get_unchecked(pak::index<0>) == 666);
    pak::expect(single_2.get_unchecked(pak::index<0>) == 42);

    swap(single_1, single_2);

    pak::expect(single_1.index() == 0);
    pak::expect(single_2.index() == 0);

    pak::expect(single_1.get_unchecked(pak::index<0>) == 42);
    pak::expect(single_2.get_unchecked(pak::index<0>) == 666);
}

[[=pak::test]]
constexpr auto test_swap_single_reference() -> void {
    int value_1 = 42;
    int value_2 = 666;

    auto single_ref_1 = pak::variant<int &>(value_1);
    auto single_ref_2 = pak::variant<int &>(value_2);

    single_ref_1.swap(single_ref_2);

    pak::expect(single_ref_1.index() == 0);
    pak::expect(single_ref_2.index() == 0);

    pak::expect(&single_ref_1.get_unchecked(pak::index<0>) == &value_2);
    pak::expect(&single_ref_2.get_unchecked(pak::index<0>) == &value_1);

    swap(single_ref_1, single_ref_2);

    pak::expect(single_ref_1.index() == 0);
    pak::expect(single_ref_2.index() == 0);

    pak::expect(&single_ref_1.get_unchecked(pak::index<0>) == &value_1);
    pak::expect(&single_ref_2.get_unchecked(pak::index<0>) == &value_2);

    auto single_const_ref_1 = pak::variant<const int &>(value_1);
    auto single_const_ref_2 = pak::variant<const int &>(value_2);

    single_const_ref_1.swap(single_const_ref_2);

    pak::expect(single_const_ref_1.index() == 0);
    pak::expect(single_const_ref_2.index() == 0);

    pak::expect(&single_const_ref_1.get_unchecked(pak::index<0>) == &value_2);
    pak::expect(&single_const_ref_2.get_unchecked(pak::index<0>) == &value_1);

    swap(single_const_ref_1, single_const_ref_2);

    pak::expect(single_const_ref_1.index() == 0);
    pak::expect(single_const_ref_2.index() == 0);

    pak::expect(&single_const_ref_1.get_unchecked(pak::index<0>) == &value_1);
    pak::expect(&single_const_ref_2.get_unchecked(pak::index<0>) == &value_2);
}

[[=pak::test]]
constexpr auto test_swap_multi() -> void {
    auto multi_1 = pak::variant<int, char>(42);
    auto multi_2 = pak::variant<int, char>('a');

    multi_1.swap(multi_2);

    pak::expect(multi_1.index() == 1);
    pak::expect(multi_2.index() == 0);

    pak::expect(multi_1.get_unchecked(pak::index<1>) == 'a');
    pak::expect(multi_2.get_unchecked(pak::index<0>) == 42);

    swap(multi_1, multi_2);

    pak::expect(multi_1.index() == 0);
    pak::expect(multi_2.index() == 1);

    pak::expect(multi_1.get_unchecked(pak::index<0>) == 42);
    pak::expect(multi_2.get_unchecked(pak::index<1>) == 'a');

    /* Test same-alternative swapping. */
    multi_2 = 666;

    multi_1.swap(multi_2);

    pak::expect(multi_1.index() == 0);
    pak::expect(multi_2.index() == 0);

    pak::expect(multi_1.get_unchecked(pak::index<0>) == 666);
    pak::expect(multi_2.get_unchecked(pak::index<0>) == 42);

    swap(multi_1, multi_2);

    pak::expect(multi_1.index() == 0);
    pak::expect(multi_2.index() == 0);

    pak::expect(multi_1.get_unchecked(pak::index<0>) == 42);
    pak::expect(multi_2.get_unchecked(pak::index<0>) == 666);
}

[[=pak::test]]
constexpr auto test_swap_multi_reference() -> void {
    char value_1 = 'a';
    char value_2 = 'b';

    auto multi_ref_1 = pak::variant<int, char &>(value_1);
    auto multi_ref_2 = pak::variant<int, char &>(42);

    multi_ref_1.swap(multi_ref_2);

    pak::expect(multi_ref_1.index() == 0);
    pak::expect(multi_ref_2.index() == 1);

    pak::expect(multi_ref_1.get_unchecked(pak::index<0>)  == 42);
    pak::expect(&multi_ref_2.get_unchecked(pak::index<1>) == &value_1);

    swap(multi_ref_1, multi_ref_2);

    pak::expect(multi_ref_1.index() == 1);
    pak::expect(multi_ref_2.index() == 0);

    pak::expect(&multi_ref_1.get_unchecked(pak::index<1>) == &value_1);
    pak::expect(multi_ref_2.get_unchecked(pak::index<0>)  == 42);

    /* Test same-alternative swapping. */
    multi_ref_2 = value_2;

    multi_ref_1.swap(multi_ref_2);

    pak::expect(multi_ref_1.index() == 1);
    pak::expect(multi_ref_2.index() == 1);

    pak::expect(&multi_ref_1.get_unchecked(pak::index<1>) == &value_2);
    pak::expect(&multi_ref_2.get_unchecked(pak::index<1>) == &value_1);

    swap(multi_ref_1, multi_ref_2);

    pak::expect(multi_ref_1.index() == 1);
    pak::expect(multi_ref_2.index() == 1);

    pak::expect(&multi_ref_1.get_unchecked(pak::index<1>) == &value_1);
    pak::expect(&multi_ref_2.get_unchecked(pak::index<1>) == &value_2);

    auto multi_const_ref_1 = pak::variant<int, const char &>(value_1);
    auto multi_const_ref_2 = pak::variant<int, const char &>(42);

    multi_const_ref_1.swap(multi_const_ref_2);

    pak::expect(multi_const_ref_1.index() == 0);
    pak::expect(multi_const_ref_2.index() == 1);

    pak::expect(multi_const_ref_1.get_unchecked(pak::index<0>)  == 42);
    pak::expect(&multi_const_ref_2.get_unchecked(pak::index<1>) == &value_1);

    swap(multi_const_ref_1, multi_const_ref_2);

    pak::expect(multi_const_ref_1.index() == 1);
    pak::expect(multi_const_ref_2.index() == 0);

    pak::expect(&multi_const_ref_1.get_unchecked(pak::index<1>) == &value_1);
    pak::expect(multi_const_ref_2.get_unchecked(pak::index<0>)  == 42);

    /* Test same-alternative swapping. */
    multi_const_ref_2 = value_2;

    multi_const_ref_1.swap(multi_const_ref_2);

    pak::expect(multi_const_ref_1.index() == 1);
    pak::expect(multi_const_ref_2.index() == 1);

    pak::expect(&multi_const_ref_1.get_unchecked(pak::index<1>) == &value_2);
    pak::expect(&multi_const_ref_2.get_unchecked(pak::index<1>) == &value_1);

    swap(multi_const_ref_1, multi_const_ref_2);

    pak::expect(multi_const_ref_1.index() == 1);
    pak::expect(multi_const_ref_2.index() == 1);

    pak::expect(&multi_const_ref_1.get_unchecked(pak::index<1>) == &value_1);
    pak::expect(&multi_const_ref_2.get_unchecked(pak::index<1>) == &value_2);
}

[[=pak::test]]
constexpr auto test_swap_empty() -> void {
    auto empty_1 = pak::variant<>();
    auto empty_2 = pak::variant<>();

    empty_1.swap(empty_2);

    swap(empty_1, empty_2);
}

[[=pak::test]]
constexpr auto test_comparisons_single() -> void {
    const auto single_1 = pak::variant<int>(42);
    const auto single_2 = pak::variant<int>(666);

    pak::expect(single_1 == single_1);
    pak::expect(not (single_1 != single_1));
    pak::expect(not (single_1 < single_1));
    pak::expect(single_1 <= single_1);
    pak::expect(not (single_1 > single_1));
    pak::expect(single_1 >= single_1);
    pak::expect((single_1 <=> single_1) == 0);

    pak::expect(not (single_1 == single_2));
    pak::expect(single_1 != single_2);
    pak::expect(single_1 < single_2);
    pak::expect(single_1 <= single_2);
    pak::expect(not (single_1 > single_2));
    pak::expect(not (single_1 >= single_2));
    pak::expect((single_1 <=> single_2) < 0);
}

[[=pak::test]]
constexpr auto test_comparisons_single_reference() -> void {
    /* Comparing references should compare the referenced values. */

    int value_1 = 42;
    int value_2 = 666;

    const auto single_ref_1 = pak::variant<int &>(value_1);
    const auto single_ref_2 = pak::variant<int &>(value_2);

    pak::expect(single_ref_1 == single_ref_1);
    pak::expect(not (single_ref_1 != single_ref_1));
    pak::expect(not (single_ref_1 < single_ref_1));
    pak::expect(single_ref_1 <= single_ref_1);
    pak::expect(not (single_ref_1 > single_ref_1));
    pak::expect(single_ref_1 >= single_ref_1);
    pak::expect((single_ref_1 <=> single_ref_1) == 0);

    pak::expect(not (single_ref_1 == single_ref_2));
    pak::expect(single_ref_1 != single_ref_2);
    pak::expect(single_ref_1 < single_ref_2);
    pak::expect(single_ref_1 <= single_ref_2);
    pak::expect(not (single_ref_1 > single_ref_2));
    pak::expect(not (single_ref_1 >= single_ref_2));
    pak::expect((single_ref_1 <=> single_ref_2) < 0);
}

[[=pak::test]]
constexpr auto test_comparisons_multi() -> void {
    const auto multi_1 = pak::variant<int, char>(42);
    const auto multi_2 = pak::variant<int, char>('a');

    pak::expect(multi_1 == multi_1);
    pak::expect(not (multi_1 != multi_1));
    pak::expect(not (multi_1 < multi_1));
    pak::expect(multi_1 <= multi_1);
    pak::expect(not (multi_1 > multi_1));
    pak::expect(multi_1 >= multi_1);
    pak::expect((multi_1 <=> multi_1) == 0);

    /* A lower index should compare as less-than. */
    pak::expect(not (multi_1 == multi_2));
    pak::expect(multi_1 != multi_2);
    pak::expect(multi_1 < multi_2);
    pak::expect(multi_1 <= multi_2);
    pak::expect(not (multi_1 > multi_2));
    pak::expect(not (multi_1 >= multi_2));
    pak::expect((multi_1 <=> multi_2) < 0);

    const auto multi_3 = pak::variant<int, char>(666);

    /* An equal index should compare the held values. */
    pak::expect(not (multi_1 == multi_3));
    pak::expect(multi_1 != multi_3);
    pak::expect(multi_1 < multi_3);
    pak::expect(multi_1 <= multi_3);
    pak::expect(not (multi_1 > multi_3));
    pak::expect(not (multi_1 >= multi_3));
    pak::expect((multi_1 <=> multi_3) < 0);
}

[[=pak::test]]
constexpr auto test_comparisons_multi_reference() -> void {
    int value_1 = 42;

    const auto multi_ref_1 = pak::variant<int &, char>(value_1);
    const auto multi_ref_2 = pak::variant<int &, char>('a');

    pak::expect(multi_ref_1 == multi_ref_1);
    pak::expect(not (multi_ref_1 != multi_ref_1));
    pak::expect(not (multi_ref_1 < multi_ref_1));
    pak::expect(multi_ref_1 <= multi_ref_1);
    pak::expect(not (multi_ref_1 > multi_ref_1));
    pak::expect(multi_ref_1 >= multi_ref_1);
    pak::expect((multi_ref_1 <=> multi_ref_1) == 0);

    /* A lower index should compare as less-than. */
    pak::expect(not (multi_ref_1 == multi_ref_2));
    pak::expect(multi_ref_1 != multi_ref_2);
    pak::expect(multi_ref_1 < multi_ref_2);
    pak::expect(multi_ref_1 <= multi_ref_2);
    pak::expect(not (multi_ref_1 > multi_ref_2));
    pak::expect(not (multi_ref_1 >= multi_ref_2));
    pak::expect((multi_ref_1 <=> multi_ref_2) < 0);

    int value_2 = 666;
    const auto multi_ref_3 = pak::variant<int &, char>(value_2);

    /* An equal index should compare the referenced values. */
    pak::expect(not (multi_ref_1 == multi_ref_3));
    pak::expect(multi_ref_1 != multi_ref_3);
    pak::expect(multi_ref_1 < multi_ref_3);
    pak::expect(multi_ref_1 <= multi_ref_3);
    pak::expect(not (multi_ref_1 > multi_ref_3));
    pak::expect(not (multi_ref_1 >= multi_ref_3));
    pak::expect((multi_ref_1 <=> multi_ref_3) < 0);
}

[[=pak::test]]
constexpr auto test_comparisons_empty() -> void {
    const auto empty = pak::variant<>();

    pak::expect(empty == empty);
    pak::expect(not (empty != empty));
    pak::expect(not (empty < empty));
    pak::expect(empty <= empty);
    pak::expect(not (empty > empty));
    pak::expect(empty >= empty);
    pak::expect((empty <=> empty) == 0);
}

int main() {
    pak::test_all();
}
