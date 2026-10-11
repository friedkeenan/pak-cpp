export module pak:io.file_writer;

import std;

import :errors;
import :expected;
import :io.file_common;
import :io.writer;
import :zstring;

namespace pak {

    export struct file_writer : pak::writer_interface<file_writer> {
        impl::file_pointer _file;

        /* NOTE: A null file pointer still makes for a valid 'file_writer'. */
        constexpr file_writer(pak::take_ownership_t, std::FILE *file)
        :
            _file(file)
        {}

        static inline auto overwrite(const pak::zstring path) -> auto {
            return impl::open_file(path, "wb")
                .transform([](auto file) {
                    return file_writer(pak::take_ownership, file);
                });
        }

        static inline auto append(const pak::zstring path) -> auto {
            return impl::open_file(path, "ab")
                .transform([](auto file) {
                    return file_writer(pak::take_ownership, file);
                });
        }

        constexpr auto write_exactly_impl(this file_writer &self, const std::span<const pak::byte> input) -> pak::expected<void, error::partial_write> {
            if (input.empty()) {
                return {};
            }

            if (self._file == nullptr) {
                return std::unexpected(
                    error::partial_write{
                        .num_bytes_written = 0
                    }
                );
            }

            const auto bytes_written = std::fwrite(input.data(), 1, input.size(), self._file.get());

            if (bytes_written < input.size()) {
                return std::unexpected(
                    error::partial_write{
                        .num_bytes_written = bytes_written
                    }
                );
            }

            return {};
        }
    };

}
