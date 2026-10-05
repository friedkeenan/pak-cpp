import pak.test;

[[=pak::test]]
constexpr auto test_boolean() -> void {
    pak::test_data_type(pak::boolean, {
        {false, pak::bytes{0x00}},
        {true,  pak::bytes{0x01}}
    }).with_info({
        .static_size = 1
    });

    /* Non-zero values other than 1 also serialize to 'true'. */
    const auto non_zero_bytes = pak::bytes{0x42};

    auto reader = non_zero_bytes.reader();

    const auto unpack_result = pak::boolean.unpack(reader);

    pak::expect(unpack_result.has_value());
    pak::expect(*unpack_result == true);
}

[[=pak::test]]
constexpr auto test_logical_not() -> void {
    static constexpr auto LogicalNot = [:
        pak::logical_not(pak::boolean)
            .constant()
    :];

    pak::test_data_type(LogicalNot, {
        {false, pak::bytes{0x01}},
        {true,  pak::bytes{0x00}}
    }).with_info({
        .static_size = 1
    });

    /* Non-zero values other than 1 also serialize to 'false' (via 'pak::boolean'). */
    const auto non_zero_bytes = pak::bytes{0x42};

    auto reader = non_zero_bytes.reader();

    const auto unpack_result = LogicalNot.unpack(reader);

    pak::expect(unpack_result.has_value());
    pak::expect(*unpack_result == false);
}

int main() {
    pak::test_all();
}
