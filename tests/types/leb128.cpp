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

    const auto excessive_value_bytes = pak::bytes{
        /* '2^32' in ULEB128 bytes. */
        0x80, 0x80, 0x80, 0x80, 0x10
    };

    auto reader = excessive_value_bytes.reader();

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
}

int main() {
    pak::test_all();
}
