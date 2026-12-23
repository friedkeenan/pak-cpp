/*
    NOTE: For some reason, GCC thinks in this file
    that when packing a 'pak::subpacket_set' with
    a 'pak::append_writer', that writing could
    overflow when calling the 'append_range' method
    specifically. I am so certain that it is wrong.

    And so we disable the diagnostic here.

    TODO: It's probably worth making a more generic macro for this.
*/
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstringop-overflow"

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

[[=pak::test]]
constexpr auto test_subpacket_set() -> void {
    struct [[=0]] zero_packet {
        pak::field string = pak::prefixed_u8string(pak::uint8);
    };

    struct [[=1]] one_packet {
        pak::field array = pak::uint8[pak::uint16];
    };

    struct [[=2]] two_packet {
        pak::field number = pak::uleb128(^^int, 8);
    };

    static constexpr auto SubPacketSet = [:
        pak::subpacket_set(pak::uint8, {
            ^^zero_packet,
            ^^one_packet,
            ^^two_packet
        }).constant()
    :];

    pak::test_data_type(SubPacketSet, {
        {
            pak::packet<zero_packet>({
                .string = u8"Test string"
            }),

            pak::bytes{
                0x00,
                0x0B, u8"Test string"
            }
        },

        {
            pak::packet<one_packet>({
                .array = {1, 2, 3}
            }),

            pak::bytes{
                0x01,
                0x03, 0x00,
                0x01, 0x02, 0x03
            }
        },

        {
            pak::packet<two_packet>({
                .number = 128
            }),

            pak::bytes{
                0x02,
                0x80, 0x01
            }
        }
    }).with_info({
        .static_size = std::nullopt
    });

    const auto invalid_discriminant_bytes = pak::bytes{
        0x03, u8"Some unknown data"
    };

    auto reader = invalid_discriminant_bytes.reader();

    pak::expect_error(SubPacketSet.unpack(reader))
        .is(pak::error::no_available_subpacket{});
}

[[=pak::test]]
constexpr auto test_subpacket_set_static_size() -> void {
    struct [[=0]] zero_packet {
        pak::field number_1 = pak::uint8;
        pak::field number_2 = pak::uint8;
    };

    struct [[=1]] one_packet {
        pak::field number = pak::uint16;
    };

    static constexpr auto SubPacketSet = [:
        pak::subpacket_set(pak::uint8, {
            ^^zero_packet,
            ^^one_packet
        }).constant()
    :];

    pak::test_data_type(SubPacketSet, {
        {
            pak::packet<zero_packet>({
                .number_1 = 1,
                .number_2 = 2
            }),

            pak::bytes{
                0x00,
                0x01, 0x02
            }
        },

        {
            pak::packet<one_packet>({
                .number = 3
            }),

            pak::bytes{
                0x01,
                0x03, 0x00
            }
        }
    }).with_info({
        .static_size = 3
    });
}

int main() {
    pak::test_all();
}
