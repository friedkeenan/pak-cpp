import pak.test;

/* TODO: Include consteval tests when a constexpr 'std::format' is available. */

struct some_struct {
    int         some_int;
    std::string some_string;
};

template<>
struct std::formatter<some_struct> : pak::basic_formatter<some_struct> {};

[[=pak::test.exclude_consteval()]]
auto test_basic_format() -> void {
    const auto obj = some_struct{
        .some_int    = 42,
        .some_string = "Some string"
    };

    pak::expect(std::format("{}", obj) == "some_struct{.some_int=42, .some_string=\"Some string\"}");
}

struct inheriting_struct : some_struct {
    char some_char;
};

template<>
struct std::formatter<inheriting_struct> : pak::basic_formatter<inheriting_struct> {};

[[=pak::test.exclude_consteval()]]
auto test_basic_format_inheritance() -> void {
    const auto obj = inheriting_struct{
        some_struct{
            .some_int    = 42,
            .some_string = "Some string"
        },

        'a'
    };

    pak::expect(
        std::format("{}", obj)

        == "inheriting_struct{some_struct{.some_int=42, .some_string=\"Some string\"}, .some_char='a'}"
    );
}

[[=pak::test.exclude_consteval()]]
auto test_basic_format_nonempty_specifier() -> void {
    const auto obj = some_struct{
        .some_int    = 42,
        .some_string = "Some string"
    };

    #if defined(__cpp_exceptions)

    pak::expect_throws<std::format_error>([&] {
        (void) std::format(std::dynamic_format("{:02}"), obj);
    });

    #else

    /* The format specifier is ignored. */
    pak::expect(std::format("{:02}", obj) == "some_struct{.some_int=42, .some_string=\"Some string\"}");

    #endif
}

[[=pak::test.exclude_consteval()]]
auto test_byte() -> void {
    /* NOTE: Only 'char' and 'wchar_t' are supported by 'std::format' in C++26. */

    pak::expect(std::format("{}", pak::byte{0x00}) == "0x00");
    pak::expect(std::format("{}", pak::byte{0x01}) == "0x01");
    pak::expect(std::format("{}", pak::byte{0x0A}) == "0x0A");
    pak::expect(std::format("{}", pak::byte{0xA0}) == "0xA0");
    pak::expect(std::format("{}", pak::byte{0xAB}) == "0xAB");

    pak::expect(std::format(L"{}", pak::byte{0x00}) == L"0x00");
    pak::expect(std::format(L"{}", pak::byte{0x01}) == L"0x01");
    pak::expect(std::format(L"{}", pak::byte{0x0A}) == L"0x0A");
    pak::expect(std::format(L"{}", pak::byte{0xA0}) == L"0xA0");
    pak::expect(std::format(L"{}", pak::byte{0xAB}) == L"0xAB");
}

[[=pak::test.exclude_consteval()]]
auto test_byte_nonempty_specifier() -> void {
    #if defined(__cpp_exceptions)

    pak::expect_throws<std::format_error>([] {
        (void) std::format(std::dynamic_format("{:x}"), pak::byte{0xAB});
    });

    #else

    /* The format specifier is ignored. */
    pak::expect(std::format("{:x}", pak::byte{0xAB}) == "0xAB");

    #endif
}

struct empty_packet {};

struct one_packet {
    pak::field one = pak::uint8;
};

struct two_packet : one_packet {
    pak::field two = pak::int8[pak::int8];
};

struct three_packet : two_packet {
    pak::field three = pak::raw_byte;
};

struct wrapper_packet {
    pak::field wrapped = ^^three_packet;
};

[[=pak::test.exclude_consteval()]]
auto test_packet() -> void {
    auto formatted = std::format("{}", pak::packet<empty_packet>());

    pak::expect(formatted == "empty_packet{}");

    formatted = std::format("{}", pak::packet<one_packet>({
        .one = 1
    }));

    pak::expect(formatted == "one_packet{.one=1}");

    formatted = std::format("{}", pak::packet<two_packet>({
        .one = 1,
        .two = {2, 3}
    }));

    pak::expect(formatted == "two_packet{.one=1, .two=[2, 3]}");

    formatted = std::format("{}", pak::packet<three_packet>({
        .one   = 1,
        .two   = {2, 3},
        .three = pak::byte{0xAB}
    }));

    pak::expect(formatted == "three_packet{.one=1, .two=[2, 3], .three=0xAB}");

    formatted = std::format("{}", pak::packet<wrapper_packet>({
        .wrapped = {{
            .one   = 1,
            .two   = {2, 3},
            .three = pak::byte{0xAB}
        }}
    }));

    pak::expect(formatted == "wrapper_packet{.wrapped=three_packet{.one=1, .two=[2, 3], .three=0xAB}}");
}

[[=pak::test.exclude_consteval()]]
auto test_packet_nonempty_specifier() -> void {
    #if defined(__cpp_exceptions)

    pak::expect_throws<std::format_error>([] {
        (void) std::format(std::dynamic_format("{:02}"), pak::packet<empty_packet>());
    });

    #else

    /* The format specifier is ignored. */
    pak::expect(std::format("{:02}", pak::packet<empty_packet>()) == "empty_packet{}");

    #endif
}

[[=pak::test.exclude_consteval()]]
auto test_variant() -> void {
    const auto empty = pak::variant<>();

    pak::expect(std::format("{}",  empty) == "pak::variant()");
    pak::expect(std::format(L"{}", empty) == L"pak::variant()");

    const auto single = pak::variant<int>(42);

    pak::expect(std::format("{}",  single) == "pak::variant(42)");
    pak::expect(std::format(L"{}", single) == L"pak::variant(42)");

    auto multi = pak::variant<int, pak::byte>(42);

    pak::expect(std::format("{}",  multi) == "pak::variant(42)");
    pak::expect(std::format(L"{}", multi) == L"pak::variant(42)");

    multi = pak::byte{0xAB};

    pak::expect(std::format("{}",  multi) == "pak::variant(0xAB)");
    pak::expect(std::format(L"{}", multi) == L"pak::variant(0xAB)");

    int int_value = 42;
    const auto single_ref = pak::variant<int &>(int_value);

    pak::expect(std::format("{}",  single_ref) == "pak::variant(42)");
    pak::expect(std::format(L"{}", single_ref) == L"pak::variant(42)");

    auto multi_ref = pak::variant<int &, pak::byte &>(int_value);

    pak::expect(std::format("{}",  multi_ref) == "pak::variant(42)");
    pak::expect(std::format(L"{}", multi_ref) == L"pak::variant(42)");

    auto byte_value = pak::byte{0xAB};
    multi_ref = byte_value;

    pak::expect(std::format("{}",  multi_ref) == "pak::variant(0xAB)");
    pak::expect(std::format(L"{}", multi_ref) == L"pak::variant(0xAB)");
}

[[=pak::test.exclude_consteval()]]
auto test_variant_debug() -> void {
    auto multi = pak::variant<std::string, char>("Some string");

    pak::expect(std::format("{}", multi) == "pak::variant(\"Some string\")");

    multi = 'a';

    pak::expect(std::format("{}", multi) == "pak::variant('a')");
}

[[=pak::test.exclude_consteval()]]
auto test_variant_nonempty_specifier() -> void {
    #if defined(__cpp_exceptions)

    pak::expect_throws<std::format_error>([] {
        (void) std::format(std::dynamic_format("{:02}"), pak::variant<>());
    });

    pak::expect_throws<std::format_error>([] {
        (void) std::format(std::dynamic_format("{:02}"), pak::variant<int>(42));
    });

    pak::expect_throws<std::format_error>([] {
        (void) std::format(std::dynamic_format("{:02}"), pak::variant<int, pak::byte>(42));
    });

    #else

    /* The format specifier is ignored. */

    pak::expect(std::format("{:02}", pak::variant<>()) == "pak::variant()");

    pak::expect(std::format("{:02}", pak::variant<int>(42)) == "pak::variant(42)");

    pak::expect(std::format("{:02}", pak::variant<int, pak::byte>(42)) == "pak::variant(42)");

    #endif
}

[[=pak::test.exclude_consteval()]]
auto test_expected() -> void {
    const auto infallible = pak::expected<int>(42);

    pak::expect(std::format("{}",  infallible) == "pak::expected(42)");
    pak::expect(std::format(L"{}", infallible) == L"pak::expected(42)");

    auto single_error = pak::expected<int, int>(42);

    pak::expect(std::format("{}",  single_error) == "pak::expected(42)");
    pak::expect(std::format(L"{}", single_error) == L"pak::expected(42)");

    single_error = std::unexpected(666);

    pak::expect(std::format("{}",  single_error) == "pak::expected(std::unexpected(666))");
    pak::expect(std::format(L"{}", single_error) == L"pak::expected(std::unexpected(666))");

    auto multi_error = pak::expected<int, int, char>(42);

    pak::expect(std::format("{}",  multi_error) == "pak::expected(42)");
    pak::expect(std::format(L"{}", multi_error) == L"pak::expected(42)");

    multi_error = std::unexpected(666);

    pak::expect(std::format("{}",  multi_error) == "pak::expected(std::unexpected(666))");
    pak::expect(std::format(L"{}", multi_error) == L"pak::expected(std::unexpected(666))");

    multi_error = std::unexpected('a');

    pak::expect(std::format("{}",  multi_error) == "pak::expected(std::unexpected('a'))");
    pak::expect(std::format(L"{}", multi_error) == L"pak::expected(std::unexpected('a'))");
}

[[=pak::test.exclude_consteval()]]
auto test_expected_void() -> void {
    const auto infallible = pak::expected<void>();

    pak::expect(std::format("{}",  infallible) == "pak::expected()");
    pak::expect(std::format(L"{}", infallible) == L"pak::expected()");

    auto single_error = pak::expected<void, int>();

    pak::expect(std::format("{}",  single_error) == "pak::expected()");
    pak::expect(std::format(L"{}", single_error) == L"pak::expected()");

    single_error = std::unexpected(666);

    pak::expect(std::format("{}",  single_error) == "pak::expected(std::unexpected(666))");
    pak::expect(std::format(L"{}", single_error) == L"pak::expected(std::unexpected(666))");

    auto multi_error = pak::expected<void, int, char>();

    pak::expect(std::format("{}",  multi_error) == "pak::expected()");
    pak::expect(std::format(L"{}", multi_error) == L"pak::expected()");

    multi_error = std::unexpected(666);

    pak::expect(std::format("{}",  multi_error) == "pak::expected(std::unexpected(666))");
    pak::expect(std::format(L"{}", multi_error) == L"pak::expected(std::unexpected(666))");

    multi_error = std::unexpected('a');

    pak::expect(std::format("{}",  multi_error) == "pak::expected(std::unexpected('a'))");
    pak::expect(std::format(L"{}", multi_error) == L"pak::expected(std::unexpected('a'))");
}

[[=pak::test.exclude_consteval()]]
auto test_expected_reference() -> void {
    int value = 42;

    const auto infallible = pak::expected<int &>(value);

    pak::expect(std::format("{}",  infallible) == "pak::expected(42)");
    pak::expect(std::format(L"{}", infallible) == L"pak::expected(42)");

    auto single_error = pak::expected<int &, int>(value);

    pak::expect(std::format("{}",  single_error) == "pak::expected(42)");
    pak::expect(std::format(L"{}", single_error) == L"pak::expected(42)");

    single_error = std::unexpected(666);

    pak::expect(std::format("{}",  single_error) == "pak::expected(std::unexpected(666))");
    pak::expect(std::format(L"{}", single_error) == L"pak::expected(std::unexpected(666))");

    auto multi_error = pak::expected<int &, int, char>(value);

    pak::expect(std::format("{}",  multi_error) == "pak::expected(42)");
    pak::expect(std::format(L"{}", multi_error) == L"pak::expected(42)");

    multi_error = std::unexpected(666);

    pak::expect(std::format("{}",  multi_error) == "pak::expected(std::unexpected(666))");
    pak::expect(std::format(L"{}", multi_error) == L"pak::expected(std::unexpected(666))");

    multi_error = std::unexpected('a');

    pak::expect(std::format("{}",  multi_error) == "pak::expected(std::unexpected('a'))");
    pak::expect(std::format(L"{}", multi_error) == L"pak::expected(std::unexpected('a'))");
}

[[=pak::test.exclude_consteval()]]
auto test_expected_nonempty_specifier() -> void {
    #if defined(__cpp_exceptions)

    pak::expect_throws<std::format_error>([] {
        (void) std::format(std::dynamic_format("{:02}"), pak::expected<int>(42));
    });

    pak::expect_throws<std::format_error>([] {
        (void) std::format(std::dynamic_format("{:02}"), pak::expected<int, int>(42));
    });

    pak::expect_throws<std::format_error>([] {
        (void) std::format(std::dynamic_format("{:02}"), pak::expected<int, int, char>(42));
    });

    #else

    /* The format specifier is ignored. */

    pak::expect(std::format("{:02}", pak::expected<int>(42)) == "pak::expected(42)");

    pak::expect(std::format("{:02}", pak::expected<int, int>(42)) == "pak::expected(42)");

    pak::expect(std::format("{:02}", pak::expected<int, int, char>(42)) == "pak::expected(42)");

    #endif
}

[[=pak::test.exclude_consteval()]]
auto test_error() -> void {
    const auto error = pak::error::partial_read{
        .num_bytes_read = 42
    };

    pak::expect(std::format("{}", error) == "partial_read{.num_bytes_read=42}");
}

int main() {
    pak::test_all();
}
