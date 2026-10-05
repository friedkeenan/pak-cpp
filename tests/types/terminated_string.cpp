import pak.test;

[[=pak::test]]
constexpr auto test_u8string() -> void {
    static constexpr auto String = pak::terminated_u8string;

    pak::test_data_type(String, {
        {u8"Hello world!", pak::bytes{u8"Hello world!", 0x00}},

        {u8"Köln", pak::bytes{u8"Köln", 0x00}}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto unterminated_bytes = pak::bytes{
        u8"Oops"
    };

    auto reader = unterminated_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::partial_read{
            .num_bytes_read = 0
        });

    const auto invalid_bytes = pak::bytes{
        u8"a", 0xFF, u8"b", 0x00
    };

    reader = invalid_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    auto writer = pak::void_writer{};

    pak::expect_error(
        String.pack(writer, std::u8string{
            u8'a', 0xFF, u8'b'
        })
    ).is(pak::error::invalid_utf_sequence{
        .position = 1
    });
}

[[=pak::test]]
constexpr auto test_u8string_big_endian() -> void {
    static constexpr auto String = pak::terminated_u8string.big_endian();

    pak::test_data_type(String, {
        {u8"Hello world!", pak::bytes{u8"Hello world!", 0x00}},

        {u8"Köln", pak::bytes{u8"Köln", 0x00}}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto unterminated_bytes = pak::bytes{
        u8"Oops"
    };

    auto reader = unterminated_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::partial_read{
            .num_bytes_read = 0
        });

    const auto invalid_bytes = pak::bytes{
        u8"a", 0xFF, u8"b", 0x00
    };

    reader = invalid_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    auto writer = pak::void_writer{};

    pak::expect_error(
        String.pack(writer, std::u8string{
            u8'a', 0xFF, u8'b'
        })
    ).is(pak::error::invalid_utf_sequence{
        .position = 1
    });
}

[[=pak::test]]
constexpr auto test_u16string() -> void {
    static constexpr auto String = pak::terminated_u16string;

    pak::test_data_type(String, {
        {u"Hello world!", pak::bytes{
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
            u8"!", 0x00,

            0x00, 0x00
        }}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto unterminated_bytes = pak::bytes{
        0x01, 0x02, 0x03, 0x04
    };

    auto reader = unterminated_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::partial_read{
            .num_bytes_read = 0
        });

    const auto invalid_bytes = pak::bytes{
        u8"a", 0x00,
        0x00,  0xD8,
        u8"b", 0x00,

        0x00, 0x00
    };

    reader = invalid_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    auto writer = pak::void_writer{};

    pak::expect_error(
        String.pack(writer, std::u16string{
            u'a', 0xD800, u'b'
        })
    ).is(pak::error::invalid_utf_sequence{
        .position = 1
    });
}

[[=pak::test]]
constexpr auto test_u16string_big_endian() -> void {
    static constexpr auto String = pak::terminated_u16string.big_endian();

    pak::test_data_type(String, {
        {u"Hello world!", pak::bytes{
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
            0x00, u8"!",

            0x00, 0x00
        }}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto unterminated_bytes = pak::bytes{
        0x01, 0x02, 0x03, 0x04
    };

    auto reader = unterminated_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::partial_read{
            .num_bytes_read = 0
        });

    const auto invalid_bytes = pak::bytes{
        0x00, u8"a",
        0xD8, 0x00,
        0x00, u8"b",

        0x00, 0x00
    };

    reader = invalid_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    auto writer = pak::void_writer{};

    pak::expect_error(
        String.pack(writer, std::u16string{
            u'a', 0xD800, u'b'
        })
    ).is(pak::error::invalid_utf_sequence{
        .position = 1
    });
}

[[=pak::test]]
constexpr auto test_u32string() -> void {
    static constexpr auto String = pak::terminated_u32string;

    pak::test_data_type(String, {
        {U"Hello world!", pak::bytes{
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
            u8"!", 0x00, 0x00, 0x00,

            0x00, 0x00, 0x00, 0x00
        }}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto unterminated_bytes = pak::bytes{
        0x01, 0x02, 0x03, 0x04
    };

    auto reader = unterminated_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::partial_read{
            .num_bytes_read = 0
        });

    const auto invalid_bytes = pak::bytes{
        u8"a", 0x00, 0x00, 0x00,
        0x00,  0xD8, 0x00, 0x00,
        u8"b", 0x00, 0x00, 0x00,

        0x00, 0x00, 0x00, 0x00
    };

    reader = invalid_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    auto writer = pak::void_writer{};

    pak::expect_error(
        String.pack(writer, std::u32string{
            u'a', 0xD800, u'b'
        })
    ).is(pak::error::invalid_utf_sequence{
        .position = 1
    });
}

[[=pak::test]]
constexpr auto test_u32string_big_endian() -> void {
    static constexpr auto String = pak::terminated_u32string.big_endian();

    pak::test_data_type(String, {
        {U"Hello world!", pak::bytes{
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
            0x00, 0x00, 0x00, u8"!",

            0x00, 0x00, 0x00, 0x00
        }}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto unterminated_bytes = pak::bytes{
        0x01, 0x02, 0x03, 0x04
    };

    auto reader = unterminated_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::partial_read{
            .num_bytes_read = 0
        });

    const auto invalid_bytes = pak::bytes{
        0x00, 0x00, 0x00, u8"a",
        0x00, 0x00, 0xD8, 0x00,
        0x00, 0x00, 0x00, u8"b",

        0x00, 0x00, 0x00, 0x00
    };

    reader = invalid_bytes.reader();

    pak::expect_error(String.unpack(reader))
        .is(pak::error::invalid_utf_sequence{
            .position = 1
        });

    auto writer = pak::void_writer{};

    pak::expect_error(
        String.pack(writer, std::u32string{
            u'a', 0xD800, u'b'
        })
    ).is(pak::error::invalid_utf_sequence{
        .position = 1
    });
}

[[=pak::test]]
constexpr auto test_specify_terminator() -> void {
    static constexpr auto String = (
        pak::terminated_u8string
            .with_terminator(u8'W')
    );

    pak::test_data_type(String, {
        {u8"Hello!", pak::bytes{u8"Hello!W"}}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto terminated_bytes = pak::bytes{
        u8"First!W", u8"Second!W", u8"Some other data"
    };

    auto reader = terminated_bytes.reader();

    auto unpack_result = String.unpack(reader);

    pak::expect(unpack_result.has_value());
    pak::expect(*unpack_result == u8"First!");

    unpack_result = String.unpack(reader);

    pak::expect(unpack_result.has_value());
    pak::expect(*unpack_result == u8"Second!");

    pak::expect(not reader.is_at_end());
}

int main() {
    pak::test_all();
}
