import pak.test;

struct basic_packet {
    pak::field field_one = pak::uint8;
    pak::field field_two = pak::uint16;
};

[[=pak::test]]
constexpr auto test_subpacket() -> void {
    static constexpr auto SubPacket = [:
        pak::subpacket(^^basic_packet)
            .constant()
    :];

    pak::test_data_type(SubPacket, {
        {{{.field_one = 1, .field_two = 2}}, pak::bytes{
            0x01,
            0x02, 0x00
        }}
    }).with_info({
        .static_size = 3
    });
}

[[=pak::test]]
constexpr auto test_dynamic_sized_subpacket() -> void {
    struct dynamic_packet {
        pak::field value = pak::uleb128(^^int, 8);
    };

    static constexpr auto SubPacket = [:
        pak::subpacket(^^dynamic_packet)
            .constant()
    :];

    pak::test_data_type(SubPacket, {
        {{{.value = 127}}, pak::bytes{0x7F}},
        {{{.value = 128}}, pak::bytes{0x80, 0x01}}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto too_many_bytes = pak::bytes{
        0x80, 0x80
    };

    auto reader = too_many_bytes.reader();

    pak::expect_error(SubPacket.unpack(reader))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 8,
            .is_signed = false
        });

    auto writer = pak::void_writer{};

    pak::expect_error(SubPacket.pack(writer, {{.value = -1}}))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 8,
            .is_signed = false
        });
}

[[=pak::test]]
constexpr auto test_subpacket_field() -> void {
    struct wrapped_packet {
        pak::field value = pak::uint8;
    };

    struct wrapping_packet {
        pak::field wrapped = ^^wrapped_packet;
    };

    const auto bytes = pak::bytes{0x01};

    auto reader = bytes.reader();

    const auto unpacked_result = pak::packet<wrapping_packet>::unpack(reader);

    pak::expect(unpacked_result.has_value());

    pak::expect(unpacked_result->wrapped.value == 1);
}

[[=pak::test]]
constexpr auto test_nested_subpacket() -> void {
    struct top_level_packet {
        struct next_level_packet {
            struct bottom_level_packet {
                pak::field value = pak::uint8;
            };

            pak::field bottom = ^^bottom_level_packet;
        };

        pak::field next = ^^next_level_packet;
    };

    const auto bytes = pak::bytes{0x01};

    auto reader = bytes.reader();

    const auto unpacked_result = pak::packet<top_level_packet>::unpack(reader);

    pak::expect(unpacked_result.has_value());

    pak::expect(unpacked_result->next.bottom.value == 1);
}

int main() {
    pak::test_all();
}
