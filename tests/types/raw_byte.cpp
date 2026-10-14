import pak.test;

[[=pak::test]]
constexpr auto test_raw_byte() -> void {
    pak::test_data_type(pak::raw_byte, {
        {pak::byte{0x00}, pak::bytes{0x00}},
        {pak::byte{0x01}, pak::bytes{0x01}},
        {pak::byte{0x7F}, pak::bytes{0x7F}},
        {pak::byte{0x80}, pak::bytes{0x80}},
        {pak::byte{0xFF}, pak::bytes{0xFF}}
    }).with_info({
        .static_size = 1
    });
}

int main() {
    pak::test_all();
}
