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
    const auto bytes = pak::bytes{0x42};
    auto reader = bytes.reader();

    const auto unpacked = pak::boolean.unpack(reader);

    pak::expect(unpacked.has_value());
    pak::expect(*unpacked == true);
}

int main() {
    pak::test_all();
}
