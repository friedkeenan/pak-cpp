import pak.test;

[[=pak::test]]
constexpr auto test_validate_utf32() -> void {
    auto result = pak::validate_utf(U"Hello world!");

    pak::expect(result.has_value());

    result = pak::validate_utf(U"Köln");

    pak::expect(result.has_value());

    result = pak::validate_utf(U"κόσμε");

    pak::expect(result.has_value());

    result = pak::validate_utf(U"");

    pak::expect(result.has_value());
}

[[=pak::test]]
constexpr auto test_validate_utf32_exceed_max() -> void {
    const auto result = pak::validate_utf(std::u32string{
        0x10FFFF - 1,
        0x10FFFF,
        0x10FFFF + 1
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 2
        });
}

[[=pak::test]]
constexpr auto test_validate_utf32_surrogate_code_point() -> void {
    auto result = pak::validate_utf(std::u32string{
        0xD800 - 1,
        0xD800,
        0xD800 + 1
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u32string{
        0xDFFF + 1,
        0xDFFF,
        0xDFFF - 1
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });
}

[[=pak::test]]
constexpr auto test_validate_utf16() -> void {
    auto result = pak::validate_utf(u"Hello world!");

    pak::expect(result.has_value());

    result = pak::validate_utf(u"Köln");

    pak::expect(result.has_value());

    result = pak::validate_utf(u"κόσμε");

    pak::expect(result.has_value());

    result = pak::validate_utf(u"");

    pak::expect(result.has_value());

    result = pak::validate_utf(std::u16string{
        u'a',
        0xD800,
        0xDC00,
        u'b'
    });

    pak::expect(result.has_value());

    result = pak::validate_utf(std::u16string{
        u'a',
        0xDBFF,
        0xDFFF,
        u'b'
    });

    pak::expect(result.has_value());
}

[[=pak::test]]
constexpr auto test_validate_utf16_isolated_surrogate() -> void {
    auto result = pak::validate_utf(std::u16string{
        u'a',
        0xD800,
        u'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u16string{
        u'a',
        0xD800
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u16string{
        u'a',
        0xDC00,
        u'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });
}

[[=pak::test]]
constexpr auto test_validate_utf16_inverted_surrogate_pair() -> void {
    const auto result = pak::validate_utf(std::u16string{
        u'a',
        0xDC00,
        0xD800
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });
}

[[=pak::test]]
constexpr auto test_validate_utf8() -> void {
    auto result = pak::validate_utf(u8"Hello world!");

    pak::expect(result.has_value());

    result = pak::validate_utf(u8"Köln");

    pak::expect(result.has_value());

    result = pak::validate_utf(u8"κόσμε");

    pak::expect(result.has_value());

    result = pak::validate_utf(u8"");

    pak::expect(result.has_value());
}

[[=pak::test]]
constexpr auto test_validate_utf8_surrogates() -> void {
    auto result = pak::validate_utf(std::u8string{
        /* U+D800. */
        0xED, 0xA0, 0x80
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 0
        });

    result = pak::validate_utf(std::u8string{
        /* U+DBFF. */
        0xED, 0xAF, 0xBF
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 0
        });

    result = pak::validate_utf(std::u8string{
        /* U+DC00. */
        0xED, 0xB0, 0x80
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 0
        });

    result = pak::validate_utf(std::u8string{
        /* U+DFFF. */
        0xED, 0xBF, 0xBF
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 0
        });
}

[[=pak::test]]
constexpr auto test_validate_utf8_non_minimal_zero() -> void {
    auto result = pak::validate_utf(std::u8string{
        0xC0, 0x80
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 0
        });

    result = pak::validate_utf(std::u8string{
        0xE0, 0x80, 0x80
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 0
        });

    result = pak::validate_utf(std::u8string{
        0xF0, 0x80, 0x80, 0x80
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 0
        });

    result = pak::validate_utf(std::u8string{
        0x00
    });

    pak::expect(result.has_value());
}

[[=pak::test]]
constexpr auto test_validate_utf8_isolated_continuation_byte() -> void {
    const auto result = pak::validate_utf(std::u8string{
        u8'a', 0x80, u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });
}

[[=pak::test]]
constexpr auto test_validate_utf8_incomplete_multibyte() -> void {
    auto result = pak::validate_utf(std::u8string{
        u8'a',
        0xC2,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xE0, 0xA0,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xE1, 0x80,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xED, 0x80,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xEE, 0x80,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xF0, 0x90, 0x80,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xF1, 0x80, 0x80,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xF4, 0x80, 0x80,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });
}

[[=pak::test]]
constexpr auto test_validate_utf8_invalid_bytes() -> void {
    auto result = pak::validate_utf(std::u8string{
        u8'a',
        0xC0,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xC1,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xF5,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xF6,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xF7,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xF8,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xF9,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xFA,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xFB,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xFC,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xFD,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xFE,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    result = pak::validate_utf(std::u8string{
        u8'a',
        0xFF,
        u8'b'
    });

    pak::expect_error(result)
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });
}

constexpr auto replaced(std::u32string str) -> std::u32string {
    static_assert(std::same_as<
        decltype(pak::replace_invalid_utf(str)),

        pak::expected<void>
    >);

    (void) pak::replace_invalid_utf(str);

    return str;
}

constexpr auto replaced(std::u16string str) -> std::u16string {
    static_assert(std::same_as<
        decltype(pak::replace_invalid_utf(str)),

        pak::expected<void>
    >);

    (void) pak::replace_invalid_utf(str);

    return str;
}

constexpr auto replaced(std::u8string str) -> std::u8string {
    static_assert(std::same_as<
        decltype(pak::replace_invalid_utf(str)),

        pak::expected<void>
    >);

    (void) pak::replace_invalid_utf(str);

    return str;
}

[[=pak::test]]
constexpr auto test_replace_invalid_utf32() -> void {
    pak::expect(replaced(U"Hello world!") == U"Hello world!");

    pak::expect(replaced(U"Köln") == U"Köln");

    pak::expect(replaced(U"κόσμε") == U"κόσμε");

    pak::expect(replaced(U"") == U"");
}

[[=pak::test]]
constexpr auto test_replace_invalid_utf32_exceed_max() -> void {
    const auto result = replaced(std::u32string{
        0x10FFFF - 1,
        0x10FFFF,
        0x10FFFF + 1
    });

    pak::expect(result == std::u32string{
        0x10FFFF - 1,
        0x10FFFF,
        0xFFFD
    });
}

[[=pak::test]]
constexpr auto test_replace_invalid_utf32_surrogate_code_point() -> void {
    auto result = replaced(std::u32string{
        0xD800 - 1,
        0xD800,
        0xD800 + 1
    });

    pak::expect(result == std::u32string{
        0xD800 - 1,
        0xFFFD,
        0xFFFD
    });

    result = replaced(std::u32string{
        0xDFFF + 1,
        0xDFFF,
        0xDFFF - 1
    });

    pak::expect(result == std::u32string{
        0xDFFF + 1,
        0xFFFD,
        0xFFFD
    });
}

[[=pak::test]]
constexpr auto test_replace_invalid_utf16() -> void {
    pak::expect(replaced(u"Hello world!") == u"Hello world!");

    pak::expect(replaced(u"Köln") == u"Köln");

    pak::expect(replaced(u"κόσμε") == u"κόσμε");

    pak::expect(replaced(u"") == u"");

    auto result = replaced(std::u16string{
        u'a',
        0xD800,
        0xDC00,
        u'b'
    });

    pak::expect(result == std::u16string{
        u'a',
        0xD800,
        0xDC00,
        u'b'
    });

    result = replaced(std::u16string{
        u'a',
        0xDBFF,
        0xDFFF,
        u'b'
    });

    pak::expect(result == std::u16string{
        u'a',
        0xDBFF,
        0xDFFF,
        u'b'
    });
}

[[=pak::test]]
constexpr auto test_replace_invalid_utf16_isolated_surrogate() -> void {
    auto result = replaced(std::u16string{
        u'a',
        0xD800,
        u'b'
    });

    pak::expect(result == std::u16string{
        u'a',
        0xFFFD,
        u'b'
    });

    result = replaced(std::u16string{
        u'a',
        0xD800
    });

    pak::expect(result == std::u16string{
        u'a',
        0xFFFD
    });

    result = replaced(std::u16string{
        u'a',
        0xDC00,
        u'b'
    });

    pak::expect(result == std::u16string{
        u'a',
        0xFFFD,
        u'b'
    });
}

[[=pak::test]]
constexpr auto test_replace_invalid_utf16_inverted_surrogate_pair() -> void {
    const auto result = replaced(std::u16string{
        u'a',
        0xDC00,
        0xD800
    });

    pak::expect(result == std::u16string{
        u'a',
        0xFFFD,
        0xFFFD
    });
}

[[=pak::test]]
constexpr auto test_replace_invalid_utf8() -> void {
    pak::expect(replaced(u8"Hello world!") == u8"Hello world!");

    pak::expect(replaced(u8"Köln") == u8"Köln");

    pak::expect(replaced(u8"κόσμε") == u8"κόσμε");

    pak::expect(replaced(u8"") == u8"");
}

[[=pak::test]]
constexpr auto test_replace_invalid_utf8_surrogates() -> void {
    auto result = replaced(std::u8string{
        /* U+D800. */
        0xED, 0xA0, 0x80
    });

    pak::expect(result == u8"\uFFFD\uFFFD\uFFFD");

    result = replaced(std::u8string{
        /* U+DBFF. */
        0xED, 0xAF, 0xBF
    });

    pak::expect(result == u8"\uFFFD\uFFFD\uFFFD");

    result = replaced(std::u8string{
        /* U+DC00. */
        0xED, 0xB0, 0x80
    });

    pak::expect(result == u8"\uFFFD\uFFFD\uFFFD");

    result = replaced(std::u8string{
        /* U+DFFF. */
        0xED, 0xBF, 0xBF
    });

    pak::expect(result == u8"\uFFFD\uFFFD\uFFFD");
}

[[=pak::test]]
constexpr auto test_replace_invalid_utf8_non_minimal_zero() -> void {
    auto result = replaced(std::u8string{
        0xC0, 0x80
    });

    pak::expect(result == u8"\uFFFD\uFFFD");

    result = replaced(std::u8string{
        0xE0, 0x80, 0x80
    });

    pak::expect(result == u8"\uFFFD\uFFFD\uFFFD");

    result = replaced(std::u8string{
        0xF0, 0x80, 0x80, 0x80
    });

    pak::expect(result == u8"\uFFFD\uFFFD\uFFFD\uFFFD");

    result = replaced(std::u8string{
        0x00
    });

    pak::expect(result == std::u8string{0x00});
}

[[=pak::test]]
constexpr auto test_replace_invalid_utf8_isolated_continuation_byte() -> void {
    const auto result = replaced(std::u8string{
        u8'a', 0x80, u8'b'
    });

    pak::expect(result == u8"a\uFFFDb");
}

[[=pak::test]]
constexpr auto test_replace_invalid_utf8_incomplte_multibyte() -> void {
    auto result = replaced(std::u8string{
        u8'a',
        0xC2,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xE0, 0xA0,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFD\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xE1, 0x80,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFD\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xED, 0x80,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFD\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xEE, 0x80,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFD\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xF0, 0x90, 0x80,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFD\uFFFD\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xF1, 0x80, 0x80,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFD\uFFFD\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xF4, 0x80, 0x80,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFD\uFFFD\uFFFDb");
}

[[=pak::test]]
constexpr auto test_replace_invalid_utf8_invalid_bytes() -> void {
    auto result = replaced(std::u8string{
        u8'a',
        0xC0,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xC1,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xF5,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xF6,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xF7,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xF8,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xF9,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xFA,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xFB,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xFC,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xFD,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xFE,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFDb");

    result = replaced(std::u8string{
        u8'a',
        0xFF,
        u8'b'
    });

    pak::expect(result == u8"a\uFFFDb");
}

int main() {
    pak::test_all();
}
