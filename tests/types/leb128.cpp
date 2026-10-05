import pak.test;

[[=pak::test]]
constexpr auto test_uleb128() -> void {
    static constexpr auto ULEB128 = [:
        pak::uleb128(^^typename std::uint_least32_t, 32)
            .constant()
    :];

    pak::test_data_type(ULEB128, {
        {0,          pak::bytes{0x00}},
        {1,          pak::bytes{0x01}},
        {2,          pak::bytes{0x02}},
        {127,        pak::bytes{0x7F}},
        {128,        pak::bytes{0x80, 0x01}},
        {255,        pak::bytes{0xFF, 0x01}},
        {256,        pak::bytes{0x80, 0x02}},
        {2147483647, pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0x07}},
        {2147483648, pak::bytes{0x80, 0x80, 0x80, 0x80, 0x08}},
        {4294967295, pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0x0F}}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto too_positive_bytes = pak::bytes{
        /* '2^32' in ULEB128 bytes. */
        0x80, 0x80, 0x80, 0x80, 0x10
    };

    auto reader = too_positive_bytes.reader();

    pak::expect_error(ULEB128.unpack(reader))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 32,
            .is_signed = false
        });

    const auto too_many_bytes = pak::bytes{
        0x80, 0x80, 0x80, 0x80, 0x80
    };

    reader = too_many_bytes.reader();

    pak::expect_error(ULEB128.unpack(reader))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 32,
            .is_signed = false
        });
}

[[=pak::test]]
constexpr auto test_uleb128_value_limits() -> void {
    static constexpr auto ULEB128 = [:
        pak::uleb128(^^int, 8)
            .constant()
    :];

    pak::test_data_type(ULEB128, {
        {0,   pak::bytes{0x00}},
        {1,   pak::bytes{0x01}},
        {2,   pak::bytes{0x02}},
        {127, pak::bytes{0x7F}},
        {128, pak::bytes{0x80, 0x01}},
        {255, pak::bytes{0xFF, 0x01}}
    }).with_info({
        .static_size = std::nullopt
    });

    pak::expect(not ULEB128.is_within_value_range(256));
    pak::expect(not ULEB128.is_within_value_range(-1));

    auto writer = pak::void_writer{};

    pak::expect_error(ULEB128.pack(writer, 256))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 8,
            .is_signed = false
        });

    pak::expect_error(ULEB128.pack(writer, -1))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 8,
            .is_signed = false
        });

    const auto too_positive_bytes = pak::bytes{
        /* '256' in ULEB128 bytes. */
        0x80, 0x02
    };

    auto reader = too_positive_bytes.reader();

    pak::expect_error(ULEB128.unpack(reader))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 8,
            .is_signed = false
        });
}

[[=pak::test]]
constexpr auto test_leb128() -> void {
    static constexpr auto LEB128 = [:
        pak::leb128(^^typename std::int_least32_t, 32)
            .constant()
    :];

    pak::test_data_type(LEB128, {
        {0,          pak::bytes{0x00}},
        {1,          pak::bytes{0x01}},
        {2,          pak::bytes{0x02}},
        {63,         pak::bytes{0x3F}},
        {64,         pak::bytes{0xC0, 0x00}},
        {127,        pak::bytes{0xFF, 0x00}},
        {128,        pak::bytes{0x80, 0x01}},
        {255,        pak::bytes{0xFF, 0x01}},
        {256,        pak::bytes{0x80, 0x02}},
        {8191,       pak::bytes{0xFF, 0x3F}},
        {8192,       pak::bytes{0x80, 0xC0, 0x00}},
        {2147483647, pak::bytes{0xFF, 0xFF, 0xFF, 0xFF, 0x07}},

        {-1,          pak::bytes{0x7F}},
        {-2,          pak::bytes{0x7E}},
        {-63,         pak::bytes{0x41}},
        {-64,         pak::bytes{0x40}},
        {-127,        pak::bytes{0x81, 0x7F}},
        {-128,        pak::bytes{0x80, 0x7F}},
        {-255,        pak::bytes{0x81, 0x7E}},
        {-256,        pak::bytes{0x80, 0x7E}},
        {-8191,       pak::bytes{0x81, 0x40}},
        {-8192,       pak::bytes{0x80, 0x40}},
        {-2147483647, pak::bytes{0x81, 0x80, 0x80, 0x80, 0x78}},
        {-2147483648, pak::bytes{0x80, 0x80, 0x80, 0x80, 0x78}},

        /* This is a real value that caused me trouble in the past. */
        {-9998, pak::bytes{0xF2, 0xB1, 0x7F}}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto too_positive_bytes = pak::bytes{
        /* '2^31' in LEB128 bytes. */
        0x80, 0x80, 0x80, 0x80, 0x08
    };

    auto reader = too_positive_bytes.reader();

    pak::expect_error(LEB128.unpack(reader))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 32,
            .is_signed = true
        });

    const auto too_negative_bytes = pak::bytes{
        /* '-2^31 - 1' in LEB128 bytes. */
        0xFF, 0xFF, 0xFF, 0xFF, 0x77
    };

    reader = too_negative_bytes.reader();

    pak::expect_error(LEB128.unpack(reader))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 32,
            .is_signed = true
        });
}

[[=pak::test]]
constexpr auto test_leb128_value_limits() -> void {
    static constexpr auto LEB128 = [:
        pak::leb128(^^int, 8)
            .constant()
    :];

    pak::test_data_type(LEB128, {
        {0,   pak::bytes{0x00}},
        {1,   pak::bytes{0x01}},
        {2,   pak::bytes{0x02}},
        {127, pak::bytes{0xFF, 0x00}},

        {-1,   pak::bytes{0x7F}},
        {-2,   pak::bytes{0x7E}},
        {-127, pak::bytes{0x81, 0x7F}},
        {-128, pak::bytes{0x80, 0x7F}}
    }).with_info({
        .static_size = std::nullopt
    });

    pak::expect(not LEB128.is_within_value_range(128));
    pak::expect(not LEB128.is_within_value_range(-129));

    auto writer = pak::void_writer{};

    pak::expect_error(LEB128.pack(writer, 128))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 8,
            .is_signed = true
        });

    pak::expect_error(LEB128.pack(writer, -129))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 8,
            .is_signed = true
        });

    const auto too_positive_bytes = pak::bytes{
        /* '128' in LEB128 bytes. */
        0x80, 0x01
    };

    auto reader = too_positive_bytes.reader();

    pak::expect_error(LEB128.unpack(reader))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 8,
            .is_signed = true
        });

    const auto too_negative_bytes = pak::bytes{
        /* '-129' in LEB128 bytes. */
        0xFF, 0x7E
    };

    reader = too_negative_bytes.reader();

    pak::expect_error(LEB128.unpack(reader))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 8,
            .is_signed = true
        });
}

int main() {
    pak::test_all();
}
