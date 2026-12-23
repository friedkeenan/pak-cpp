import pak.test;

[[=pak::test]]
constexpr auto test_append_writer() {
    std::vector<pak::byte> result;

    auto writer = pak::append_writer(result);

    auto write_result = writer.write_exactly(std::array{
        pak::byte{0x42},
        pak::byte{0x43},
        pak::byte{0x44}
    });

    pak::expect(write_result.has_value());

    pak::expect(result == std::vector{
        pak::byte{0x42},
        pak::byte{0x43},
        pak::byte{0x44}
    });

    write_result = writer.write_exactly(std::array{
        pak::byte{0x01},
        pak::byte{0x02},
        pak::byte{0x03}
    });

    pak::expect(write_result.has_value());

    pak::expect(result == std::vector{
        pak::byte{0x42},
        pak::byte{0x43},
        pak::byte{0x44},

        pak::byte{0x01},
        pak::byte{0x02},
        pak::byte{0x03}
    });
}

int main() {
    pak::test_all();
}
