import pak.test;

[[=pak::test]]
constexpr auto test_u8string() -> void {
    static constexpr auto String = [:
        pak::unsanitized::prefixed_u8string(
            pak::int16
        ).constant()
    :];

    pak::test_data_type(String, {
        {u8"Hello world!", pak::bytes{0x0C, 0x00, u8"Hello world!"}},

        /* The 'ö' character is encoded with two code units, making the length 5. */
        {u8"Köln", pak::bytes{0x05, 0x00, u8"Köln"}},

        /* Illegal sequences will make it through. */
        {u8"\xFF", pak::bytes{0x01, 0x00, 0xFF}}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto negative_size_bytes = pak::bytes{
        0xFF, 0xFF,

        u8"Negative-sized string"
    };

    auto reader = negative_size_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::negative_size_requested{});

    const auto insufficient_bytes = pak::bytes{
        0x05, 0x00,

        0x01, 0x02, 0x03
    };

    reader = insufficient_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::partial_read{
            .num_bytes_read = 0
        });
}

[[=pak::test]]
constexpr auto test_u8string_big_endian() -> void {
    static constexpr auto String = [:
        pak::unsanitized::prefixed_u8string(
            pak::int16,
            std::endian::big
        ).constant()
    :];

    pak::test_data_type(String, {
        {u8"Hello world!", pak::bytes{0x0C, 0x00, u8"Hello world!"}},

        /* The 'ö' character is encoded with two code units, making the length 5. */
        {u8"Köln", pak::bytes{0x05, 0x00, u8"Köln"}},

        /* Illegal sequences will make it through. */
        {u8"\xFF", pak::bytes{0x01, 0x00, 0xFF}}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto negative_size_bytes = pak::bytes{
        0xFF, 0xFF,

        u8"Negative-sized string"
    };

    auto reader = negative_size_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::negative_size_requested{});

    const auto insufficient_bytes = pak::bytes{
        0x05, 0x00,

        0x01, 0x02, 0x03
    };

    reader = insufficient_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::partial_read{
            .num_bytes_read = 0
        });
}

[[=pak::test]]
constexpr auto test_u16string() -> void {
    static constexpr auto String = [:
        pak::unsanitized::prefixed_u16string(
            pak::int16
        ).constant()
    :];

    pak::test_data_type(String, {
        {u"Hello world!", pak::bytes{
            0x0C, 0x00,

            u8"H", 0x00,
            u8"e", 0x00,
            u8"l", 0x00,
            u8"l", 0x00,
            u8"o", 0x00,
            u8" ", 0x00,
            u8"w", 0x00,
            u8"o", 0x00,
            u8"r", 0x00,
            u8"l", 0x00,
            u8"d", 0x00,
            u8"!", 0x00
        }},

        /* Illegal sequences will make it through. */
        {{0xD800}, pak::bytes{0x01, 0x00, 0x00, 0xD8}}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto negative_size_bytes = pak::bytes{
        0xFF, 0xFF,

        u8"Negative-sized string"
    };

    auto reader = negative_size_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::negative_size_requested{});

    const auto insufficient_bytes = pak::bytes{
        0x05, 0x00,

        0x01, 0x02, 0x03
    };

    reader = insufficient_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::partial_read{
            .num_bytes_read = 1
        });
}

[[=pak::test]]
constexpr auto test_u16string_big_endian() -> void {
    static constexpr auto String = [:
        pak::unsanitized::prefixed_u16string(
            pak::int16,
            std::endian::big
        ).constant()
    :];

    pak::test_data_type(String, {
        {u"Hello world!", pak::bytes{
            0x0C, 0x00,

            0x00, u8"H",
            0x00, u8"e",
            0x00, u8"l",
            0x00, u8"l",
            0x00, u8"o",
            0x00, u8" ",
            0x00, u8"w",
            0x00, u8"o",
            0x00, u8"r",
            0x00, u8"l",
            0x00, u8"d",
            0x00, u8"!"
        }},

        /* Illegal sequences will make it through. */
        {{0xD800}, pak::bytes{0x01, 0x00, 0xD8, 0x00}}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto negative_size_bytes = pak::bytes{
        0xFF, 0xFF,

        u8"Negative-sized string"
    };

    auto reader = negative_size_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::negative_size_requested{});

    const auto insufficient_bytes = pak::bytes{
        0x05, 0x00,

        0x01, 0x02, 0x03
    };

    reader = insufficient_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::partial_read{
            .num_bytes_read = 1
        });
}

[[=pak::test]]
constexpr auto test_u32string() -> void {
    static constexpr auto String = [:
        pak::unsanitized::prefixed_u32string(
            pak::int16
        ).constant()
    :];

    pak::test_data_type(String, {
        {U"Hello world!", pak::bytes{
            0x0C, 0x00,

            u8"H", 0x00, 0x00, 0x00,
            u8"e", 0x00, 0x00, 0x00,
            u8"l", 0x00, 0x00, 0x00,
            u8"l", 0x00, 0x00, 0x00,
            u8"o", 0x00, 0x00, 0x00,
            u8" ", 0x00, 0x00, 0x00,
            u8"w", 0x00, 0x00, 0x00,
            u8"o", 0x00, 0x00, 0x00,
            u8"r", 0x00, 0x00, 0x00,
            u8"l", 0x00, 0x00, 0x00,
            u8"d", 0x00, 0x00, 0x00,
            u8"!", 0x00, 0x00, 0x00
        }},

        /* Illegal sequences will make it through. */
        {{0xD800}, pak::bytes{0x01, 0x00, 0x00, 0xD8, 0x00, 0x00}}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto negative_size_bytes = pak::bytes{
        0xFF, 0xFF,

        u8"Negative-sized string"
    };

    auto reader = negative_size_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::negative_size_requested{});

    const auto insufficient_bytes = pak::bytes{
        0x05, 0x00,

        0x01, 0x02, 0x03
    };

    reader = insufficient_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::partial_read{
            .num_bytes_read = 3
        });
}

[[=pak::test]]
constexpr auto test_u32string_big_endian() -> void {
    static constexpr auto String = [:
        pak::unsanitized::prefixed_u32string(
            pak::int16,
            std::endian::big
        ).constant()
    :];

    pak::test_data_type(String, {
        {U"Hello world!", pak::bytes{
            0x0C, 0x00,

            0x00, 0x00, 0x00, u8"H",
            0x00, 0x00, 0x00, u8"e",
            0x00, 0x00, 0x00, u8"l",
            0x00, 0x00, 0x00, u8"l",
            0x00, 0x00, 0x00, u8"o",
            0x00, 0x00, 0x00, u8" ",
            0x00, 0x00, 0x00, u8"w",
            0x00, 0x00, 0x00, u8"o",
            0x00, 0x00, 0x00, u8"r",
            0x00, 0x00, 0x00, u8"l",
            0x00, 0x00, 0x00, u8"d",
            0x00, 0x00, 0x00, u8"!"
        }},

        /* Illegal sequences will make it through. */
        {{0xD800}, pak::bytes{0x01, 0x00, 0x00, 0x00, 0xD8, 0x00}}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto negative_size_bytes = pak::bytes{
        0xFF, 0xFF,

        u8"Negative-sized string"
    };

    auto reader = negative_size_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::negative_size_requested{});

    const auto insufficient_bytes = pak::bytes{
        0x05, 0x00,

        0x01, 0x02, 0x03
    };

    reader = insufficient_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::partial_read{
            .num_bytes_read = 3
        });
}

int main() {
    pak::test_all();
}
