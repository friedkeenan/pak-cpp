import pak.test;

[[=pak::test]]
constexpr auto test_optional_uint8() -> void {
    static constexpr auto Optional = [:
        pak::optional(pak::uint8).constant()
    :];

    pak::test_data_type(Optional, {
        {std::nullopt, pak::bytes{}},

        {0, pak::bytes{0x00}},
        {1, pak::bytes{0x01}}
    }).with_info({
        .static_size = std::nullopt
    });
}

[[=pak::test]]
constexpr auto test_optional_uint16() -> void {
    static constexpr auto Optional = [:
        pak::optional(pak::uint16).constant()
    :];

    pak::test_data_type(Optional, {
        {std::nullopt, pak::bytes{}},

        {0, pak::bytes{0x00, 0x00}},
        {1, pak::bytes{0x01, 0x00}}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto not_enough_bytes = pak::bytes{0x02};

    auto reader = not_enough_bytes.reader();

    pak::expect_error(Optional.unpack(reader))
        .is(pak::error::partial_read{
            .num_bytes_read = 1
        });
}

[[=pak::test]]
constexpr auto test_optional_optional_uint8() -> void {
    static constexpr auto Optional = [:
        pak::optional(
            pak::optional(pak::uint8)
        ).constant()
    :];

    using InnerOpt = std::optional<std::uint_least8_t>;

    pak::test_data_type(Optional, {
        {std::nullopt, pak::bytes{}},

        {InnerOpt{1}, pak::bytes{0x01}}
    }).with_info({
        .static_size = std::nullopt
    });

    auto bytes = std::vector<pak::byte>();

    auto writer = pak::iterator_writer(std::back_inserter(bytes));

    const auto pack_result = Optional.pack(writer, InnerOpt{std::nullopt});

    pak::expect(pack_result.has_value());

    pak::expect(bytes.empty());
}

int main() {
    pak::test_all();
}
