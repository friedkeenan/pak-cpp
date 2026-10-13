module;

/* Needed for 'CHAR_BIT'. */
#include <climits>

export module pak:types.floating;

import std;

import :byte;
import :io.reader;
import :io.writer;
import :types.core;

namespace pak {

    namespace types {

        namespace impl {

            template<std::endian Endian>
            concept supported_floating_point_endian = (
                Endian == std::endian::native

                or (
                    Endian == std::endian::little

                    and std::endian::native == std::endian::big
                )

                or (
                    Endian == std::endian::big

                    and std::endian::native == std::endian::little
                )
            );

        }

        export template<std::floating_point T, std::endian Endian = std::endian::little>
        requires (
            impl::supported_floating_point_endian<Endian>

            /*
                This requirement is needed because
                if we were on a 16-bit byte system,
                then e.g. a 'std::float16_t' could
                be stored within one single byte.

                That would pose a problem for us
                because we bit cast to and from
                an array of 'pak::byte's, which
                are required to be 8-bit values.
            */
            and bit_size_of(^^pak::byte) == 8
        )
        struct floating_point : pak::data_type_interface<floating_point<T, Endian>> {
            using value_type = T;

            static constexpr auto endian() -> std::endian {
                return Endian;
            }

            static constexpr auto static_size_impl() -> std::size_t {
                return sizeof(T);
            }

            template<pak::reader R>
            static constexpr auto unpack_impl(R &reader) -> auto {
                std::array<pak::byte, sizeof(T)> data;

                return reader.read_exactly(data).transform([&]() {
                    if constexpr (Endian != std::endian::native) {
                        std::ranges::reverse(data);
                    }

                    return std::bit_cast<T>(data);
                });
            }

            template<pak::writer W>
            static constexpr auto pack_impl(W &writer, const T value) -> auto {
                auto data = std::bit_cast<std::array<pak::byte, sizeof(T)>>(
                    value
                );

                if constexpr (Endian != std::endian::native) {
                    std::ranges::reverse(data);
                }

                return writer.write_exactly(data);
            }

            static constexpr auto native_endian() -> auto {
                return floating_point<T, std::endian::native>{};
            }

            static constexpr auto little_endian() -> auto
                requires (impl::supported_floating_point_endian<std::endian::little>)
            {
                return floating_point<T, std::endian::little>{};
            }

            static constexpr auto big_endian() -> auto
                requires (impl::supported_floating_point_endian<std::endian::big>)
            {
                return floating_point<T, std::endian::big>{};
            }
        };

    }

    /*
        Unfortunately, the binary representations
        of the standard floating-point types are
        implementation-defined, so there's not
        much that we as a library can do with them
        and still provide platform-independent
        byte serialization.

        However, an implementation is allowed
        to provide its own floating-point types
        which adhere to the ISO/IEC 60559 standard,
        which defines the binary representation
        of floating-point values. And so we use
        those types instead of the standard ones,

        Those types are only conditionally-supported,
        though, so we can only conditionally-define them.
        That prevents us from being able to reliably
        use them across the rest of our library,
        but that should be fine and that conditional
        support should be a non-issue for the vast
        majority of our library's users.
    */
    #if defined(__STDCPP_FLOAT32_T__) and CHAR_BIT == 8

    export constexpr inline auto float32 = types::floating_point<std::float32_t>{};

    #endif

    #if defined(__STDCPP_FLOAT64_T__) and CHAR_BIT == 8

    export constexpr inline auto float64 = types::floating_point<std::float64_t>{};

    #endif

}
