import pak.test;

[[=pak::test]]
constexpr auto test_back_inserter() -> void {
    std::vector<pak::byte> result;

    auto writer = pak::iterator_writer(std::back_inserter(result));

    const auto write_result = writer.write_exactly(std::array{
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
}

[[=pak::test]]
constexpr auto test_plain_iterator() -> void {
    std::array<pak::byte, 3> result;

    auto writer = pak::iterator_writer(result.begin());

    const auto write_result = writer.write_exactly(std::array{
        pak::byte{0x42},
        pak::byte{0x43},
        pak::byte{0x44}
    });

    pak::expect(write_result.has_value());

    pak::expect(result == std::array{
        pak::byte{0x42},
        pak::byte{0x43},
        pak::byte{0x44}
    });
}

int main() {
    pak::test_all();
}
