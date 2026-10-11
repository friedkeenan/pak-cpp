module;

/* For the 'EOF' macro. */
#include <cstdio>

export module pak:io.file_reader;

import std;

import :errors;
import :expected;
import :io.file_common;
import :io.reader;
import :zstring;

namespace pak {

    export struct file_reader : pak::reader_interface<file_reader> {
        impl::file_pointer _file;

        /* NOTE: A null file pointer still makes for a valid 'file_reader'. */
        constexpr file_reader(pak::take_ownership_t, std::FILE *file)
        :
            _file(file)
        {}

        static inline auto open(const pak::zstring path) -> auto {
            using Result = pak::expected<file_reader, error::file_open_failed>;

            const auto file = std::fopen(path.c_str(), "rb");
            if (file == nullptr) {
                return Result(std::unexpected(
                    error::file_open_failed{}
                ));
            }

            return Result(std::in_place, pak::take_ownership, file);
        }

        constexpr auto read_exactly_impl(this const file_reader &self, const std::span<pak::byte> output) -> pak::expected<void, error::partial_read> {
            if (output.empty()) {
                return {};
            }

            if (self._file == nullptr) {
                return std::unexpected(error::partial_read{
                    .num_bytes_read = output.size()
                });
            }

            const auto bytes_read = std::fread(output.data(), 1, output.size(), self._file.get());

            if (bytes_read < output.size()) {
                return std::unexpected(
                    error::partial_read{
                        .num_bytes_read = bytes_read
                    }
                );
            }

            return {};
        }

        constexpr auto is_at_end_impl(this const file_reader &self) -> bool {
            if (self._file == nullptr) {
                return true;
            }

            /*
                NOTE: This could be 'EOF' either
                because the end of the file was
                reached, or because of some error.
            */
            const auto c = std::fgetc(self._file.get());

            if (c == EOF) {
                return std::feof(self._file.get()) != 0;
            }

            /* NOTE: We assume this call succeeds. */
            std::ungetc(c, self._file.get());

            return false;
        }
    };

}
