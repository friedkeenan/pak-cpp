import pak.test;

/* TODO: Include consteval tests when a constexpr 'std::format' is available. */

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

    bool thrown_exception = false;

    try {
        (void) std::format(std::dynamic_format("{:x}"), pak::byte{0xAB});
    } catch (const std::format_error &) {
        thrown_exception = true;
    }

    pak::expect(thrown_exception);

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

    bool thrown_exception = false;

    try {
        (void) std::format(std::dynamic_format("{:02}"), pak::packet<empty_packet>());
    } catch (const std::format_error &) {
        thrown_exception = true;
    }

    pak::expect(thrown_exception);

    #else

    /* The format specifier is ignored. */
    pak::expect(std::format("{:02}", pak::packet<empty_packet>()) == "empty_packet{}");

    #endif
}

int main() {
    pak::test_all();
}
