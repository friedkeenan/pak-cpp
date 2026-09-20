export module pak:types.boolean;

import std;

import :byte;
import :io.reader;
import :io.writer;
import :types.core;

namespace pak {

    namespace types {

        export struct boolean : pak::data_type_interface<boolean> {
            using value_type = bool;

            static constexpr auto static_size_impl() -> std::size_t {
                return 1;
            }

            template<pak::reader R>
            static constexpr auto unpack_impl(R &reader) -> auto {
                pak::byte byte;

                return reader.read_exactly(std::span(&byte, 1)).transform([&]() {
                    return byte != pak::byte{};
                });
            }

            template<pak::writer W>
            static constexpr auto pack_impl(W &writer, const bool value) -> auto {
                const auto byte = static_cast<pak::byte>(value);

                return writer.write_exactly(std::span(&byte, 1));
            }
        };

    }

    export constexpr inline auto boolean = types::boolean{};

}
