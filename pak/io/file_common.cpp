export module pak:io.file_common;

import std;

import :errors;
import :expected;
import :zstring;

namespace pak {

    export struct take_ownership_t {};

    export constexpr inline auto take_ownership = pak::take_ownership_t{};

    namespace impl {

        struct file_closer {
            static constexpr auto operator ()(std::FILE *file) -> void {
                if (file != nullptr) {
                    std::fclose(file);
                }
            }
        };

        using file_pointer = std::unique_ptr<std::FILE, impl::file_closer>;

        inline auto open_file(const pak::zstring path, const pak::zstring mode) -> pak::expected<std::FILE *, error::file_open_failed> {
            const auto file = std::fopen(path.c_str(), mode.c_str());
            if (file == nullptr) {
                return std::unexpected(
                    error::file_open_failed{}
                );
            }

            return file;
        }

    }

}
