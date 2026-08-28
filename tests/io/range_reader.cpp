import pak.test;

[[=pak::test]]
constexpr auto test_range_reader() -> void {
    const auto data = std::vector{
        pak::byte{0x42},
        pak::byte{0x43},
        pak::byte{0x44}
    };

    auto reader = pak::range_reader(data);

    pak::expect(reader.remaining_bytes() == 3);

    std::array<pak::byte, 2> result;

    auto read_result = reader.read_exactly(result);

    pak::expect(read_result.has_value());

    pak::expect(result == std::array{
        pak::byte{0x42},
        pak::byte{0x43}
    });

    pak::expect(reader.remaining_bytes() == 1);

    result = {};

    /* Try to read two more bytes when only one is left. */
    read_result = reader.read_exactly(result);

    pak::expect(read_result.has_error());

    pak::expect(
        read_result.error_unchecked()
            .try_get(pak::index<0>)
        == pak::error::partial_read{
            .num_bytes_read = 1
        }
    );

    /* The specified number of bytes were still read into the output. */
    pak::expect(result[0] == pak::byte{0x44});

    pak::expect(reader.remaining_bytes() == 0);

    /* Try to read more data even though the reader is expended. */
    read_result = reader.read_exactly(result);

    pak::expect(read_result.has_error());

    pak::expect(
        read_result.error_unchecked()
            .try_get(pak::index<0>)
        == pak::error::partial_read{
            .num_bytes_read = 0
        }
    );
}

int main() {
    pak::test_all();
}
