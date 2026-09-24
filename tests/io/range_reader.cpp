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
    pak::expect(not reader.is_at_end());

    std::array<pak::byte, 2> result;

    auto read_result = reader.read_exactly(result);

    pak::expect(read_result.has_value());

    pak::expect(result == std::array{
        pak::byte{0x42},
        pak::byte{0x43}
    });

    pak::expect(reader.remaining_bytes() == 1);
    pak::expect(not reader.is_at_end());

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
    pak::expect(reader.is_at_end());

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

[[=pak::test]]
constexpr auto test_borrowed_range() -> void {
    using byte_vector = std::vector<pak::byte>;

    /* An rvalue vector's iterators cannot be borrowed. */
    static_assert(not std::constructible_from<
        pak::range_reader<byte_vector::iterator, byte_vector::iterator>,

        byte_vector
    >);

    /* An lvalue vector's iterators can be borrowed. */
    static_assert(std::constructible_from<
        pak::range_reader<byte_vector::iterator, byte_vector::iterator>,

        byte_vector &
    >);

    using byte_span = std::span<pak::byte>;

    /* An rvalue span's iterators can be borrowed. */
    static_assert(std::constructible_from<
        pak::range_reader<byte_span::iterator, byte_span::iterator>,

        byte_span
    >);
}

int main() {
    pak::test_all();
}
