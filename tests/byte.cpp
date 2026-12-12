#include <climits>

import pak.test;

[[=pak::test]]
constexpr auto test_to_integer() -> void {
    pak::expect(pak::to_integer<int>(pak::byte{42}) == 42);
}

[[=pak::test]]
constexpr auto test_left_shift() -> void {
    pak::expect(
        (pak::byte{0b00000001} << 5) == pak::byte{0b00100000}
    );
}

[[=pak::test]]
constexpr auto test_left_shift_assign() -> void {
    auto value = pak::byte{0b00000001};

    pak::expect(&(value <<= 5) == &value);

    pak::expect(value == pak::byte{0b00100000});
}

[[=pak::test]]
constexpr auto test_right_shift() -> void {
    pak::expect(
        (pak::byte{0b10000000} >> 5) == pak::byte{0b00000100}
    );
}

[[=pak::test]]
constexpr auto test_right_shift_assign() -> void {
    auto value = pak::byte{0b10000000};

    pak::expect(&(value >>= 5) == &value);

    pak::expect(value == pak::byte{0b00000100});
}

[[=pak::test]]
constexpr auto test_or() -> void {
    pak::expect(
        (pak::byte{0b10000001} | pak::byte{0b10001000}) == pak::byte{0b10001001}
    );
}

[[=pak::test]]
constexpr auto test_or_assign() -> void {
    auto value = pak::byte{0b10000001};

    pak::expect(&(value |= pak::byte{0b10001000}) == &value);

    pak::expect(value == pak::byte{0b10001001});
}

[[=pak::test]]
constexpr auto test_and() -> void {
    pak::expect(
        (pak::byte{0b10000001} & pak::byte{0b10001000}) == pak::byte{0b10000000}
    );
}

[[=pak::test]]
constexpr auto test_and_assign() -> void {
    auto value = pak::byte{0b10000001};

    pak::expect(&(value &= pak::byte{0b10001000}) == &value);

    pak::expect(value == pak::byte{0b10000000});
}

[[=pak::test]]
constexpr auto test_xor() -> void {
    pak::expect(
        (pak::byte{0b10000001} ^ pak::byte{0b10001000}) == pak::byte{0b00001001}
    );
}

[[=pak::test]]
constexpr auto test_xor_assign() -> void {
    auto value = pak::byte{0b10000001};

    pak::expect(&(value ^= pak::byte{0b10001000}) == &value);

    pak::expect(value == pak::byte{0b00001001});
}

#if CHAR_BIT == 8

[[=pak::test]]
constexpr auto test_complement() -> void {
    pak::expect(
        (~pak::byte{0b10101010}) == pak::byte{0b01010101}
    );
}

#endif

/* TODO: Include consteval when a constexpr 'std::format' is available. */
[[=pak::test.exclude_consteval()]]
auto test_format() -> void {
    /* NOTE: Only 'char' and 'wchar_t' are supported by 'std::format' in C++26. */

    pak::expect(std::format("{}", pak::byte{0x00}) == "00");
    pak::expect(std::format("{}", pak::byte{0x01}) == "01");
    pak::expect(std::format("{}", pak::byte{0x0A}) == "0A");
    pak::expect(std::format("{}", pak::byte{0xA0}) == "A0");
    pak::expect(std::format("{}", pak::byte{0xAB}) == "AB");

    pak::expect(std::format(L"{}", pak::byte{0x00}) == L"00");
    pak::expect(std::format(L"{}", pak::byte{0x01}) == L"01");
    pak::expect(std::format(L"{}", pak::byte{0x0A}) == L"0A");
    pak::expect(std::format(L"{}", pak::byte{0xA0}) == L"A0");
    pak::expect(std::format(L"{}", pak::byte{0xAB}) == L"AB");
}

int main() {
    pak::test_all();
}
