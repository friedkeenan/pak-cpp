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

struct packet_id {
    int value;

    constexpr auto operator ==(const packet_id &) const -> bool = default;
};

namespace annotated_def {

    struct [[=packet_id(0)]] id_0 {};

    struct [[=packet_id(1)]] id_1 {};

    struct [[=packet_id(2), =packet_id(3)]] id_2_and_3 {};

    struct [[=packet_id(1)]] id_1_duplicate {};

    struct no_id {};

}

constexpr auto packet_name(packet_id id) -> std::string_view {
    static constexpr auto packets = [: pak::collect_packets(^^annotated_def) :];

    return packets.visit_with_annotation(id, [](auto packet) {
        static constexpr auto Name = identifier_of(
            dealias(^^typename decltype(packet)::definition)
        );

        return Name;
    }).or_else([]() -> std::string_view {
        return "No packet found";
    });
}

[[=pak::test]]
constexpr auto test_visit_with_annotation() -> void {
    pak::expect(packet_name(packet_id(0)) == "id_0");

    pak::expect(packet_name(packet_id(1)) == "id_1");

    pak::expect(packet_name(packet_id(2)) == "id_2_and_3");
    pak::expect(packet_name(packet_id(3)) == "id_2_and_3");

    pak::expect(packet_name(packet_id(4)) == "No packet found");
}

int main() {
    pak::test_all();
}
