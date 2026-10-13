import pak.test;

struct [[nodiscard]] cleanup_file {
    pak::zstring path;

    explicit cleanup_file(const pak::zstring path)
    :
        path(path)
    {
        (void) std::remove(path.c_str());
    }

    ~cleanup_file() {
        (void) std::remove(this->path.c_str());
    }
};

[[=pak::test.exclude_consteval()]]
auto test_overwrite() -> void {
    auto _ = cleanup_file("overwrite.bin");

    {
        auto writer_result = pak::file_writer::overwrite("overwrite.bin");

        pak::expect(writer_result.has_value());

        const auto write_result = writer_result->write_exactly(std::array{
            pak::byte{0x00},
            pak::byte{0x01},
            pak::byte{0x02},
            pak::byte{0x03}
        });

        pak::expect(write_result.has_value());
    }

    auto reader_result = pak::file_reader::open("overwrite.bin");

    pak::expect(reader_result.has_value());

    std::array<pak::byte, 4> four_bytes;

    const auto read_result = reader_result->read_exactly(four_bytes);

    pak::expect(read_result.has_value());

    pak::expect(four_bytes == pak::bytes{
        0x00, 0x01, 0x02, 0x03
    });

    pak::expect(reader_result->is_at_end());
}

[[=pak::test.exclude_consteval()]]
auto test_append() -> void {
    auto _ = cleanup_file("append.bin");

    {
        auto writer_result = pak::file_writer::append("append.bin");

        pak::expect(writer_result.has_value());

        const auto write_result = writer_result->write_exactly(std::array{
            pak::byte{0x00},
            pak::byte{0x01}
        });

        pak::expect(write_result.has_value());
    }

    {
        auto writer_result = pak::file_writer::append("append.bin");

        pak::expect(writer_result.has_value());

        const auto write_result = writer_result->write_exactly(std::array{
            pak::byte{0x02},
            pak::byte{0x03}
        });

        pak::expect(write_result.has_value());
    }

    auto reader_result = pak::file_reader::open("append.bin");

    pak::expect(reader_result.has_value());

    std::array<pak::byte, 4> four_bytes;

    const auto read_result = reader_result->read_exactly(four_bytes);

    pak::expect(read_result.has_value());

    pak::expect(four_bytes == pak::bytes{
        0x00, 0x01, 0x02, 0x03
    });

    pak::expect(reader_result->is_at_end());
}

[[=pak::test.exclude_consteval()]]
auto test_take_ownership_of_read_only() -> void {
    const auto file = std::fopen("resources/six_bytes.bin", "rb");

    pak::expect(file != nullptr);

    auto writer = pak::file_writer(pak::take_ownership, file);

    const auto write_result = writer.write_exactly(std::array{pak::byte{0x00}});

    pak::expect_error(write_result)
        .is(pak::error::partial_write{
            .num_bytes_written = 0
        });
}

[[=pak::test]]
constexpr auto test_take_ownership_of_null() -> void {
    auto writer = pak::file_writer(pak::take_ownership, nullptr);

    auto write_result = writer.write_exactly(std::span<pak::byte>());

    pak::expect(write_result.has_value());

    write_result = writer.write_exactly(std::array{pak::byte{0x00}});

    pak::expect_error(write_result)
        .is(pak::error::partial_write{
            .num_bytes_written = 0
        });
}

int main() {
    pak::test_all();
}
