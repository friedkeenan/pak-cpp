export module pak:types.raw_byte;

import std;

import :byte;
import :io.reader;
import :io.writer;
import :types.core;

namespace pak {

    namespace types {

        export struct raw_byte : pak::data_type_interface<raw_byte> {
            using value_type = pak::byte;

            static constexpr auto static_size_impl() -> std::size_t {
                return 1;
            }

            template<pak::reader R>
            static constexpr auto unpack_impl(R &reader) -> auto {
                pak::byte value;

                return reader.read_exactly(std::span(&value, 1))
                    .transform([&]() {
                        return value;
                    });
            }

            template<pak::writer W>
            static constexpr auto pack_impl(W &writer, const pak::byte value) -> auto {
                return writer.write_exactly(std::span(&value, 1));
            }
        };

    }

    export constexpr inline auto raw_byte = types::raw_byte{};

}
