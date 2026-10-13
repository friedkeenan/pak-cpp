import pak.test;

namespace def {

    struct empty_packet {};

    struct basic_packet {
        pak::field field_one = pak::uint8;
        pak::field field_two = pak::uint16;
    };

    struct not_a_packet {
        int x;
    };

}

[[=pak::test]]
constexpr auto test_collect_packets() -> void {
    static constexpr auto packets = [: pak::collect_packets(^^def) :];

    const auto empty_packet = packets.empty_packet({});

    pak::expect(empty_packet == pak::packet<def::empty_packet>({}));

    const auto basic_packet = packets.basic_packet({
        .field_one = 42,
        .field_two = 666
    });

    pak::expect(basic_packet == pak::packet<def::basic_packet>({
        .field_one = 42,
        .field_two = 666
    }));

    const auto basic_bytes = pak::bytes{
        0x2A,
        0x9A, 0x02
    };

    auto reader = basic_bytes.reader();

    const auto unpack_result = packets.basic_packet.unpack(reader);

    pak::expect(unpack_result.has_value());

    pak::expect(*unpack_result == basic_packet);
}

namespace nested_def {

    struct multiple_nested_packet {
        struct nested_0_packet {
            pak::field nested_0 = pak::uint8;
        };

        struct nested_1_packet {
            pak::field nested_1 = pak::uint16;
        };

        pak::field field_one = pak::uint8;
        pak::field field_two = pak::uint16;
    };

}

[[=pak::test]]
constexpr auto test_collect_packets_nested() -> void {
    static constexpr auto packets = [: pak::collect_packets(^^nested_def) :];

    const auto nested_0 = packets.multiple_nested_packet.nested_0_packet({
        .nested_0 = 0
    });

    pak::expect(nested_0 == pak::packet<nested_def::multiple_nested_packet::nested_0_packet>({
        .nested_0 = 0
    }));

    const auto nested_1 = packets.multiple_nested_packet.nested_1_packet({
        .nested_1 = 1
    });

    pak::expect(nested_1 == pak::packet<nested_def::multiple_nested_packet::nested_1_packet>({
        .nested_1 = 1
    }));
}

struct packet_id {
    int value;

    constexpr auto operator ==(const packet_id &) const -> bool = default;
};

struct other_packet_id {
    int value;

    /* Needed so that there is a common reference between the types. */
    constexpr explicit(false) operator packet_id(this const other_packet_id self) {
        return packet_id(self.value);
    }

    constexpr auto operator ==(const other_packet_id &) const -> bool = default;
};

static_assert(std::equality_comparable_with<packet_id, other_packet_id>);

namespace annotated_def {

    struct [[=packet_id(0)]] id_0 {
        struct [[=packet_id(1)]] nested_id_4 {};
    };

    struct [[=packet_id(1)]] id_1 {};

    struct [[=packet_id(2), =packet_id(3)]] id_2_and_3 {};

    struct [[=packet_id(1)]] id_1_duplicate {};

    struct [[=other_packet_id(4)]] other_id_4 {};

    struct no_id {};

}

constexpr auto packet_name(const auto &collection, const packet_id id) -> std::string_view {
    return collection.visit_with_annotation(id, [](auto packet) {
        static constexpr auto Name = identifier_of(
            packet.definition()
        );

        return Name;
    }).or_else([]() -> std::string_view {
        return "No packet found";
    });
}

[[=pak::test]]
constexpr auto test_visit_with_annotation() -> void {
    static constexpr auto packets = [: pak::collect_packets(^^annotated_def) :];

    pak::expect(packet_name(packets, packet_id(0)) == "id_0");

    const auto id_1_name = packet_name(packets, packet_id(1));

    /* Nested packets will not be visited. */
    pak::expect(id_1_name == "id_1" or id_1_name == "id_1_duplicate");

    pak::expect(packet_name(packets, packet_id(2)) == "id_2_and_3");
    pak::expect(packet_name(packets, packet_id(3)) == "id_2_and_3");

    /* All equality-comparable annotations will be checked. */
    pak::expect(packet_name(packets, packet_id(4)) == "other_id_4");

    pak::expect(packet_name(packets, packet_id(-1)) == "No packet found");

    /* Collected packets with nested packets are themselves packet collections. */
    pak::expect(packet_name(packets.id_0, packet_id(1)) == "nested_id_4");
}

int main() {
    pak::test_all();
}
