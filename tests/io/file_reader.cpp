/* Needed for the 'SEEK_SET' macro. */
#include <cstdio>

import pak.test;

[[=pak::test.exclude_consteval()]]
auto test_open_failure() -> void {
    const auto reader_result = pak::file_reader::open("Non-existent file");

    pak::expect_error(reader_result)
        .is(pak::error::file_open_failed{});
}

[[=pak::test.exclude_consteval()]]
auto test_empty_file() -> void {
    auto reader_result = pak::file_reader::open("resources/empty.bin");

    pak::expect(reader_result.has_value());

    /* The reader will be at the end even without prior reads. */
    pak::expect(reader_result->is_at_end());

    /* Whether the reader is at the end can be checked multiple times. */
    pak::expect(reader_result->is_at_end());

    auto read_result = reader_result->read_exactly(std::span<pak::byte>());

    /* Reading no bytes from an empty reader succeeds. */
    pak::expect(read_result.has_value());

    pak::byte byte;
    read_result = reader_result->read_exactly(std::span(&byte, 1));

    pak::expect_error(read_result)
        .is(pak::error::partial_read{
            .num_bytes_read = 0
        });

    /* The reader is still at the end after an error. */
    pak::expect(reader_result->is_at_end());
}

[[=pak::test.exclude_consteval()]]
auto test_nonempty_file() -> void {
    auto reader_result = pak::file_reader::open("resources/six_bytes.bin");

    pak::expect(reader_result.has_value());

    pak::expect(not reader_result->is_at_end());

    std::array<pak::byte, 4> four_bytes;

    auto read_result = reader_result->read_exactly(four_bytes);

    pak::expect(read_result.has_value());

    pak::expect(four_bytes == pak::bytes{
        0x00, 0x01, 0x02, 0x03
    });

    pak::expect(not reader_result->is_at_end());

    read_result = reader_result->read_exactly(four_bytes);

    pak::expect_error(read_result)
        .is(pak::error::partial_read{
            .num_bytes_read = 2
        });

    pak::expect(four_bytes == pak::bytes{
        0x04, 0x05,

        /* Leftover data from the previous read. */
        0x02, 0x03
    });

    pak::expect(reader_result->is_at_end());

    read_result = reader_result->read_exactly(four_bytes);

    pak::expect_error(read_result)
        .is(pak::error::partial_read{
            .num_bytes_read = 0
        });

    pak::expect(reader_result->is_at_end());
}

[[=pak::test]]
constexpr auto test_take_ownership_of_null() -> void {
    auto reader = pak::file_reader(pak::take_ownership, nullptr);

    pak::expect(reader.is_at_end());

    auto read_result = reader.read_exactly(std::span<pak::byte>());

    pak::expect(read_result.has_value());

    pak::byte byte;
    read_result = reader.read_exactly(std::span(&byte, 1));

    pak::expect_error(read_result)
        .is(pak::error::partial_read{
            .num_bytes_read = 1
        });
}

[[=pak::test.exclude_consteval()]]
auto test_take_ownership_of_seeked() -> void {
    const auto file = std::fopen("resources/six_bytes.bin", "rb");

    pak::expect(file != nullptr);

    pak::expect(std::fseek(file, 2, SEEK_SET) == 0);

    auto reader = pak::file_reader(pak::take_ownership, file);

    pak::expect(not reader.is_at_end());

    std::array<pak::byte, 4> four_bytes;

    const auto read_result = reader.read_exactly(four_bytes);

    pak::expect(read_result.has_value());

    pak::expect(four_bytes == pak::bytes{
        0x02, 0x03, 0x04, 0x05
    });

    pak::expect(reader.is_at_end());
}

int main() {
    pak::test_all();
}
