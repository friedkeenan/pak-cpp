import pak.test;

[[=pak::test.exclude_runtime()]]
consteval auto test_is_packet_definition() -> void {
    struct empty_packet {};

    pak::expect(pak::is_packet_definition(^^empty_packet));

    struct basic_packet {
        pak::field field_one = pak::uint8;
        pak::field field_two = pak::uint16;
    };

    pak::expect(pak::is_packet_definition(^^basic_packet));

    struct inheriting_packet : basic_packet {
        pak::field field_three = pak::uint32;
    };

    pak::expect(pak::is_packet_definition(^^inheriting_packet));

    struct multi_inheriting_packet : basic_packet, empty_packet {
        pak::field field_three = pak::uint32;
    };

    pak::expect(pak::is_packet_definition(^^multi_inheriting_packet));
}

struct static_field_packet {
    static constexpr pak::field field_one = pak::uint8;
};

struct static_data_member_packet {
    static constexpr int blah = 42;

    pak::field field_one = pak::uint8;
};

[[=pak::test.exclude_runtime()]]
consteval auto test_not_is_packet_definition() -> void {
    pak::expect(not pak::is_packet_definition(std::meta::reflect_constant(1)));

    pak::expect(not pak::is_packet_definition(^^int));

    union union_packet {
        pak::field field_one = pak::uint8;
    };

    pak::expect(not pak::is_packet_definition(^^union_packet));

    struct normal_struct {
        int x = 0;
    };

    pak::expect(not pak::is_packet_definition(^^normal_struct));

    struct bad_inheriting_packet : normal_struct {
        pak::field field_one = pak::uint8;
    };

    pak::expect(not pak::is_packet_definition(^^bad_inheriting_packet));

    struct default_constructor_packet {
        pak::field field_one = pak::uint8;

        default_constructor_packet() = default;
    };

    pak::expect(not pak::is_packet_definition(^^default_constructor_packet));

    struct missing_initializer_packet {
        pak::field field_one;
    };

    pak::expect(not pak::is_packet_definition(^^missing_initializer_packet));

    struct mixed_packet {
        pak::field field_one = pak::uint8;

        int field_two = 0;
    };

    pak::expect(not pak::is_packet_definition(^^mixed_packet));

    pak::expect(not pak::is_packet_definition(^^static_field_packet));
    pak::expect(not pak::is_packet_definition(^^static_data_member_packet));
}

[[=pak::test.exclude_runtime()]]
consteval auto test_fields_of() -> void {
    struct empty_packet {};

    pak::expect(pak::fields_of(^^empty_packet) == std::vector<pak::packet_field_info>{
        /* ... */
    });

    struct basic_packet {
        pak::field field_one = pak::uint8;
        pak::field field_two = pak::uint16;
    };

    pak::expect(pak::fields_of(^^basic_packet) == std::vector<pak::packet_field_info>{
        {"field_one", pak::uint8},
        {"field_two", pak::uint16}
    });

    struct inheriting_packet : basic_packet {
        pak::field field_three = pak::uint32;
    };

    pak::expect(pak::fields_of(^^inheriting_packet) == std::vector<pak::packet_field_info>{
        {"field_one",   pak::uint8},
        {"field_two",   pak::uint16},
        {"field_three", pak::uint32}
    });

    struct other_packet {
        pak::field other_field = pak::uint8[4];
    };

    struct multi_inheriting_packet : basic_packet, other_packet {
        pak::field field_three = pak::uint32;
    };

    pak::expect(pak::fields_of(^^multi_inheriting_packet) == std::vector<pak::packet_field_info>{
        {"field_one",   pak::uint8},
        {"field_two",   pak::uint16},
        {"other_field", pak::uint8[4]},
        {"field_three", pak::uint32}
    });
}

struct basic_packet {
    pak::field field_one = pak::uint8;
    pak::field field_two = pak::uint16;
};

[[=pak::test]]
constexpr auto test_construct_packet() -> void {
    const auto packet = pak::packet<basic_packet>({
        .field_one = 42,
        .field_two = 666
    });

    static_assert(std::same_as<
        decltype(packet.field_one),

        std::uint_least8_t
    >);

    static_assert(std::same_as<
        decltype(packet.field_two),

        std::uint_least16_t
    >);

    pak::expect(packet.field_one == 42);
    pak::expect(packet.field_two == 666);

    const auto list_initialized = pak::packet<basic_packet>({
        42, 666
    });

    pak::expect(list_initialized.field_one == 42);
    pak::expect(list_initialized.field_two == 666);
}

[[=pak::test]]
constexpr auto test_equality() -> void {
    const auto packet_1 = pak::packet<basic_packet>({
        .field_one = 42,
        .field_two = 666
    });

    const auto packet_2 = pak::packet<basic_packet>({
        .field_one = 43,
        .field_two = 667
    });

    pak::expect(packet_1 == packet_1);
    pak::expect(not (packet_1 != packet_1));

    pak::expect(not (packet_1 == packet_2));
    pak::expect(packet_1 != packet_2);
}

[[=pak::test.exclude_runtime()]]
consteval auto test_static_size() -> void {
    pak::expect(pak::packet<basic_packet>::has_static_size());
    pak::expect(pak::packet<basic_packet>::static_size() == 3);

    struct dynamic_packet {
        pak::field array = pak::uint8[pak::uint16];
    };

    pak::expect(not pak::packet<dynamic_packet>::has_static_size());
}

[[=pak::test]]
constexpr auto test_unpack() -> void {
    const auto bytes = pak::bytes{
        0x2A,
        0x9A, 0x02
    };

    auto reader = bytes.reader();

    const auto unpacked_result = pak::packet<basic_packet>::unpack(reader);

    pak::expect(unpacked_result.has_value());

    pak::expect(*unpacked_result == pak::packet<basic_packet>({
        .field_one = 42,
        .field_two = 666
    }));
}

struct fallible_packet {
    pak::field fallible = pak::uleb128(^^int, 7);
};

[[=pak::test]]
constexpr auto test_unpack_failure() -> void {
    const auto invalid_bytes = pak::bytes{
        /* A 7-bit ULEB128 cannot exceed one byte. */
        0x80, 0x00
    };

    auto reader = invalid_bytes.reader();

    pak::expect_error(pak::packet<fallible_packet>::unpack(reader))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 7,
            .is_signed = false
        });
}

[[=pak::test]]
constexpr auto test_pack() -> void {
    const auto packet = pak::packet<basic_packet>({
        .field_one = 42,
        .field_two = 666
    });

    auto packed_bytes = std::vector<pak::byte>();
    auto writer       = pak::iterator_writer(std::back_inserter(packed_bytes));

    const auto pack_result = packet.pack(writer);

    pak::expect(pack_result.has_value());

    pak::expect(packed_bytes == pak::bytes{
        0x2A,
        0x9A, 0x02
    });
}

[[=pak::test]]
constexpr auto test_pack_failure() -> void {
    const auto packet = pak::packet<fallible_packet>({
        /*
            A negative number can fit in the value
            type, but cannot be packed to a ULEB128.
        */
        .fallible = -1
    });

    auto writer = pak::void_writer{};

    pak::expect_error(packet.pack(writer))
        .is(pak::error::exceeded_integer_range{
            .bit_width = 7,
            .is_signed = false
        });
}

[[=pak::test]]
constexpr auto test_pack_to_vector() -> void {
    const auto packet = pak::packet<basic_packet>({
        .field_one = 42,
        .field_two = 666
    });

    const auto packed_result = packet.pack_to_vector();

    pak::expect(packed_result.has_value());

    pak::expect(*packed_result == pak::bytes{
        0x2A,
        0x9A, 0x02
    });
}

[[=pak::test]]
constexpr auto test_pack_to_array() -> void {
    const auto packet = pak::packet<basic_packet>({
        .field_one = 42,
        .field_two = 666
    });

    const auto packed_result = packet.pack_to_array();

    pak::expect(packed_result.has_value());

    pak::expect(*packed_result == pak::bytes{
        0x2A,
        0x9A, 0x02
    });
}

int main() {
    pak::test_all();
}
