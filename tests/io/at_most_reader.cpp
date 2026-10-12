import pak.test;

[[=pak::test]]
constexpr auto test_construction() -> void {
    auto underlying = pak::range_reader(std::span<pak::byte>());

    auto reader = pak::at_most_reader(underlying, 5);

    pak::expect(&reader.underlying() == &underlying);
}

[[=pak::test]]
constexpr auto test_read_exactly() -> void {
    const auto bytes = pak::bytes{
        0x00, 0x01, 0x02
    };

    auto underlying = bytes.reader();

    auto reader = pak::at_most_reader(underlying, 0);

    pak::byte byte;

    auto read_result = reader.read_exactly(std::span(&byte, 1));

    pak::expect_error(read_result)
        .is(pak::error::partial_read{
            .num_bytes_read = 0
        });

    /* The underlying reader was not advanced. */
    pak::expect(underlying.remaining_bytes() == 3);

    reader = pak::at_most_reader(underlying, 5);

    std::array<pak::byte, 2> two_bytes;

    read_result = reader.read_exactly(two_bytes);

    pak::expect(read_result.has_value());

    pak::expect(two_bytes == pak::bytes{0x00, 0x01});

    read_result = reader.read_exactly(two_bytes);

    pak::expect_error(read_result)
        .is(pak::error::partial_read{
            .num_bytes_read = 1
        });
}

[[=pak::test]]
constexpr auto test_bounds() -> void {
    const auto bytes = pak::bytes{
        0x00, 0x01, 0x02
    };

    auto underlying = bytes.reader();

    auto reader = pak::at_most_reader(underlying, 0);

    pak::expect(not underlying.is_at_end());
    pak::expect(reader.is_at_end());

    pak::expect(underlying.remaining_bytes() == 3);
    pak::expect(reader.remaining_bytes()     == 0);

    reader = pak::at_most_reader(underlying, 5);

    pak::expect(not underlying.is_at_end());
    pak::expect(not reader.is_at_end());

    pak::expect(underlying.remaining_bytes() == 3);
    pak::expect(reader.remaining_bytes()     == 3);

    std::array<pak::byte, 3> three_bytes;

    pak::expect(reader.read_exactly(three_bytes).has_value());

    pak::expect(underlying.is_at_end());
    pak::expect(reader.is_at_end());

    pak::expect(underlying.remaining_bytes() == 0);
    pak::expect(reader.remaining_bytes()     == 0);

    underlying = bytes.reader();
    reader = pak::at_most_reader(underlying, 1);

    pak::byte byte;

    pak::expect(reader.read_exactly(std::span(&byte, 1)).has_value());

    pak::expect(not underlying.is_at_end());
    pak::expect(reader.is_at_end());

    pak::expect(underlying.remaining_bytes() == 2);
    pak::expect(reader.remaining_bytes()     == 0);
}

[[=pak::test]]
constexpr auto test_unbounded_bounds() -> void {
    auto underlying = pak::fill_reader(pak::byte{0x00});

    auto reader = pak::at_most_reader(underlying, 3);

    pak::expect(not underlying.is_at_end());
    pak::expect(not reader.is_at_end());

    pak::expect(reader.remaining_bytes() == 3);

    std::array<pak::byte, 3> three_bytes;

    pak::expect(reader.read_exactly(three_bytes).has_value());

    pak::expect(not underlying.is_at_end());
    pak::expect(reader.is_at_end());

    pak::expect(reader.remaining_bytes() == 0);
}

int main() {
    pak::test_all();
}
