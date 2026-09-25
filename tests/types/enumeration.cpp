import pak.test;

enum class correctness : bool {
    incorrect = false,
    correct   = true
};

[[=pak::test]]
constexpr auto test_bool_enum_with_bool() -> void {
    static constexpr auto Enum = [:
        pak::basic_enum(pak::boolean, ^^correctness)
            .constant()
    :];

    pak::test_data_type(Enum, {
        {correctness::incorrect, pak::bytes{0x00}},
        {correctness::correct,   pak::bytes{0x01}}
    }).with_info({
        .static_size = 1
    });
}

[[=pak::test]]
constexpr auto test_bool_enum_with_int8() -> void {
    static constexpr auto Enum = [:
        pak::basic_enum(pak::int8, ^^correctness)
            .constant()
    :];

    pak::test_data_type(Enum, {
        {correctness::incorrect, pak::bytes{0x00}},
        {correctness::correct,   pak::bytes{0x01}}
    }).with_info({
        .static_size = 1
    });

    const auto exceed_max_bytes = pak::bytes{0x02};

    auto reader = exceed_max_bytes.reader();

    pak::expect_error(Enum.unpack(reader))
        .is(pak::error::underlying_value_exceeded_enum{});

    const auto exceed_min_bytes = pak::bytes{0xFF};

    reader = exceed_min_bytes.reader();

    pak::expect_error(Enum.unpack(reader))
        .is(pak::error::underlying_value_exceeded_enum{});
}

enum class coolness : unsigned int {
    uncool = 0,
    kinda_cool = 1
};

[[=pak::test]]
constexpr auto test_uint_enum_with_bool() -> void {
    static constexpr auto Enum = [:
        pak::basic_enum(pak::boolean, ^^coolness)
            .constant()
    :];

    pak::test_data_type(Enum, {
        {coolness::uncool,     pak::bytes{0x00}},
        {coolness::kinda_cool, pak::bytes{0x01}},
    }).with_info({
        .static_size = 1
    });

    auto writer = pak::void_writer{};

    pak::expect_error(Enum.pack(writer, coolness{2}))
        .is(pak::error::enum_exceeded_underlying_value{});
}

[[=pak::test]]
constexpr auto test_uint_enum_with_int16() -> void {
    static constexpr auto Enum = [:
        pak::basic_enum(pak::int16, ^^coolness)
            .constant()
    :];

    pak::test_data_type(Enum, {
        {coolness::uncool,     pak::bytes{0x00, 0x00}},
        {coolness::kinda_cool, pak::bytes{0x01, 0x00}},
        {coolness{2},          pak::bytes{0x02, 0x00}}
    }).with_info({
        .static_size = 2
    });

    const auto exceed_min_bytes = pak::bytes{0xFF, 0xFF};

    auto reader = exceed_min_bytes.reader();

    pak::expect_error(Enum.unpack(reader))
        .is(pak::error::underlying_value_exceeded_enum{});
}

enum class temperature : int {};

[[=pak::test]]
constexpr auto test_int_enum_with_bool() -> void {
    static constexpr auto Enum = [:
        pak::basic_enum(pak::boolean, ^^temperature)
            .constant()
    :];

    pak::test_data_type(Enum, {
        {temperature{0}, pak::bytes{0x00}},
        {temperature{1}, pak::bytes{0x01}}
    }).with_info({
        .static_size = 1
    });

    auto writer = pak::void_writer{};

    pak::expect_error(Enum.pack(writer, temperature{2}))
        .is(pak::error::enum_exceeded_underlying_value{});

    pak::expect_error(Enum.pack(writer, temperature{-1}))
        .is(pak::error::enum_exceeded_underlying_value{});
}

[[=pak::test]]
constexpr auto test_int_enum_with_uint16() -> void {
    static constexpr auto Enum = [:
        pak::basic_enum(pak::uint16, ^^temperature)
            .constant()
    :];

    pak::test_data_type(Enum, {
        {temperature{0}, pak::bytes{0x00, 0x00}},
        {temperature{1}, pak::bytes{0x01, 0x00}},
        {temperature{2}, pak::bytes{0x02, 0x00}}
    }).with_info({
        .static_size = 2
    });

    auto writer = pak::void_writer{};

    pak::expect_error(Enum.pack(writer, temperature{-1}))
        .is(pak::error::enum_exceeded_underlying_value{});
}

int main() {
    pak::test_all();
}
