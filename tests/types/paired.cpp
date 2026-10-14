import pak.test;

[[=pak::test]]
constexpr auto test_paired() -> void {
    static constexpr auto Pair = [:
        pak::paired(pak::uint16, pak::uint8)
            .constant()
    :];

    pak::test_data_type(Pair, {
        {{1, 2}, pak::bytes{0x01, 0x00, 0x02}},

        {{32767, 127}, pak::bytes{0xFF, 0x7F, 0x7F}}
    }).with_info({
        .static_size = 3
    });
}

[[=pak::test]]
constexpr auto test_paired_dynamic() -> void {
    static constexpr auto Pair = [:
        pak::paired(pak::uint8, pak::uleb128(^^int, 8))
            .constant()
    :];

    pak::test_data_type(Pair, {
        {{1,   2},   pak::bytes{0x01, 0x02}},
        {{127, 127}, pak::bytes{0x7F, 0x7F}},
        {{128, 128}, pak::bytes{0x80, 0x80, 0x01}},
        {{255, 255}, pak::bytes{0xFF, 0xFF, 0x01}}
    }).with_info({
        .static_size = std::nullopt
    });
}

[[=pak::test]]
constexpr auto test_paired_errors() -> void {
    static constexpr auto Pair = [:
        pak::paired(pak::uleb128(^^int, 1), pak::uleb128(^^int, 2))
            .constant()
    :];

    const auto invalid_first_bytes = pak::bytes{
        0x80, 0x01
    };

    auto reader = invalid_first_bytes.reader();

    pak::expect_error(Pair.unpack(reader))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 1,
            .is_signed = false
        });

    const auto invalid_second_bytes = pak::bytes{
        0x01, 0x80, 0x80
    };

    reader = invalid_second_bytes.reader();

    pak::expect_error(Pair.unpack(reader))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 2,
            .is_signed = false
        });

    auto writer = pak::void_writer{};

    pak::expect_error(Pair.pack(writer, {-1, 0}))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 1,
            .is_signed = false
        });

    pak::expect_error(Pair.pack(writer, {0, -1}))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 2,
            .is_signed = false
        });
}

int main() {
    pak::test_all();
}
