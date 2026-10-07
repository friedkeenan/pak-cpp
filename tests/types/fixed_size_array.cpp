import pak.test;

[[=pak::test]]
constexpr auto test_uint8_array() -> void {
    static constexpr auto Array = [:
        pak::uint8[4].constant()
    :];

    pak::test_data_type(Array, {
        {{0, 1, 2, 3}, pak::bytes{0x00, 0x01, 0x02, 0x03}}
    }).with_info({
        .static_size = 4
    });
}

[[=pak::test]]
constexpr auto test_uint16_array() -> void {
    static constexpr auto Array = [:
        pak::uint16[2].constant()
    :];

    pak::test_data_type(Array, {
        {{42, 666}, pak::bytes{0x2A, 0x00, 0x9A, 0x02}}
    }).with_info({
        .static_size = 4
    });
}

constexpr inline auto uint24 = pak::types::integer<std::int_least32_t, {
    .endian    = std::endian::little,
    .bit_width = 24,
    .is_signed = false
}>{};

[[=pak::test]]
constexpr inline auto test_uint24_array() -> void {
    static constexpr auto Array = [:
        uint24[2].constant()
    :];

    pak::test_data_type(Array, {
        {{1, 2}, pak::bytes{0x01, 0x00, 0x00, 0x02, 0x00, 0x00}}
    }).with_info({
        .static_size = 6
    });

    auto writer = pak::void_writer{};

    pak::expect_error(Array.pack(writer, {1, -1}))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 24,
            .is_signed = false
        });
}

[[=pak::test]]
constexpr auto test_zero_size() -> void {
    static constexpr auto Array = [:
        pak::uint8[0].constant()
    :];

    pak::test_data_type(Array, {
        {{}, pak::bytes{}}
    }).with_info({
        .static_size = 0
    });
}

[[=pak::test]]
constexpr auto test_unpack_error() -> void {
    static constexpr auto Array = [:
        pak::uleb128(^^int, 7)[2].constant()
    :];

    const auto invalid_bytes = pak::bytes{
        /* A 7-bit ULEB128 cannot exceed one byte. */
        0x80, 0x00,
        0x00
    };

    auto reader = invalid_bytes.reader();

    pak::expect_error(Array.unpack(reader))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 7,
            .is_signed = false
        });
}

[[=pak::test]]
constexpr auto test_multidimensional_array() -> void {
    static constexpr auto Array = [:
        pak::uint8[2][4].constant()
    :];

    using InnerArray = std::array<std::uint_least8_t, 2>;

    pak::test_data_type(Array, {
        {
            {
                InnerArray{0, 1},
                InnerArray{2, 3},
                InnerArray{4, 5},
                InnerArray{6, 7}
            },

            pak::bytes{
                0x00, 0x01,
                0x02, 0x03,
                0x04, 0x05,
                0x06, 0x07
            }
        }
    }).with_info({
        .static_size = 8
    });
}

[[=pak::test]]
constexpr auto test_multidimensional_prefixed_array() -> void {
    static constexpr auto Array = [:
        pak::uint8[pak::uint16][2].constant()
    :];

    using InnerArray = std::vector<std::uint_least8_t>;

    pak::test_data_type(Array, {
        {
            {
                InnerArray{0, 1, 2},
                InnerArray{3, 4}
            },

            pak::bytes{
                0x03, 0x00, 0x00, 0x01, 0x02,
                0x02, 0x00, 0x03, 0x04
            }
        }
    }).with_info({
        .static_size = std::nullopt
    });
}

[[=pak::test]]
constexpr auto test_array_unpack_error() -> void {
    static constexpr auto Array = [:
        pak::uint16[2].constant()
    :];

    /* Only 3 bytes long, but the array needs 4 bytes. */
    const auto bytes = pak::bytes{0x00, 0x01, 0x02};

    auto reader = bytes.reader();

    pak::expect_error(Array.unpack(reader))
        .is(pak::error::partial_read{
            /*
                The partial read refers only to
                one read call, which receives
                only 1 byte of the 2 needed.
            */
            .num_bytes_read = 1
        });
}

[[=pak::test]]
constexpr auto test_zero_size_array() -> void {
    static constexpr auto Array = [:
        pak::uint8[0].constant()
    :];

    pak::test_data_type(Array, {
        {{}, pak::bytes{}}
    }).with_info({
        .static_size = 0
    });
}

int main() {
    pak::test_all();
}
