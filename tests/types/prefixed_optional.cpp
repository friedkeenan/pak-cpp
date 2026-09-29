import pak.test;

[[=pak::test]]
constexpr auto test_optional_uint8() -> void {
    static constexpr auto Optional = [:
        pak::optional(pak::uint8, pak::boolean)
            .constant()
    :];

    pak::test_data_type(Optional, {
        {std::nullopt, pak::bytes{0x00}},

        {1, pak::bytes{0x01, 0x01}},
        {2, pak::bytes{0x01, 0x02}}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto lying_bytes = pak::bytes{0x01};

    auto reader = lying_bytes.reader();

    pak::expect_error(Optional.unpack(reader))
        .is(pak::error::partial_read{
            .num_bytes_read = 0
        });
}

[[=pak::test]]
constexpr auto test_optional_optional_uint8() -> void {
    static constexpr auto Optional = [:
        pak::optional(
            pak::optional(pak::uint8, pak::boolean),
            pak::boolean
        ).constant()
    :];

    using InnerOpt = std::optional<std::uint_least8_t>;

    pak::test_data_type(Optional, {
        {std::nullopt, pak::bytes{0x00}},

        {InnerOpt{std::nullopt}, pak::bytes{0x01, 0x00}},

        {InnerOpt{2}, pak::bytes{0x01, 0x01, 0x02}}
    }).with_info({
        .static_size = std::nullopt
    });
}

[[=pak::test]]
constexpr auto test_optional_prefixed_array() -> void {
    static constexpr auto Optional = [:
        pak::optional(pak::uint8[pak::uint16], pak::boolean)
            .constant()
    :];

    using InnerArray = std::vector<std::uint_least8_t>;

    pak::test_data_type(Optional, {
        {std::nullopt, pak::bytes{0x00}},

        {InnerArray{0, 1, 2}, pak::bytes{0x01, 0x03, 0x00, 0x00, 0x01, 0x02}}
    }).with_info({
        .static_size = std::nullopt
    });

    const auto too_few_bytes = pak::bytes{
        0x01,

        0x02, 0x00,

        /* Only one element, but needs two. */
        0x01
    };

    auto reader = too_few_bytes.reader();

    pak::expect_error(Optional.unpack(reader))
        .is(pak::error::partial_read{
            .num_bytes_read = 0
        });
}

int main() {
    pak::test_all();
}
